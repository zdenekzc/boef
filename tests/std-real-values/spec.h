// spec.h - for spec.cc: full specializations of class templates (template <> struct ...)
#ifndef SPEC_H
#define SPEC_H
#include <cstdio>
// a static method of a full specialization called by an instance of a function template
// (Q_DECLARE_BUILTIN_METATYPE: QMetaTypeId2 <QColor>::qt_metatype_id () in qMetaTypeId <QColor> ())
class Color;
template <typename T> struct TypeId0 { enum { Defined = 0 }; };
template <typename T> struct TypeId { enum { Defined = TypeId0 <T>::Defined, IsBuiltIn = false }; static inline constexpr int type_id () { return TypeId0 <T>::type_id (); } };
template <typename T> struct TypeId <const T &> : TypeId <T> { };
template <typename T> struct TypeId <T &> { enum { Defined = false }; };
namespace Priv {
template <typename T, bool Defined = TypeId <T>::Defined> struct Helper { static inline constexpr int type_id () { return TypeId <T>::type_id (); } };
template <typename T> struct Helper <T, false> { static inline constexpr int type_id () { return -1; } };
}
template <typename T> inline constexpr int idOf () { return TypeId <T>::type_id (); }
template <> struct TypeId <Color> { enum { Defined = 1, IsBuiltIn = true, MetaType = 67 }; static inline constexpr int type_id () { return 67; } };
class Color { public: int rgb; };
class Var { public: template <typename T> inline T value () const { T t; t.rgb = idOf <T> (); return t; } };
// a full specialization declared and then defined, a base of an instance that its own methods
// name, methods defined outside of it (QListSpecialMethods <QString> of QStringList: join, self)
class Text { public: int n; };
template <typename T> struct Special { protected: ~Special () = default; };
template <typename T> class List : public Special <T> { public: int cnt; List () : cnt (2) { } };
template <> struct Special <Text>;
template <> struct Special <Text>
{
protected:
   ~Special () = default;
public:
   inline int join (const Text & sep) const;
   inline int join2 (int k) const { return k + self ()->cnt; }
private:
   inline List <Text> * self ();
   inline const List <Text> * self () const;
};
class TextList : public List <Text> { public: TextList () { } };
inline const List <Text> * Special <Text>::self () const { return static_cast <const List <Text> *> (this); }
inline int Special <Text>::join (const Text & sep) const { return sep.n * 10 + self ()->cnt; }
#endif
