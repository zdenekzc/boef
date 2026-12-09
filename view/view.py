#!/usr/bin/env python

import sys, os, shutil, importlib, importlib.util, subprocess

from PyQt5.QtCore import *
from PyQt5.QtGui import *
from PyQt5.QtWidgets import *

from util import *

# work_dir = os.getcwd ()
work_dir = os.path.abspath (sys.path [0])
# The application lives in view/, the shared modules one level up.
module_dirs = [ os.path.join ("..", "llvm-tools"),
                os.path.join ("..", "qtdesigner"),
                os.path.join ("..", "code"),
                os.path.join ("..", "grm"),
                os.path.join ("..", "cmm") ]

for local_dir in module_dirs :
    sys.path.insert (1, os.path.join (work_dir, local_dir)) # Debian 10, Python 2

from edit import Editor, FindBox, Bookmark
from grep import GrepDialog
from tree import Tree, TreeItem
from window import MainWindow

# --------------------------------------------------------------------------

def _shell_quote (s) :
   "Single-quote a string for /bin/sh (paths may contain spaces)."
   return "'" + s.replace ("'", "'\\''") + "'"

def _load_module_file (name) :
   "Import llvm-tools/<name>.py by path (file names may contain '-')."
   path = os.path.join (os.path.dirname (work_dir), "llvm-tools", name + ".py")
   module_name = name.replace ("-", "_")
   if module_name in sys.modules :
      return sys.modules [module_name]
   spec = importlib.util.spec_from_file_location (module_name, path)
   module = importlib.util.module_from_spec (spec)
   sys.modules [module_name] = module
   spec.loader.exec_module (module)
   return module

# --------------------------------------------------------------------------

