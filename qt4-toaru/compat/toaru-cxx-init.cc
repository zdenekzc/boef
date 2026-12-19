// toaru-cxx-init.cc - the streams of the static libstdc++ (cout, cerr) are constructed by an
// object std::ios_base::Init; <iostream> of libstdc++ 10 declares one in every unit that
// includes it, a static object of a header that cmm does not make. This one is the first
// object of the program (build-qedit.sh links this unit first).
#include <ios>
static std::ios_base::Init toaru_ios_init;
