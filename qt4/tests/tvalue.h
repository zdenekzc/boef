struct S8 { int w; int h; };
struct S16 { int x1; int y1; int x2; int y2; };
struct D16 { double x; double y; };
struct S32 { double a; double b; double c; double d; };
struct V1
{
    int base;
    int area (S8 s) const;
    int width (S16 r, int k) const;
    double len (D16 p, double z) const;
    double sum (S32 q, int k) const;
    S8 half (S8 s) const;
    S16 grow (S16 r, int d) const;
    D16 scale (D16 p, double f) const;
    S32 neg (S32 q) const;
    int mixed (int a, S16 r, S8 s, D16 p, S32 q, int b) const;
};
