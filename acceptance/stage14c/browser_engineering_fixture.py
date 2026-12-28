"""Build an isolated engineering-mode Browser embed for Chromium tests."""
import base64
from pathlib import Path
import sys
import tempfile

from browser_embedding_contract import CANONICAL, generate


with tempfile.TemporaryDirectory(prefix="pp-browser-engineering-") as temporary:
    output, _ = generate(Path(temporary) / "s5-core", "-DPP_CORE_ENGINEERING_SIMULATION=1")
    payload = (output / CANONICAL.name).read_bytes()
    if "--check" in sys.argv:
        assert b'id="devDrawer"' in payload, "engineering drawer was not generated"
        assert b"ENABLE SIMULATED RACE" in payload, "fixture arm control was not generated"
        print("Isolated engineering Browser fixture PASS; tracked production files untouched")
    else:
        print("PP_ENGINEERING_PAYLOAD_BASE64=" + base64.b64encode(payload).decode("ascii"))
