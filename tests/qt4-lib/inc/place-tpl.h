// function templates of a header called with explicit arguments (v_construct <QString> (x, copy)
// and v_clear <QString> (d) of qvariant_p.h)
#include <QString>
#include <new>
struct PlaceData { union { void * ptr; int i; char c [8]; } data; int tag; };
template <class T> inline const T * place_cast (const PlaceData * d, T * = 0)
{
    return static_cast <const T *> (static_cast <const void *> (& d->data.c));
}
template <class T> inline void place_construct (PlaceData * x, const void * copy, T * = 0)
{
    if (copy) new (& x->data.ptr) T (* static_cast <const T *> (copy));
    else new (& x->data.ptr) T;
}
template <class T> inline void place_clear (PlaceData * d, T * = 0)
{
    (static_cast <T *> (static_cast <void *> (& d->data.c)))->~T ();
}
