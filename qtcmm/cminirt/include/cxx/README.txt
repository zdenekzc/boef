Replacement headers for C++ library headers read by cmm (cmm.bin -isystem DIR, comp.cc
lib_parse).  This directory is searched before the library directories and before the
C-- system headers (..); headers of the C++ standard library that are not here are ignored
(names std::x <...> without a declaration are accepted as types).

  limits       declaration of std::numeric_limits (Qt specializes it)
  GL/gl.h      basic OpenGL types (GLenum, GLint, ...) for QtGui/qopengl*.h

Add a header here only when a library header needs a declaration from it.
