#!/usr/bin/env python3
"""Independent PyQt control for test-basic-qt.sh (generated c2py outputs)."""

import importlib.util
import os
import sys

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
from PyQt5.QtWidgets import QApplication


def load_generated(directory, name):
    path = os.path.join(directory, name + "_output.py")
    spec = importlib.util.spec_from_file_location("basic_qt_" + name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    if len(sys.argv) != 2:
        raise SystemExit("usage: test-basic-qt-py.py <generated-directory>")
    directory = sys.argv[1]
    app = QApplication.instance() or QApplication([])

    button = load_generated(directory, "button")
    window = button.MyWindow()
    window.button.click()
    assert window.button.text() == "Click"
    print("PyQt button signal: OK")

    component = load_generated(directory, "component")
    example = component.Example()
    example.button.click()
    example.check_box.setChecked(False)
    assert example.button.text() == "Click"
    assert example.check_box.text() == "Off"
    print("PyQt component signals: OK")

    generated_window = load_generated(directory, "window")
    main_window = generated_window.MainWin()
    main_window.dialog_button.click()
    print("PyQt window dialog signal: OK")

    app.quit()


if __name__ == "__main__":
    main()
