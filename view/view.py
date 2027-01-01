#!/usr/bin/env python

import sys, os, shutil, subprocess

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

       # T files: /abc/grm's Python toolchain generates <name>_output.cpp/.py;
       # F6 interprets the .cpp, F7 runs the .py, F8 compiles the .cpp (Qt 5).

       act = QAction ("Run T File using C-- &Interpreter", self)
       act.setIcon (findIcon ("text-x-c++src"))
       act.setShortcut ("F6")
       act.triggered.connect (self.run_t_file_basic)
       menu.addAction (act)

       act = QAction ("Run &T File using Python", self)
       act.setIcon (findIcon ("text-x-script"))
       act.setShortcut ("F7")
       act.triggered.connect (self.run_t_file_python)
       menu.addAction (act)

       act = QAction ("Run T File using &C--", self)
       act.setIcon (findIcon ("text-x-c++src"))
       act.setShortcut ("F8")
       act.triggered.connect (self.run_t_file_cmm)
       menu.addAction (act)

       menu.addSeparator ()

       # C-- (cmm.bin): pasm => vlastni assembler (seznam instrukci), gcc -no-pie;
       # pres cmm/run-cmm.sh

       act = QAction ("Run with &C--", self)
       act.setShortcut ("F9")
       act.setIcon (findIcon ("text-x-c++src"))
       act.triggered.connect (lambda checked = False :
                              self.run_cmm_file ("pasm"))
       menu.addAction (act)

       act = QAction ("Debug with &LLDB", self)
       act.setIcon (findIcon ("debug-run"))
       act.setShortcut ("F10")
       act.triggered.connect (self.debug_lldb)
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

       act = QAction ("&Debug C++ File using GDB", self)
       act.setIcon (findIcon ("kbugbuster"))
       act.setShortcut ("Shift+F10")
       act.triggered.connect (self.debug_cpp_file)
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

       # &Examples menu (C-- and T examples from tools.ini), right after &Project

       try :
          from tools_ini import installExamplesMenu
          installExamplesMenu (self)
       except Exception as e :
          print ("tools.ini menu not loaded:", e)

       # window and tabs menu

       self.additionalMenuItems ()

       # tools menu
       self.toolsMenu = self.addTopMenu ("&Tools")


       # help menu

       self.helpMenu = self.addTopMenu ("&Help")

       for title, url in [
           ("&Python Documentation",  "https://docs.python.org/3/"),
           ("&Qt5 Documentation",     "https://doc.qt.io/qt-5/"),
           ("Py&Qt5 Documentation",   "https://www.riverbankcomputing.com/static/Docs/PyQt5/"),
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

       backend is "pasm" (own assembler, gcc -no-pie). The wrapper cmm/run-cmm.sh puts the outputs into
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
          # after the compilation: declarations and AST from the dump
          # (cmm.bin --dump-decl --dump-ast, run-cmm.sh) => Classes and Tree
          dump = os.path.join (root, "_output",
                               os.path.basename (os.path.dirname (fileName)),
                               os.path.splitext (os.path.basename (fileName)) [0] + ".dump")
          self.showDumpWhenFinished (dump, root)

   def showDumpWhenFinished (self, dump, root) :
       "Classes and Tree from the dump, after the command in the Info panel ends."
       self.info.process.finished.connect (
          lambda *_a, dump = dump, root = root : self.showCmmDump (dump, root))

   def _compile_t_file (self) :
       """Generate <name>_output.cpp/.py for the current .t file with the
       Python toolchain in /abc/grm (GRM_ROOT). Returns (root, src, cpp, py)
       or None."""
       editor = self.getEditor ()
       if editor == None :
          return None
       fileName = editor.getFileName ()
       if not fileName.lower ().endswith (".t") :
          print ("not a .t file:", fileName)
          return None
       self.checkModifiedOnDisk (editor)
       root = self.info.work_dir if self.info.work_dir != "" else os.getcwd ()
       src = os.path.abspath (fileName)
       rel = os.path.relpath (src, root)
       if rel.startswith ("..") :
          print ("the .t source is outside the project root:", src)
          return None
       grm_root = os.environ.get ("GRM_ROOT", "/abc/grm")
       runner = os.path.join (grm_root, "cmm", "cmm_run.py")
       if not os.path.isfile (runner) :   # (the directory was cmm-example for a time)
          runner = os.path.join (grm_root, "cmm-example", "cmm_run.py")
       if not os.path.isfile (runner) :
          print ("T toolchain not found (set GRM_ROOT):", runner)
          return None
       out_dir = os.path.join (root, "_output")
       gen_dir = os.path.join (out_dir, os.path.dirname (rel))
       os.makedirs (gen_dir, exist_ok = True)   # cmm_run.py does not create it
       cmd = [sys.executable, runner, "-o", out_dir, rel]
       print ("RUN:", " ".join (cmd))
       proc = subprocess.run (cmd, cwd = root, capture_output = True, text = True)
       sys.stdout.write (proc.stdout)
       sys.stdout.write (proc.stderr)
       if proc.returncode != 0 :
          print ("T compile failed — see the output above")
          return None
       base = os.path.splitext (os.path.basename (src)) [0] + "_output"
       cpp = os.path.join (gen_dir, base + ".cpp")
       py  = os.path.join (gen_dir, base + ".py")
       for path in (cpp, py) :
          if not os.path.isfile (path) :
             print ("expected generated file missing:", path)
             return None
       # c2cpp emits #include "precompiled.h"; keep a copy next to the output
       precompiled = os.path.join (gen_dir, "precompiled.h")
       if not os.path.isfile (precompiled) :
          for source in (os.path.join (root, "grm", "precompiled.h"),
                         os.path.join (grm_root, "grm", "precompiled.h")) :
             if os.path.isfile (source) :
                shutil.copyfile (source, precompiled)
                break
       self.loadFile (cpp)
       self.loadFile (py)
       return (root, src, cpp, py)

   def run_t_file_python (self) :
       "Use /abc/grm's Python toolchain: generate .cpp + .py and run the .py."
       paths = self._compile_t_file ()
       if paths == None :
          return
       root, src, cpp, py = paths
       self.runCommand ("cd " + _shell_quote (root) + " && " +
                        sys.executable + " -u " + _shell_quote (py))

   def run_t_file_basic (self) :
       "Generate .cpp + .py and interpret the .cpp with cmm.bin --basic (Qt 5)."
       paths = self._compile_t_file ()
       if paths == None :
          return
       root, src, cpp, py = paths
       script = os.path.join (root, "cmm", "run-t-basic.sh")
       if not os.path.isfile (script) :
          print ("missing script:", script)
          return
       self.runCommand ("sh " + _shell_quote (script) + " " + _shell_quote (cpp))

   def run_t_file_cmm (self) :
       "Generate .cpp + .py and compile/run the .cpp with cmm.bin (Qt 5)."
       paths = self._compile_t_file ()
       if paths == None :
          return
       root, src, cpp, py = paths
       script = os.path.join (root, "cmm", "run-t-cpp.sh")
       if not os.path.isfile (script) :
          print ("missing script:", script)
          return
       self.runCommand ("sh " + _shell_quote (script) + " " + _shell_quote (cpp))
       self.showDumpWhenFinished (os.path.splitext (cpp) [0] + ".dump", root)

   def showLink (self, ref) :
       """Link in Properties (cmm dump: item_decl, item_type, ...): select the
       node at that position in Classes, otherwise in Tree (its properties
       are shown) and open the editor at its line."""
       from tree import findTreeItemAt, showFoundItem
       fileName = indexToFileName (ref.src_file)
       line = ref.src_line
       column = getattr (ref, "src_column", 0) or 0
       for tree in (self.classes, self.tree) :
          name = ref.name () if hasattr (ref, "name") else None
          node = findTreeItemAt (tree, fileName, line, column, name)
          if node != None :
             self.leftTabs.setCurrentWidget (tree)
             showFoundItem (tree, node)
             break
       else :
          self.showStatus ("not in Classes or Tree: " + str (ref))
       self.loadFile (fileName, line, column)

   def showCmmDump (self, dump, root) :
       "Fill the Classes tab (declarations) and the Tree tab (AST) from a cmm dump."
       if not os.path.isfile (dump) :
          self.classes.clear ()
          self.tree.clear ()
          print ("no dump (compilation failed?):", dump)
          return
       from cmm_dump import showDump
       decl_cnt, ast_cnt = showDump (self, dump, root)
       self.showStatus ("C-- dump: " + str (decl_cnt) + " declarations, " +
                        str (ast_cnt) + " AST items (" + dump + ")")
       self.leftTabs.setCurrentWidget (self.classes)   # editor keeps the focus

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
          compiler = "g++" if fileName.endswith ((".cc", ".cpp", ".cxx")) else "gcc"
          options  = readEmbeddedOptions (fileName, compiler = compiler)   # from `// compile : ...`
          binary   = self.outputBinary (fileName)
          self.runCommand (compiler + " " + options + " " + fileName + " -o " + binary + " && " + binary)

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
       compiler = "g++" if fileName.endswith ((".cc", ".cpp", ".cxx")) else "gcc"
       options  = readEmbeddedOptions (fileName, compiler = compiler)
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
          compiler = "g++" if ext in (".cc", ".cpp", ".cxx") else "gcc"
          options  = readEmbeddedOptions (fileName, compiler = compiler)
          # synchronous: the binary must exist before Create Target
          cmd = [compiler, "-g"] + options.split () + [fileName, "-o", binary]
          print ("RUN:", " ".join (cmd))
          proc = subprocess.run (cmd, capture_output = True, text = True, cwd = root)
          sys.stdout.write (proc.stdout)
          sys.stdout.write (proc.stderr)
          if proc.returncode != 0 :
             print ("compile failed — see the output above")
             return
          target = binary
       else :
          target = fileName
       openDebugger (self, target)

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
          msg = ("PyQt5 WebEngine not available, install: "
                 "dnf install python3-qt5-webengine (Fedora)  or  "
                 "apt install python3-pyqt5.qtwebengine (Debian, Ubuntu)")
          print (msg, "-", e)
          self.showStatus (msg)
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
              "Project menu: run with C--, gcc build and run, gdb / LLDB debug\n"
              "Examples menu: C-- and T examples\n\n"
              "Git: https://github.com/zdenekzc/boef")
       QMessageBox.about (self, "About boef", msg)

# --------------------------------------------------------------------------

# Compiled artifacts (g++ inputs, generated parsers, .bin outputs)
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
