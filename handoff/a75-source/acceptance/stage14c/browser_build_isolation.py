"""Exercise the PlatformIO Browser pre-script and GCC quoted include chain."""
from configparser import ConfigParser
from hashlib import sha256
from pathlib import Path
import os
import re
import subprocess
import tempfile

from browser_embedding_contract import CANONICAL, FIRMWARE, generate


def config(name):
    ini = ConfigParser(interpolation=None)
    ini.read(FIRMWARE / name, encoding="utf-8")
    return ini


def check_include(output, env, flags, scratch):
    # Preprocess the Core's actual include with the real interface and wrapper.
    # Empty unrelated headers keep the test independent of ESP-IDF.
    core = (FIRMWARE / "core/core_runtime_esp32.cpp").read_text(encoding="utf-8")
    directive = '#include "pp/browser_interface.h"'
    assert directive in core.splitlines()
    interface = output / "browser_interface.h"
    for header in re.findall(r'^#include [<"]([^>"/]+)[>"]',
                             interface.read_text(encoding="utf-8"), re.M):
        if header != "normal_browser_page.h":
            (scratch / header).touch()
    # Put tracked headers before CPPPATH. -iquote must still select the
    # generated interface, whose quoted includes must resolve beside it.
    command = [os.environ.get("CXX", "g++"), "-E", "-H", "-P", "-nostdinc",
               *flags.split(), *env.ccflags, "-I", str(scratch),
               "-I", str(FIRMWARE / "include"), *("-I" + p for p in env.cpppath),
               "-x", "c++", "-"]
    result = subprocess.run(command, input=(directive + "\n").encode(), capture_output=True)
    trace = result.stderr.decode(errors="replace")
    assert result.returncode == 0, trace
    headers = [Path(m[1]).resolve() for line in trace.splitlines()
               if (m := re.match(r"^\.+ (.+)$", line))]
    chain = [interface, output / "normal_browser_page.h", output / CANONICAL.name]
    assert [h for h in headers if h.name in {p.name for p in chain}] == chain, trace
    payload = chain[-1].read_bytes()
    assert payload.rstrip() in result.stdout.replace(b"\r\n", b"\n"), "wrong compiled HTML"
    print(output.parents[1].name, " -> ".join(p.name for p in chain),
          len(payload), "bytes", sha256(payload).hexdigest())
    return payload


s5 = config("s5.ini")
core = s5["env:s5-core"]
production = config("platformio.ini")["env:esp32dev"]
for profile in (core, production):
    assert "pre:browser/embed_normal.py" in profile["extra_scripts"]
profiles = {
    "s5-core": core["build_flags"].replace("${env.build_flags}", s5["env"]["build_flags"]),
    "esp32dev": production["build_flags"],
}
canonical = CANONICAL.read_bytes()
saved = {}
with tempfile.TemporaryDirectory(prefix="Browser build ") as temporary:
    root = Path(temporary).resolve()
    for name in ("s5-core", "esp32dev", "s5-core", "esp32dev"):
        output, env = generate(root / name, profiles[name])
        payload = check_include(output, env, profiles[name], root)
        for marker in (b'id="devDrawer"', b"ENABLE SIMULATED RACE", b"async function devPass("):
            assert (marker in payload) == (name == "s5-core"), (name, marker)
        if name == "esp32dev":
            assert payload == canonical
        for path in (output / "browser_interface.h", output / "normal_browser_page.h",
                     output / CANONICAL.name):
            saved.setdefault(path, path.read_bytes())
        assert all(p.read_bytes() == data for p, data in saved.items()), "profile contamination"
        assert CANONICAL.read_bytes() == canonical
print("Browser build isolation PASS")