class ViewWindow (MainWindow):

   def __init__ (self, parent) :
       super (ViewWindow, self).__init__ (parent)

       # Menu commands run from the project root: the example paths in
       # tools.ini are relative to it, even when the IDE is started from
       # view/ (work_dir is the view/ directory, computed at import time
       # while the cwd is still the startup directory).
       self.info.work_dir = os.path.dirname (work_dir)

       self.grep_dialog = GrepDialog (self)

       # resizeMainWindow (self)

       # project menu

       self.runMenu = self.addTopMenu ("&Project")
       menu = self.runMenu

       act = QAction ("Configure", self)
       act.setIcon (findIcon ("run-build-configure"))
       act.triggered.connect (self.configure)
       menu.addAction (act)

       act = QAction ("&Build", self)
       act.setIcon (findIcon ("run-build"))
       act.triggered.connect (self.build)
       menu.addAction (act)

       act = QAction ("&Make", self)
       # act.setShortcut ("F7")
       act.triggered.connect (self.make)
       menu.addAction (act)

       act = QAction ("&Run", self)
       # act.setShortcut ("F8")
       act.setIcon (findIcon ("system-run"))
       act.triggered.connect (self.run)
       menu.addAction (act)

       act = QAction ("&Debug", self)
       # act.setShortcut ("F9")
       act.setIcon (findIcon ("debug-step-into"))
       act.triggered.connect (self.debug)
       menu.addAction (act)

       act = QAction ("Install", self)
       act.setIcon (findIcon ("run-build-install"))
       act.triggered.connect (self.install)
       menu.addAction (act)

       act = QAction ("Clean", self)
       act.setIcon (findIcon ("run-build-clean"))
       act.triggered.connect (self.clean)
       menu.addAction (act)

       menu.addSeparator ()

       # C-- (cmm.bin): pasm => vlastni assembler (seznam instrukci), gcc -no-pie;
       # pres cmm/run-cmm.sh

       act = QAction ("Run C-- File using &Pasm", self)
       act.setShortcut ("Ctrl+F9")
       act.setIcon (findIcon ("text-x-c++src"))
       act.triggered.connect (lambda checked = False :
                              self.run_cmm_file ("pasm"))
       menu.addAction (act)

       act = QAction ("Run &T File", self)
       act.setShortcut ("Shift+F11")
       act.setIcon (findIcon ("text-x-script"))
       act.triggered.connect (self.run_t_file)
       menu.addAction (act)

       act = QAction ("Convert to &Python", self)
       act.setShortcut ("Shift+F12")
       act.setIcon (findIcon ("text-x-python"))
       act.triggered.connect (self.convert_to_python)
       menu.addAction (act)

       menu.addSeparator ()

       act = QAction ("Run &Python File", self)
       act.setIcon (findIcon ("text-x-python"))
       act.setShortcut ("Shift+F7")
       act.triggered.connect (self.run_python_file)
       menu.addAction (act)

       act = QAction ("Run C++ File using &GCC", self)
       act.setIcon (findIcon ("text-x-c++src"))
       act.setShortcut ("Shift+F8")
       act.triggered.connect (self.run_cpp_file)
       menu.addAction (act)

       act = QAction ("&JIT C++ File", self)
       act.setIcon (findIcon ("text-x-c++src"))
       act.setShortcut ("Ctrl+F8")
       act.triggered.connect (self.jit_cpp_file)
       menu.addAction (act)

       act = QAction ("&Debug C++ File", self)
       act.setIcon (findIcon ("kbugbuster"))
       act.setShortcut ("Shift+F9")
       act.triggered.connect (self.debug_cpp_file)
       menu.addAction (act)

       act = QAction ("Debug with &LLDB", self)
       act.setIcon (findIcon ("debug-run"))
       act.setShortcut ("Ctrl+F5")
       act.triggered.connect (self.debug_lldb)
       menu.addAction (act)

       menu.addSeparator ()

       act = QAction ("Clan&g Tree", self)
       act.setShortcut ("F6")
       act.setIcon (findIcon ("code-class"))
       act.triggered.connect (self.clang_tree)
       menu.addAction (act)

       act = QAction ("&Qt Usage Tree", self)
       act.setShortcut ("Shift+F6")
       act.setIcon (findIcon ("code-class"))
       act.triggered.connect (self.qt_usage_tree)
       menu.addAction (act)

       menu.addSeparator ()

       act = QAction ("&Grep", self)
       act.setShortcut ("F2")
       act.setIcon (findIcon ("system-search"))
       act.triggered.connect (self.findInFiles)
       menu.addAction (act)

       act = QAction ("&Stop", self)
       act.setShortcut ("Ctrl+Esc")
       act.setIcon (findIcon ("process-stop"))
       act.triggered.connect (self.info.stop)
       menu.addAction (act)

       # window and tabs menu

       self.additionalMenuItems ()

       # &Examples menu populated from tools.ini (C-- examples, grammar).
       # Placed before &Tools so the tools stay last, as in the reference IDE.

       try :
          from tools_ini import installExamplesMenu
          installExamplesMenu (self)
       except Exception as e :
          print ("tools.ini menu not loaded:", e)

       # tools menu

       self.toolsMenu = self.addTopMenu ("&Tools")

       act = QAction ("&Make Test (cmm: pasm, self)", self)
       act.setIcon (findIcon ("system-run"))
       act.triggered.connect (lambda : self.runCommand ("make test"))
       self.toolsMenu.addAction (act)

       act = QAction ("Test &cmini (tests 07 + 08)", self)
       act.setIcon (findIcon ("system-run"))
       act.triggered.connect (lambda : self.runCommand (
          "sh tests/07-check-by-cmini.sh && sh tests/08-check-by-cmini-n.sh"))
       self.toolsMenu.addAction (act)

       self.toolsMenu.addSeparator ()

       act = QAction ("Build &JIT Module (one-time, pybind11)", self)
       act.setIcon (findIcon ("system-run"))
       act.triggered.connect (lambda : self.runCommand ("make -C llvm-tools jit"))
       self.toolsMenu.addAction (act)

       act = QAction ("Qt &Designer", self)
       act.setIcon (findIcon ("applications-development"))
       act.triggered.connect (self.open_qt_designer)
       self.toolsMenu.addAction (act)

       # Code-tooling plugin (top-level &Grammar menu).
       # Imports are lazy so a missing dependency in grm doesn't
       # crash the whole editor — the menu is just absent.
       try :
          from gram_plugin import installGrammarPlugin
          installGrammarPlugin (self)
       except Exception as e :
          print ("gram_plugin not loaded:", e)

       # help menu

       self.helpMenu = self.addTopMenu ("&Help")

       for title, url in [
           ("&Python Documentation",  "https://docs.python.org/3/"),
           ("&Qt Documentation",      "https://doc.qt.io/qt-5/"),
           ("Py&Qt5 Documentation",   "https://www.riverbankcomputing.com/static/Docs/PyQt5/"),
           ("LL&VM Documentation",    "https://llvm.org/docs/"),
       ] :
           act = QAction (title, self)
           act.setIcon (findIcon ("help-browser"))
           act.triggered.connect (lambda checked = False, u = url, t = title : self.openHelpUrl (u, t))
           self.helpMenu.addAction (act)

       self.helpMenu.addSeparator ()

       act = QAction ("&About", self)
       act.triggered.connect (self.showAbout)
       self.helpMenu.addAction (act)

       # status bar

       exe = sys.executable
       if sys.dont_write_bytecode :
          exe = exe + " -B"
       ver = sys.version_info
       inf = str (ver[0]) + "." + str (ver[1]) + "." + str (ver[2])
       self.showStatus (exe + ", Python " + inf + ", Qt " + qVersion ())

   # Project menu

   def configure (self) :
       self.runCommand ("./configure")

   def build (self) :
       self.runCommand ("make")

   def make (self) :
       self.runCommand ("make")

   def clean (self) :
       self.runCommand ("make clean")

   def run (self) :
       self.runCommand ("make run")

   def debug (self) :
       self.runCommand ("make debug")

   def install (self) :
       self.runCommand ("make install")

   def findInFiles (self) :
       self.showTab (self.grep)
       self.grep_dialog.openDialog (self.getEditor ())

   def runCommand (self, cmd) :
       "Run a shell command; stdout/stderr are streamed into the bottom panel."
       self.info.clearOutput ()
       print ("RUN:", cmd)
       self.info.runCommandString (cmd)

   def run_python_file (self) :
       editor = self.getEditor ()
       if editor != None :
          self.checkModifiedOnDisk (editor)
          exe = sys.executable + " -u"   # unbuffered, so output appears immediately
          self.runCommand (exe + " " + editor.getFileName ())

   def run_cmm_file (self, backend, ext = "") :
       """Compile + run the current C-- file (.cc / .t) with cmm.bin.

       backend is "pasm" (own assembler, gcc -no-pie) or "py" (conversion
       to Python only). The wrapper cmm/run-cmm.sh puts the outputs into
       _output/<source dir>/, the source directory stays clean."""
       editor = self.getEditor ()
       if editor != None :
          self.checkModifiedOnDisk (editor)
          fileName = editor.getFileName ()
          if ext and not fileName.lower ().endswith (ext) :
             print ("not a " + ext + " file:", fileName)
             return
          root = self.info.work_dir if self.info.work_dir != "" else os.getcwd ()
          if not os.path.isabs (fileName) :
             fileName = os.path.join (root, fileName)
          script = os.path.join (root, "cmm", "run-cmm.sh")
          self.runCommand ("sh " + _shell_quote (script) + " " + backend +
                           " " + _shell_quote (fileName))

   def run_t_file (self) :
       """Convert the current .t source to C++ under _output/ and show the
       generated file in the editor.

       The conversion is cmm.bin in its translator mode (c2cpp.cc, ToCpp:
       volby -h / -c, pozostatok cmini .tt => .h + .cpp) via cmm/run-cmm.sh
       with the "t" backend; it runs synchronously so the generated file
       exists before we load it. Outputs land in _output/<source dir>/
       as <name>.t.cpp (same layout as the grm IDE).

       Note: the translator-mode parser does not handle #include, the .t
       source must be self-contained; the generated .cpp currently gets no
       #include lines either, so it is not compiled here (Convert to
       Python is the sibling action for the Python output)."""
       editor = self.getEditor ()
       if editor == None :
          return
       fileName = editor.getFileName ()
       if not fileName.lower ().endswith (".t") :
          print ("not a .t file:", fileName)
          return
       self.checkModifiedOnDisk (editor)

       root = self.info.work_dir if self.info.work_dir != "" else os.getcwd ()
       if not os.path.isabs (fileName) :
          fileName = os.path.join (root, fileName)
       script = os.path.join (root, "cmm", "run-cmm.sh")

       proc = subprocess.run (["sh", script, "t", fileName],
                              capture_output = True, text = True)
       sys.stdout.write (proc.stdout)
       sys.stdout.write (proc.stderr)
       if proc.returncode != 0 :
          print ("t file conversion failed — see the output above")
          return
       out_dir = os.path.join (root, "_output",
                               os.path.basename (os.path.dirname (fileName)))
       cpp_path = os.path.join (out_dir,
                                os.path.splitext (os.path.basename (fileName)) [0] + ".t.cpp")
       if os.path.isfile (cpp_path) :
          self.loadFile (cpp_path)

   def convert_to_python (self) :
       """Convert the current C-- file (.cc / .t) to Python with
       cmm.bin --c2py (cmm/c2py.cc, experimental). The .py lands in
       _output/<source dir>/ and is opened in the editor — nothing is
       run, c2py is still work in progress."""
       editor = self.getEditor ()
       if editor == None :
          return
       self.checkModifiedOnDisk (editor)
       fileName = editor.getFileName ()
       if not fileName.lower ().endswith ((".cc", ".t")) :
          print ("not a C-- file:", fileName)
          return
       root = self.info.work_dir if self.info.work_dir != "" else os.getcwd ()
       if not os.path.isabs (fileName) :
          fileName = os.path.join (root, fileName)
       script = os.path.join (root, "cmm", "run-cmm.sh")
       # synchronous: the .py must exist before we load it into the editor
       proc = subprocess.run (["sh", script, "py", fileName],
                              capture_output = True, text = True)
       sys.stdout.write (proc.stdout)
       sys.stdout.write (proc.stderr)
       if proc.returncode != 0 :
          print ("c2py conversion failed — see the output above")
          return
       out_dir = os.path.join (root, "_output",
                               os.path.basename (os.path.dirname (fileName)))
       py_path = os.path.join (out_dir,
                               os.path.splitext (os.path.basename (fileName)) [0] + ".py")
       if os.path.isfile (py_path) :
          self.loadFile (py_path)

   def outputBinary (self, fileName) :
       "Map src 'foo/bar.cc' -> '_output/bar.bin' (.exe on Windows)."
       base = os.path.splitext (os.path.basename (fileName)) [0]
       ext  = ".exe" if os.name == "nt" else ".bin"
       return "_output/" + base + ext

   def run_cpp_file (self) :
       "Compile current C/C++ file with gcc/g++ and run the result."
       editor = self.getEditor ()
       if editor != None :
          self.checkModifiedOnDisk (editor)
          fileName = editor.getFileName ()
          options  = readEmbeddedOptions (fileName)   # from `// compile : ...`
          compiler = "g++" if fileName.endswith ((".cc", ".cpp", ".cxx")) else "gcc"
          binary   = self.outputBinary (fileName)
          self.runCommand (compiler + " " + options + " " + fileName + " -o " + binary + " && " + binary)

   def jit_cpp_file (self) :
       "Compile current C/C++ file with the in-process Clang JIT and run it."
       editor = self.getEditor ()
       if editor != None :
          self.checkModifiedOnDisk (editor)
          self.info.clearOutput ()
          fileName = editor.getFileName ()
          options  = readEmbeddedOptions (fileName).split ()
          try :
             from jit import compileAndRun
          except ImportError as e :
             print ("jit module not built — run: make -C llvm-tools jit")
             print ("(requires pybind11: dnf install pybind11-devel)")
             print ("(", e, ")")
             return
          print ("JIT:", fileName, options)
          self.info.startCaptureFd ()
          try :
             result = compileAndRun (fileName, options, [], [], [])
          finally :
             self.info.stopCaptureFd ()
          print ("JIT exit:", result)

   def find_terminal (self) :
       "Name of the first available terminal emulator, '' when none."
       for name in ("mate-terminal", "gnome-terminal", "konsole",
                    "xfce4-terminal", "xterm") :
          if shutil.which (name) != None :
             return name
       return ""

   def _gdb_terminal_cmd (self, terminal, binary) :
       "Argument list to open <terminal> running gdb on <binary>."
       if terminal in ("xterm", "konsole", "xfce4-terminal") :
          return [terminal, "-e", "gdb", binary]
       # gnome-terminal / mate-terminal: -e takes a single command string
       return [terminal, "-e", "gdb " + _shell_quote (binary)]

   def debug_cpp_file (self) :
       "Compile current C/C++ file with -g and run gdb in a new terminal window."
       editor = self.getEditor ()
       if editor == None :
          return
       self.checkModifiedOnDisk (editor)
       fileName = editor.getFileName ()
       root = self.info.work_dir if self.info.work_dir != "" else os.getcwd ()
       if not os.path.isabs (fileName) :
          fileName = os.path.join (root, fileName)
       binary   = os.path.join (root, self.outputBinary (fileName))
       options  = readEmbeddedOptions (fileName)
       compiler = "g++" if fileName.endswith ((".cc", ".cpp", ".cxx")) else "gcc"
       # synchronous: the binary must exist before the terminal opens
       proc = subprocess.run ([compiler, "-g"] + options.split () +
                              [fileName, "-o", binary],
                              capture_output = True, text = True, cwd = root)
       sys.stdout.write (proc.stdout)
       sys.stdout.write (proc.stderr)
       if proc.returncode != 0 :
          print ("compile failed — see the output above")
          return
       terminal = self.find_terminal ()
       if terminal == "" :
          print ("no terminal emulator found"
                 " (xterm, gnome-terminal, konsole, mate-terminal...)")
          return
       cmd = self._gdb_terminal_cmd (terminal, binary)
       print ("DEBUG:", " ".join (cmd))
       subprocess.Popen (cmd, cwd = root, start_new_session = True)

   def debug_lldb (self) :
       "Compile current C/C++ file with -g and open it in the LLDB UI."
       try :
          from debugger import openDebugger
       except Exception as e :
          print ("debugger module not loaded (llvm-tools/debugger.py):", e)
          return
       editor = self.getEditor ()
       if editor == None :
          # No active editor — still allow opening an empty debugger.
          openDebugger (self, "")
          return
       self.checkModifiedOnDisk (editor)
       fileName = editor.getFileName ()
       root = self.info.work_dir if self.info.work_dir != "" else os.getcwd ()
       if not os.path.isabs (fileName) :
          fileName = os.path.join (root, fileName)
       binary   = os.path.join (root, self.outputBinary (fileName))
       ext      = os.path.splitext (fileName) [1].lower ()
       # If the current file is a source we can compile, rebuild with -g
       # (debug info) before launching the UI. Otherwise just treat the
       # current file path as the binary to load. The paths are absolute:
       # the debugger window inherits the process cwd, not info.work_dir.
       if ext in (".c", ".cc", ".cpp", ".cxx") :
          options  = readEmbeddedOptions (fileName)
          compiler = "g++" if ext in (".cc", ".cpp", ".cxx") else "gcc"
          self.runCommand (compiler + " -g " + options + " " + fileName + " -o " + binary)
          target = binary
       else :
          target = fileName
       openDebugger (self, target)

   def clang_tree (self) :
       "Parse the current C/C++ file with libclang and fill the Classes tab."
       editor = self.getEditor ()
       if editor != None :
          try :
             clang_tree = _load_module_file ("clang-tree")
          except Exception as e :
             print ("clang-tree not loaded (llvm-tools/clang-tree.py):", e)
             return
          clang_tree.buildClangTree (self, editor.getFileName ())

   def qt_usage_tree (self) :
       "Show Qt classes / methods actually referenced from the current file."
       editor = self.getEditor ()
       if editor != None :
          try :
             clang_tree = _load_module_file ("clang-tree")
          except Exception as e :
             print ("clang-tree not loaded (llvm-tools/clang-tree.py):", e)
             return
          clang_tree.buildQtUsageTree (self, editor.getFileName ())

   def open_qt_designer (self) :
       "Launch Qt Designer; if current editor holds a .ui file, open it there."
       from qt_designer import openQtDesigner
       editor = self.getEditor ()
       ui_file = ""
       if editor != None :
          fileName = editor.getFileName ()
          if fileName.lower ().endswith (".ui") and os.path.isfile (fileName) :
             ui_file = fileName
       openQtDesigner (self, ui_file)

   # Properties

   def showProperties (self, data) :
       self.prop.showProperties (data)
       self.showTab (self.prop)

   # Help menu

   def openHelpUrl (self, url, title) :
       "Open url in a reusable Help tab inside firstTabWidget (uses WebEngine)."
       try :
          from PyQt5.QtWebEngineWidgets import QWebEngineView
       except ImportError as e :
          print ("PyQt5 WebEngine not available:", e)
          print ("Install: dnf install python3-pyqt5-webengine"
                 "  or  apt install python3-pyqt5.qtwebengine")
          return
       view = getattr (self, "_help_view", None)
       if view is None :
          view = QWebEngineView (self)
          self._help_view = view
          inx = self.firstTabWidget.addTab (view, "Help")
       else :
          inx = self.firstTabWidget.indexOf (view)
          if inx < 0 :
             inx = self.firstTabWidget.addTab (view, "Help")
       self.firstTabWidget.setTabText    (inx, "Help: " + title.replace ("&", ""))
       self.firstTabWidget.setTabToolTip (inx, url)
       view.load (QUrl (url))
       self.firstTabWidget.setCurrentIndex (inx)

   def showAbout (self) :
       msg = ("boef — minimal PyQt5 editor\n\n"
              "Python " + sys.version.split () [0] + ", Qt " + qVersion () + "\n"
              "Project menu: gcc build and run, clang JIT, clang tree\n"
              "Tools menu: make test, cmini tests, Qt Designer")
       QMessageBox.about (self, "About boef", msg)

