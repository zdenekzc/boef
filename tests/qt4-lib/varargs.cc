// va_start / va_arg / va_end of functions and methods with ... (QString::sprintf, qWarning of Qt):
// the registers of the arguments, the arguments on the stack, va_list given to vsnprintf
#include <QString>
#include <stdarg.h>
#include <stdio.h>
static int sum (int n, ...)
{
    va_list ap;
    va_start (ap, n);
    int s = 0;
    for (int i = 0; i < n; i ++) s += va_arg (ap, int);
    va_end (ap);
    return s;
}
static double dsum (const char * label, int n, ...)
{
    va_list ap;
    va_start (ap, n);
    double s = 0;
    for (int i = 0; i < n; i ++) s += va_arg (ap, double);
    va_end (ap);
    printf ("%s ", label);
    return s;
}
static void say (const char * fmt, ...)
{
    char buf [100];
    va_list ap;
    va_start (ap, fmt);
    vsnprintf (buf, sizeof (buf), fmt, ap);
    va_end (ap);
    printf ("[%s]\n", buf);
}
static const char * nth (int n, ...)
{
    va_list ap;
    va_start (ap, n);
    const char * r = 0;
    for (int i = 0; i <= n; i ++) r = va_arg (ap, const char *);
    va_end (ap);
    return r;
}
static long vsum (int n, va_list ap)   // (va_arg of a va_list given as a parameter: vsprintf)
{
    long s = 0;
    for (int i = 0; i < n; i ++) s += va_arg (ap, long);
    return s;
}
static long lsum (int n, ...)
{
    va_list ap;
    va_start (ap, n);
    long s = vsum (n, ap);
    va_end (ap);
    return s;
}
struct Fmt
{
    char text [100];
    const char * set (const char * fmt, ...)
    {
        va_list ap;
        va_start (ap, fmt);
        vsnprintf (text, sizeof (text), fmt, ap);
        va_end (ap);
        return text;
    }
};
int main ()
{
    Fmt f;
    printf ("%s\n", f.set ("%d-%s-%g", 7, "q", 0.5));
    QString qs;
    qs.sprintf ("%d:%s", 12, "ab");
    printf ("%d %ld\n", qs.length (), lsum (7, 1L, 2L, 3L, 4L, 5L, 6L, 100000000000L));
    printf ("%d\n", sum (3, 1, 2, 3));
    printf ("%d\n", sum (8, 1, 2, 3, 4, 5, 6, 7, 8));
    printf ("%g\n", dsum ("d", 10, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.5));
    say ("%s=%d %.2f", "x", 42, 2.5);
    printf ("%s\n", nth (6, "a", "b", "c", "d", "e", "f", "g"));
    return 0;
}
