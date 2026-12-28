"""Build an isolated engineering-mode Browser embed for Chromium tests."""
from pathlib import Path
import base64
import os
import runpy
import shutil
import tempfile
import sys

ROOT = Path(__file__).resolve().parents[2]
FIRMWARE = ROOT / "firmware"


class GeneratorEnvironment:
    def __init__(self, project):
        self.project = project

    def subst(self, value):
        if value == "$PROJECT_DIR":
            return str(self.project)
        if value == "$BUILD_FLAGS":
            return "-DPP_CORE_ENGINEERING_SIMULATION"
        return value

    def get(self, key, default=None):
        if key == "CPPDEFINES":
            return ["PP_CORE_ENGINEERING_SIMULATION"]
        return default

    def Append(self, **_kwargs):
        pass

    def Prepend(self, **_kwargs):
        pass


with tempfile.TemporaryDirectory(prefix="pp-browser-engineering-") as temporary:
    project = Path(temporary) / "firmware"
    browser = project / "browser"
    include = project / "include" / "pp"
    browser.mkdir(parents=True)
    include.mkdir(parents=True)
    shutil.copyfile(FIRMWARE / "browser" / "normal_browser.html",
                    browser / "normal_browser.html")
    shutil.copyfile(FIRMWARE / "include" / "pp" / "browser_interface.h",
                    include / "browser_interface.h")
    old_cwd = Path.cwd()
    try:
        os.chdir(project)
        runpy.run_path(str(FIRMWARE / "browser" / "embed_normal.py"),
                       init_globals={"env": GeneratorEnvironment(project),
                                     "Import": lambda _name: None})
    finally:
        os.chdir(old_cwd)
    payload = (include / "normal_browser_page.inc").read_bytes()
    if "--check" in sys.argv:
        assert b'id="devDrawer"' in payload, "engineering drawer was not generated"
        assert b"ENABLE SIMULATED RACE" in payload, "fixture arm control was not generated"
        print("Isolated engineering Browser fixture PASS; tracked production files untouched")
    else:
        print("PP_ENGINEERING_PAYLOAD_BASE64=" + base64.b64encode(payload).decode("ascii"))
