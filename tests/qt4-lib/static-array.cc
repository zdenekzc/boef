// static-array.cc - static const QPoint pts [] = { QPoint (1, 9), ... }; in a function: the size
// from the list
#include <QPoint>
#include <stdio.h>
#define PTSARRLEN(x) sizeof(x)/(sizeof(QPoint))
static int sum (const QPoint * p, int n) { int s = 0; for (int i = 0; i < n; i ++) s += p [i].x () * 10 + p [i].y (); return s; }
int f (int k)
{
    static const QPoint pts1 [] = { QPoint (1, 9), QPoint (1, 8), QPoint (0, 7) };
    static const QPoint pts2 [2] = { QPoint (2, 9), QPoint (3, 8) };
    return sum (pts1, PTSARRLEN (pts1)) + sum (pts2, 2) + k;
}
int main () { printf ("%d %d\n", f (0), f (1)); return 0; }
