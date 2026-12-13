Replacement headers for C++ library headers read by cmm (cmm.bin -isystem DIR, comp.cc
lib_parse).  This directory is searched before the library directories and before the
C-- system headers (..); headers of the C++ standard library that are not here are ignored
(names std::x <...> without a declaration are accepted as types).

  limits       declaration of std::numeric_limits (Qt specializes it)
  GL/gl.h      basic OpenGL types (GLenum, GLint, ...) for QtGui/qopengl*.h
  vector       std::vector <T> (layout of libstdc++: three pointers)
  deque, map   std::deque <T>, std::map <K, V>: only as members of other classes (their size)
  istream      std::istream, std::ostream, std::getline
  fstream      std::ifstream, std::ofstream
  sstream      std::stringstream
  iostream     includes istream
               (these four: for sources compiled with --lib-headers, qview/opt.cc; the code of
               the classes is in the standard library of g++, sizes for x86-64)

Add a header here only when a library header or a source compiled with --lib-headers needs
a declaration from it.
