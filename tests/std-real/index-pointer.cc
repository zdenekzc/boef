// a [i]->x with an operator [] of a class of the source that gives a pointer; new T [n] of a class
// nested in another one
// cmm-needs: one-class
#include <stdio.h>
class Tess { public: struct Vertex { int x, y; }; int go (); };
class TessP
{
public:
   struct Vertex : public Tess::Vertex { int flags; };
   class Vertices
   {
   public:
      Vertices () { storage = new Vertex [4]; n = 4; }
      ~ Vertices () { delete [] storage; }
      Vertex * operator [] (int i) { return storage + i; }
      const Vertex * operator [] (int i) const { return storage + i; }
      int n; Vertex * storage;
   };
   Vertices vertices;
};
int Tess::go ()
{
   TessP p; TessP * d = & p;
   for (int i = 0; i < 4; i ++) { d->vertices [i]->x = i; d->vertices [i]->y = 2 * i; d->vertices [i]->flags = 1; }
   int s = 0;
   for (int i = 0; i < 4; i ++) s += d->vertices [i]->x + d->vertices [i]->y + d->vertices [i]->flags;
   return s;
}
int main () { Tess t; printf ("%d\n", t.go ()); return 0; }