# --------------------------------------------------------------------------

# Compiled artifacts (g++/JIT inputs, generated parsers, .bin outputs)
# all land in ./_output/. Created at startup so Project menu actions can
# write into it without checking. The .bin extension on Linux executables
# makes `rm _output/*.bin` a clean rule for makefiles.
output_dir = os.path.join (os.path.dirname (os.path.abspath (sys.path [0])), "_output")
os.makedirs (output_dir, exist_ok = True)

app = None
win = None

def main () :
    global app, win

    app = QApplication (sys.argv)

    app.setStyleSheet ("QTabBar::tab:selected {color: blue }"
                       "QWidget {font-size: 12pt}"
                       "Editor {font-family: \"Luxi Mono\" ; font-size: 14pt}"
                       # "QToolTip { color: #000; background-color: yellow; border 1px solid}"
                       )

    win = ViewWindow (None)
    win.show ()

    # Redirect stdout/stderr into the bottom Info panel (also keeps
    # original stream).
    if not opts.no_redirect :
       win.info.redirectOutput ()

    "open files"
    win.loadFile ("tests/examples/btree.cc")
    win.loadFile ("cmm/cmm.g")

    app.exec_ ()

    if not opts.no_redirect :
       win.info.stopRedirect ()

# Print the full call stack on uncaught exceptions, but keep the editor running.
# print_traceback (from util) walks back through caller frames so we see WHICH
# function was running when the error occurred, not just the failure point.
def excepthook (exc_type, exc_value, exc_tb) :
    print_traceback (exc_type, exc_value, exc_tb)

sys.excepthook = excepthook

if __name__ == "__main__" :
   main ()

# --------------------------------------------------------------------------

# kate: indent-width 1; show-tabs true; replace-tabs true; remove-trailing-spaces all
