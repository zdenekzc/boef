// a global initializer with casts of C of functions (the table of qblackraster.c / qgrayraster.c:
// (QT_FT_Raster_Render_Func) qt_ft_black_render) and with a global variable that is not const
// (static HB_AttributeFunction thai_attributes = 0; in the table of harfbuzz-shaper.cpp)
#include <stdio.h>
struct Inst { int a; };
typedef int (*NewFunc) (void *, void **);
typedef int (*RenderFunc) (void *, const void *);
struct Funcs { int format; NewFunc new_f; RenderFunc render_f; };
static int my_new (void * m, Inst ** r) { * r = 0; return m == 0 ? 1 : 9; }
static int my_render (Inst * r, const void * p) { return r == 0 && p == 0 ? 2 : 9; }
const Funcs funcs = { 7, (NewFunc) my_new, (RenderFunc) my_render };
static int counter = 5;
static const void * where = (const void *) & counter;
typedef void (*AttrFunc) (int);
static void attr_a (int) { }
static AttrFunc thai = 0;
static int base = 4;
struct Shaper { int id; AttrFunc attr; };
static const Shaper shapers [] = { { 1, attr_a }, { 2, thai }, { 3, (AttrFunc) attr_a } };
static int sizes [] = { base, 2 };
int main ()
{
    void * x;
    printf ("%d %d %d %d\n", funcs.format, funcs.new_f (0, & x), funcs.render_f (0, 0), where == & counter);
    printf ("%d %d %d %d\n", shapers [0].attr == attr_a, shapers [1].attr == 0, shapers [2].attr == attr_a, sizes [0] + sizes [1]);
    return 0;
}
