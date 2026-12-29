"""Check the canonical production embed. Only --regenerate may update it."""
import argparse
from contextlib import redirect_stdout
from pathlib import Path
import runpy
import sys
import tempfile

FIRMWARE = Path(__file__).resolve().parents[2] / "firmware"
CANONICAL = FIRMWARE / "include" / "pp" / "normal_browser_page.inc"


class GeneratorEnvironment:
    """PlatformIO pre-script inputs and the resulting compiler search paths."""

    def __init__(self, build_dir, flags):
        self.vars = {"$PROJECT_DIR": str(FIRMWARE), "$BUILD_DIR": str(build_dir),
                     "$BUILD_FLAGS": flags}
        self.ccflags = []
        self.cpppath = [str(FIRMWARE / "include")]

    def subst(self, value):
        return self.vars[value]

    def get(self, key, default=None):
        return default

    def Append(self, CCFLAGS):
        self.ccflags.extend(CCFLAGS)

    def Prepend(self, CPPPATH):
        self.cpppath[:0] = CPPPATH


def generate(build_dir, flags=""):
    env = GeneratorEnvironment(build_dir, flags)
    before = CANONICAL.read_bytes() if CANONICAL.exists() else None
    with redirect_stdout(sys.stderr):
        runpy.run_path(str(FIRMWARE / "browser" / "embed_normal.py"),
                       init_globals={"env": env, "Import": lambda _name: None})
    assert (CANONICAL.read_bytes() if CANONICAL.exists() else None) == before, (
        "build changed the tracked production payload")
    output = build_dir / "generated_normal_browser" / "pp"
    return output, env


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--regenerate", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temporary:
        output, _ = generate(Path(temporary) / "production")
        after = (output / CANONICAL.name).read_bytes()

    assert b"id=\"devDrawer\"" not in after, "checked-in production Browser payload contains the engineering drawer"
    assert b"ENABLE SIMULATED RACE" not in after, "checked-in production Browser payload contains simulated controls"
    source = (FIRMWARE / "browser" / "normal_browser.html").read_text(encoding="utf-8")
    generated = after.decode("utf-8")
    for marker in (
        "V21 presentation shell",
        "Primary navigation",
        "Timed Stage and Drag are limited to armed engineering simulations.",
        "Auxiliary Screen Configurator",
        "Apply to Integrated Display",
    ):
        assert marker in source and marker in generated, f"missing generated V21 marker: {marker}"

    if args.regenerate:
        CANONICAL.write_bytes(after)
        print("Regenerated canonical production Browser payload")
    else:
        assert CANONICAL.read_bytes() == after, "stale production embed, run with --regenerate"
        print("Stage 14C Browser embedding contract PASS: regenerated payload is byte-identical")


if __name__ == "__main__":
    main()
