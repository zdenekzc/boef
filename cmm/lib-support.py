#!/usr/bin/env python3
# lib-support.py - support code for a program compiled by cmm --lib-headers, in one file of C++
# for g++ (instead of compiling the sources of the program by g++ once more):
#
#   cmm.bin --lib-headers --mangle=itanium --lib-uses X.uses --pasm X.asm X.cc     (every source)
#   python3 lib-support.py [-u undefined.sym] -o support.cc *.uses
#   g++ -fkeep-inline-functions -fno-access-control -c support.cc    (the options and -D of the program)
#
# cmm does not make what C++ makes "where it is used": inline functions of headers, methods of
# instances of templates, implicit constructors. (The virtual tables, the type information, the
# thunks and the implicit destructors of the classes are written by cmm itself.) The file:
#   - includes the headers the units have read (lines I of the .uses files) - with
#     -fkeep-inline-functions g++ makes the code of their inline functions;
#   - declares the classes defined in the sources themselves (lines C: pointers to them are
#     arguments of templates);
#   - calls every method of an instance of a template that a unit calls (lines S; in a function
#     that never runs) - g++ makes the code of the method;
#   - with -u FILE (symbols the linker still misses): calls them too - implicit constructors,
#     destructors and operators = of classes that are not templates.
# The types are taken from the symbols (c++filt). -fno-access-control: the calls reach protected
# and private members.

import os
import re
import subprocess
import sys


def demangle (symbols) :
    if len (symbols) == 0 :
       return [ ]
    out = subprocess.run (["c++filt"], input = "\n".join (symbols) + "\n", capture_output = True, text = True).stdout
    return out.split ("\n") [ : len (symbols)]


def split_top (text, sep) :
    # split at sep outside of < > ( ) [ ]
    result = [ ]
    depth = 0
    cur = ""
    i = 0
    while i < len (text) :
        c = text [i]
        if c in "<([" :
           depth += 1
        elif c in ">)]" :
           depth -= 1
        if depth == 0 and text.startswith (sep, i) :
           result.append (cur)
           cur = ""
           i += len (sep)
           continue
        cur += c
        i += 1
    result.append (cur)
    return result


class Func :
    pass


ctor_count = 0
ctor_items = [ ]   # definitions at the level of the file


def parse (name) :
    # "Class<A>::method(P1, P2) const" => Func (cls, fn, params, const, rvalue); None: not a function
    if "(" not in name or name.startswith (("vtable for", "typeinfo", "VTT for", "guard variable", "non-virtual thunk",
                                           "virtual thunk", "construction vtable", "typeinfo name")) :
       return None
    # an instance of a function template (the name starts with its result type: "std::ostream&
    # std::operator<< <std::char_traits<char> >(std::ostream&, char const*)"): in a library
    # (libstdc++.so has those of the streams) - nothing to make here
    angle = 0
    for i, c in enumerate (name) :
        if c == "<" : angle += 1
        elif c == ">" : angle -= 1
        elif c == "(" and angle == 0 : break
        elif c == " " and angle == 0 and not name [ : i].endswith ("operator") and not name [i + 1 : ].startswith (("const", "volatile")) :
           head = name [ : i]
           if not head.split ("::") [-1].startswith ("operator") :
              return None
    # the parameter list: the last top-level ( ... ) group
    depth = 0
    start = -1
    end = -1
    i = len (name) - 1
    while i >= 0 :
        c = name [i]
        if c == ")" :
           if depth == 0 :
              end = i
           depth += 1
        elif c == "(" :
           depth -= 1
           if depth == 0 :
              start = i
              break
        i -= 1
    if start < 0 or end < 0 :
       return None
    head = name [ : start]
    tail = name [end + 1 : ].strip ()
    f = Func ()
    f.const = tail.startswith ("const")
    f.rvalue = tail.endswith ("&&")
    # "operator()" is a part of the name: operator()(int) - the group found is the parameters
    params = name [start + 1 : end].strip ()
    f.params = [ p.strip () for p in split_top (params, ",") ] if params not in ("", "void") else [ ]
    # a result type before the name (instance of a function template): "T f<T>(...)" - not handled
    parts = split_top (head, "::")
    if any (" " in p and not p.startswith ("operator") and "<" not in p for p in parts [ : 1]) :
       return None
    if " " in head and not "operator" in head :
       # a space outside of template arguments: a result type
       flat = re.sub (r"<[^<>]*>", "", head)
       while re.search (r"<[^<>]*>", flat) :
           flat = re.sub (r"<[^<>]*>", "", flat)
       if " " in flat :
          return None
    f.fn = parts [-1]
    f.cls = "::".join (parts [ : -1])
    return f


