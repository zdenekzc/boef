/* math.h - C-- */
#ifndef CMM_MATH_H
#define CMM_MATH_H
double sqrt (double x);
double pow (double x, double y);
double sin (double x);
double cos (double x);
double tan (double x);
double atan (double x);
double atan2 (double y, double x);
double exp (double x);
double log (double x);
double fabs (double x);
double floor (double x);
double ceil (double x);
double fmod (double x, double y);
#define HUGE_VAL (1e300 * 1e300)   /* infinity */
#endif
