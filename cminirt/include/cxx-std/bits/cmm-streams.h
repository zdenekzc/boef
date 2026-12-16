// bits/cmm-streams.h - for cmm reading the real libstdc++ (docs/library-headers.md). The
// operators << of the streams for texts, characters and strings, std::endl and std::getline are
// function templates of the headers; cmm does not make instances of them. Their instances for
// char are in libstdc++.so - declared here as functions of C with the names of those symbols,
// the parser of cmm calls them for stream << x (comp.cc lib_member_operator, lib_stream_call).
// Included by the wrappers <ostream>, <istream>, <string> of this directory, each part once,
// when the classes it names are declared.

#if defined (_GLIBCXX_OSTREAM) && ! defined (_CMM_STREAMS_OSTREAM)
#define _CMM_STREAMS_OSTREAM 1
extern "C"
{
// std::operator << (std::ostream &, const char *), (std::ostream &, char)
std::ostream & _ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_PKc (std::ostream & __out, const char * __s);
std::ostream & _ZStlsISt11char_traitsIcEERSt13basic_ostreamIcT_ES5_c (std::ostream & __out, char __c);
// std::endl (std::ostream &), std::flush (std::ostream &)
std::ostream & _ZSt4endlIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_ (std::ostream & __out);
std::ostream & _ZSt5flushIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_ (std::ostream & __out);
}
#endif

#if defined (_GLIBCXX_OSTREAM) && defined (_BASIC_STRING_H) && ! defined (_CMM_STREAMS_STRING_OUT)
#define _CMM_STREAMS_STRING_OUT 1
extern "C"
{
// std::operator << (std::ostream &, const std::string &)
std::ostream & _ZStlsIcSt11char_traitsIcESaIcEERSt13basic_ostreamIT_T0_ES7_RKNSt7__cxx1112basic_stringIS4_S5_T1_EE (std::ostream & __out, const std::string & __s);
}
#endif

#if defined (_GLIBCXX_ISTREAM) && defined (_BASIC_STRING_H) && ! defined (_CMM_STREAMS_STRING_IN)
#define _CMM_STREAMS_STRING_IN 1
extern "C"
{
// std::getline (std::istream &, std::string &), std::operator >> (std::istream &, std::string &)
std::istream & _ZSt7getlineIcSt11char_traitsIcESaIcEERSt13basic_istreamIT_T0_ES7_RNSt7__cxx1112basic_stringIS4_S5_T1_EE (std::istream & __in, std::string & __s);
std::istream & _ZStrsIcSt11char_traitsIcESaIcEERSt13basic_istreamIT_T0_ES7_RNSt7__cxx1112basic_stringIS4_S5_T1_EE (std::istream & __in, std::string & __s);
}
#endif
