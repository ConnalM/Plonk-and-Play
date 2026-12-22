"""Exclude Arduino startup from the temporary Taster maintenance build."""
from pathlib import Path

Import("env")


def without_arduino_main(_env, node):
    path = Path(node.srcnode().get_abspath())
    if path.parts[-4:] == ("framework-arduinoespressif32", "cores", "esp32", "main.cpp"):
        print("Taster locator maintenance: excluding Arduino app_main")
        return None
    return node


if env.subst("$PIOENV") != "s5-taster":
    raise RuntimeError("The locator maintenance build hook is Taster-only")
env.AddBuildMiddleware(without_arduino_main)
