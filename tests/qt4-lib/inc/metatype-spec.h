// the metatypes of Qt 4.4.3 (qmetatype.h) without the Qt of the system (Qt 4.8 adds
// QtPrivate::QMetaTypeIdHelper): explicit specializations of QMetaTypeId / QMetaTypeId2 by
// macros, for a typedef (Q_DECLARE_BUILTIN_METATYPE (ulong, ULong), QVariantList), a nested type
// (QTextOption::Tab) and a pointer (QGraphicsItem *), qRegisterMetaType with f <T> as a value
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct MType
{
    enum Type { Int = 2, ULong = 35, User = 256 };
    typedef void (* Destructor) (void *);
    typedef void * (* Constructor) (const void *);
    static int registerType (const char * name, Destructor d, Constructor c);
};
template <typename T> void mDeleteHelper (T * t) { delete t; }
template <typename T> void * mConstructHelper (const T * t) { if (! t) return new T (); return new T (* static_cast <const T *> (t)); }
template <typename T> struct MTypeId { enum { Defined = 0 }; };
template <typename T> struct MTypeId2
{
    enum { Defined = MTypeId <T>::Defined };
    static inline int qt_metatype_id () { return MTypeId <T>::qt_metatype_id (); }
};
template <typename T> int mRegisterMetaType (const char * typeName, T * = 0)
{
    typedef void * (* ConstructPtr) (const T *);
    ConstructPtr cptr = mConstructHelper <T>;
    typedef void (* DeletePtr) (T *);
    DeletePtr dptr = mDeleteHelper <T>;
    return MType::registerType (typeName, reinterpret_cast <MType::Destructor> (dptr), reinterpret_cast <MType::Constructor> (cptr));
}
template <typename T> inline int mMetaTypeId (T * = 0) { return MTypeId2 <T>::qt_metatype_id (); }
#define M_DECLARE_METATYPE(TYPE) \
    template <> \
    struct MTypeId< TYPE > \
    { \
        enum { Defined = 1 }; \
        static int qt_metatype_id() \
            { \
                static int metatype_id = 0; \
                if (!metatype_id) \
                    metatype_id = mRegisterMetaType< TYPE >(#TYPE, \
                               reinterpret_cast< TYPE *>(-1)); \
                return metatype_id; \
            } \
    };
#define M_DECLARE_BUILTIN_METATYPE(TYPE, NAME) \
    template<> struct MTypeId2<TYPE> \
    { \
        enum { Defined = 1, MetaType = MType::NAME }; \
        static inline int qt_metatype_id() { return MType::NAME; } \
    };
typedef unsigned long m_ulong;
M_DECLARE_BUILTIN_METATYPE (m_ulong, ULong)
M_DECLARE_BUILTIN_METATYPE (int, Int)
class MItem { public: int n; };
M_DECLARE_METATYPE (MItem *)
struct MOption { struct Tab { int position; }; };
M_DECLARE_METATYPE (MOption::Tab)