def cls_base_name (cls) :
    last = split_top (cls, "::") [-1]
    return re.sub (r"<.*$", "", last)


def args_text (params) :
    return ", ".join ("cm_arg <" + p + "> ()" for p in params)


def use_statement (f) :
    args = args_text (f.params)
    if f.cls == "" :
       return f.fn + " (" + args + ");"
    if f.cls == "std" :
       # a function of the namespace (a friend operator of an instance of a class template of
       # libstdc++: std::operator!= (const _Rb_tree_const_iterator <...> &, ...))
       # (a friend defined in its class is found only by its arguments: written as the operator)
       m = re.match (r"^operator\s*(==|!=|<=|>=|<|>|\+|-)$", f.fn)
       if m and len (f.params) == 2 :
          return "(void) (cm_arg <" + f.params [0] + "> () " + m.group (1) + " cm_arg <" + f.params [1] + "> ());"
       return "std::" + f.fn + " (" + args + ");"
    cv = "const " if f.const else ""
    if f.fn == cls_base_name (f.cls) :
       # constructor: as the constructor of the base of a class defined for it (the class can be
       # abstract - no object of it can be made here)
       global ctor_count
       ctor_count += 1
       name = "cm_ctor_" + str (ctor_count)
       plist = ", ".join (p + " a" + str (k) for k, p in enumerate (f.params))
       alist = ", ".join ("static_cast <" + p + " &&> (a" + str (k) + ")" if not p.endswith (("&", "*")) and not re.match (r"^(unsigned |signed )?(int|long|short|char|bool|double|float)\b", p)
                          else "a" + str (k) for k, p in enumerate (f.params))
       ctor_items.append ("struct " + name + " : " + f.cls + " { " + name + " (" + plist + "); };\n" +
                          name + "::" + name + " (" + plist + ") : " + f.cls + " (" + alist + ") { }")
       return "// (constructor: " + name + ")"
    if f.fn.startswith ("~") :
       return "{ typedef " + f.cls + " T; ((T *) nullptr)->~T (); }"
    obj = "((" + cv + f.cls + " *) nullptr)"
    if f.rvalue :
       return "static_cast <" + cv + f.cls + " &&> (* " + obj + ")." + f.fn + " (" + args + ");"
    return obj + "->" + f.fn + " (" + args + ");"


def uses_local_class (name, local_names) :
    # a class defined in a source (lines C) used as an object (not through a pointer)
    for c in local_names :
        for m in re.finditer (r"(?<![A-Za-z0-9_])" + re.escape (c) + r"(?![A-Za-z0-9_])", name) :
            if not name [m.end () : ].lstrip ().startswith ("*") :
               return True
    return False


