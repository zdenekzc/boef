// case E (n): with an enum of a header (PPK_CupsOptions of qpdf_p.h)
#include <QPrintEngine>
#include <stdio.h>
#define MY_KEY QPrintEngine::PrintEnginePropertyKey (0xfe00)
enum Local { LA, LB };
static int kind (QPrintEngine::PrintEnginePropertyKey key, Local l)
{
    int r = 0;
    switch (key)
    {
        case QPrintEngine::PPK_Creator: r = 1; break;
        case MY_KEY: r = 2; break;
        default: r = 3;
    }
    switch (int (l))
    {
        case Local (1): r += 10; break;
        default: break;
    }
    return r;
}
int main ()
{
    printf ("%d %d %d\n", kind (QPrintEngine::PPK_Creator, LA), kind (MY_KEY, LB), kind (QPrintEngine::PPK_Duplex, LA));
    return 0;
}
