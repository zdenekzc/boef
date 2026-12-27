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

#if defined (_GLIBCXX_OSTREAM) && ! defined (_CMM_STREAMS_OSTREAM_MANIP)
#define _CMM_STREAMS_OSTREAM_MANIP 1
extern "C"
{
// std::ostream::operator << (std::ios_base & (*) (std::ios_base &)): a manipulator without
// arguments - std::hex, std::dec, std::fixed, std::boolalpha, std::left ... (a member of the
// stream; called by its symbol, so that the name of a function is not taken for a number)
std::ostream & _ZNSolsEPFRSt8ios_baseS0_E (std::ostream & __out, std::ios_base & (* __f) (std::ios_base &));
}
#endif

#if defined (_GLIBCXX_ISTREAM) && ! defined (_CMM_STREAMS_ISTREAM_MANIP)
#define _CMM_STREAMS_ISTREAM_MANIP 1
extern "C"
{
// std::istream::operator >> (std::ios_base & (*) (std::ios_base &)), std::operator >> (std::istream &, char &)
std::istream & _ZNSirsEPFRSt8ios_baseS0_E (std::istream & __in, std::ios_base & (* __f) (std::ios_base &));
std::istream & _ZStrsIcSt11char_traitsIcEERSt13basic_istreamIT_T0_ES6_RS3_ (std::istream & __in, char & __c);
}
#endif

#if defined (_GLIBCXX_OSTREAM) && defined (_GLIBCXX_IOMANIP) && ! defined (_CMM_STREAMS_IOMANIP)
#define _CMM_STREAMS_IOMANIP 1
extern "C"
{
// std::operator << (std::ostream &, std::setw (n)) and the other manipulators with an argument
std::ostream & _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St5_Setw (std::ostream & __out, std::_Setw __f);
std::ostream & _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St13_Setprecision (std::ostream & __out, std::_Setprecision __f);
std::ostream & _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St8_Setbase (std::ostream & __out, std::_Setbase __f);
std::ostream & _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St12_Setiosflags (std::ostream & __out, std::_Setiosflags __f);
std::ostream & _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St14_Resetiosflags (std::ostream & __out, std::_Resetiosflags __f);
std::ostream & _ZStlsIcSt11char_traitsIcEERSt13basic_ostreamIT_T0_ES6_St8_SetfillIS3_E (std::ostream & __out, std::_Setfill <char> __f);
}
#endif