def main () :
    out_name = ""
    undef_name = ""
    files = [ ]
    args = sys.argv [1 : ]
    while len (args) > 0 :
        a = args.pop (0)
        if a == "-o" :
           out_name = args.pop (0)
        elif a == "-u" :
           undef_name = args.pop (0)
        else :
           files.append (a)
    if out_name == "" or len (files) == 0 :
       print ("usage: lib-support.py [-u undefined.sym] -o support.cc X.uses ...", file = sys.stderr)
       sys.exit (2)

    includes = [ ]
    symbols = [ ]
    classes = [ ]
    for name in files :
        for line in open (name) :
            line = line.rstrip ("\n")
            kind = line [ : 2]
            value = line [2 : ]
            if kind == "I " and value not in includes :
               includes.append (value)
            elif kind == "C " and value not in classes :
               classes.append (value)
            elif kind == "S " and value not in symbols :
               symbols.append (value)
    undefined = [ ]
    if undef_name != "" :
       undefined = [ s.strip () for s in open (undef_name) if s.strip () != "" ]

    out = [ ]
    out.append ("/* support code for a program compiled by cmm --lib-headers - generated by cmm/lib-support.py,")
    out.append ("   compiled by g++ -fkeep-inline-functions -fno-access-control */")
    out.append ("")
    out.append ("#include <new>")
    out.append ("#include <type_traits>")
    out.append ("")
    count = 0
    for path in includes :
        low = path.lower ()
        if low.endswith ((".cc", ".cpp", ".c", ".moc", ".cxx", ".inc")) :
           continue   # the sources themselves (and code of moc included in them)
        if "/cmm/include/" in path or "/cminirt/include/" in path or "/cmm/lib/" in path :
           continue   # replacement headers of cmm
        if not os.path.isfile (path) :
           continue
        if "/X11/" in path :
           continue   # headers of C (Xlib: typedef XID Window; - its names collide with classes of the program)
        # a header that is a part of one source ("... which includes this file at the place of
        # the class", docs/refactoring.md R7): it cannot be read alone
        try :
           with open (path, errors = "replace") as hf :
              if "includes this file at the place" in hf.read (600) :
                 continue
        except OSError :
           pass
        out.append ("#include \"" + os.path.abspath (path) + "\"")
        count += 1
    out.append ("")
    if len (classes) > 0 :
       out.append ("/* classes defined in the sources themselves (only declared here: pointers to them) */")
       for c in classes :
           out.append (c + ";")
       out.append ("")
    out.append ("/* a value of the type T for a call that never runs (the exact type selects the overload) */")
    out.append ("template <class T> T && cm_arg () { return static_cast <T &&> (* (typename std::remove_reference <T>::type *) nullptr); }")
    out.append ("")

    local_names = [ c.split () [-1] for c in classes ]
    out.append ("/* ---- methods of instances of templates the units call (never run) ---- */")
    out.append ("")
    out.append ("void cm_lib_uses ()")
    out.append ("{")
    nuses = 0
    done = set ()
    for sym, name in zip (symbols, demangle (symbols)) :
        f = parse (name)
        if f is None or ("<" not in f.cls and not (f.cls == "std" and "<" in name)) :
           continue
        if uses_local_class (name, local_names) :
           continue   # an object of a class defined only in a source: not known here
        done.add (sym)
        out.append ("   // " + name)
        out.append ("   " + use_statement (f))
        nuses += 1
    out.append ("}")
    out.append ("")

    nundef = 0
    if len (undefined) > 0 :
       out.append ("/* ---- symbols the linker missed: implicit constructors, destructors, operators = (never run) ---- */")
       out.append ("")
       out.append ("void cm_lib_uses_undefined ()")
       out.append ("{")
       for sym, name in zip (undefined, demangle (undefined)) :
           if sym in done :
              continue
           f = parse (name)
           if f is None or uses_local_class (name, local_names) :
              out.append ("   // not made here: " + name)
              continue
           out.append ("   // " + name)
           out.append ("   " + use_statement (f))
           nundef += 1
       out.append ("}")
       out.append ("")
    if len (ctor_items) > 0 :
       out.append ("/* ---- constructors (called as constructors of a base) ---- */")
       out.append ("")
       for item in ctor_items :
           out.append (item)
       out.append ("")

    open (out_name, "w").write ("\n".join (out) + "\n")
    print ("  " + out_name + ": " + str (count) + " headers, " + str (nuses) +
           " methods of template instances" + (", " + str (nundef) + " from the linker" if undef_name != "" else ""))


main ()
