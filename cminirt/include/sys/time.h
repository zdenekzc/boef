/* sys/time.h - C-- (Linux x86-64) */
#ifndef CMM_SYS_TIME_H
#define CMM_SYS_TIME_H
#include <time.h>
struct timeval { long tv_sec; long tv_usec; };
struct timezone { int tz_minuteswest; int tz_dsttime; };
int gettimeofday (timeval * tv, timezone * tz);
#endif
