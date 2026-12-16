// ext/alloc_traits.h - replacement of the header of libstdc++ for cmm reading the real C++
// standard library (docs/library-headers.md, "The real libstdc++ compiled"). The containers of
// libstdc++ take all their types (pointer, size_type, reference) and the allocation of memory
// from __gnu_cxx::__alloc_traits <Alloc>. The real one is built from std::allocator_traits:
// alias templates with decltype, variable templates and parameter packs, which cmm does not
// read. This one is written for std::allocator <T> only (the object has no data; the memory is
// operator new): the same types and the same layout of the containers.

#ifndef _EXT_ALLOC_TRAITS_H
#define _EXT_ALLOC_TRAITS_H 1

#include <bits/alloc_traits.h>

namespace __gnu_cxx
{

template <typename _Alloc>
struct __alloc_traits
{
   typedef _Alloc allocator_type;
   typedef typename _Alloc::value_type value_type;
   typedef value_type * pointer;
   typedef const value_type * const_pointer;
   typedef unsigned long size_type;
   typedef long difference_type;
   typedef value_type & reference;
   typedef const value_type & const_reference;

   static pointer allocate (_Alloc & __a, size_type __n) { return __a.allocate (__n); }
   static void deallocate (_Alloc & __a, pointer __p, size_type __n) { __a.deallocate (__p, __n); }
   static size_type max_size (const _Alloc & __a) { return size_type (-1) / sizeof (value_type) / 2; }

   template <typename _Tp>
   static void destroy (_Alloc & __a, _Tp * __p) { __p->~_Tp (); }
   template <typename _Tp>
   static void construct (_Alloc & __a, _Tp * __p) { ::new ((void *) __p) _Tp (); }
   template <typename _Tp, typename _Arg>
   static void construct (_Alloc & __a, _Tp * __p, const _Arg & __arg) { ::new ((void *) __p) _Tp (__arg); }

   static const _Alloc & _S_select_on_copy (const _Alloc & __a) { return __a; }
   static void _S_on_swap (_Alloc & __a, _Alloc & __b) { }
   static bool _S_propagate_on_copy_assign () { return false; }
   static bool _S_propagate_on_move_assign () { return true; }
   static bool _S_propagate_on_swap () { return false; }
   static bool _S_always_equal () { return true; }
   static bool _S_nothrow_move () { return true; }

   template <typename _Tp>
   struct rebind { typedef std::allocator <_Tp> other; };
};

}

#endif
