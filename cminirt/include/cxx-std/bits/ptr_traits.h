// bits/ptr_traits.h - replacement of the header of libstdc++ for cmm reading the real C++
// standard library (docs/library-headers.md, "The real libstdc++ compiled"). std::deque and
// others take the type of their pointers from __ptr_rebind <Ptr, T>, an alias template built
// on std::pointer_traits with decltype and alias templates of alias templates. This one is for
// plain pointers only (the pointers of std::allocator <T>): the same types and layouts.

#ifndef _PTR_TRAITS_H
#define _PTR_TRAITS_H 1

#include <bits/move.h>

namespace std
{

template <typename _Ptr>
struct pointer_traits
{
};

template <typename _Tp>
struct pointer_traits <_Tp *>
{
   typedef _Tp * pointer;
   typedef _Tp element_type;
   typedef long difference_type;
   static pointer pointer_to (element_type & __r) { return & __r; }
};

template <typename _Ptr, typename _Tp>
using __ptr_rebind = _Tp *;

template <typename _Tp>
inline _Tp * __to_address (_Tp * __ptr) { return __ptr; }

}

#endif
