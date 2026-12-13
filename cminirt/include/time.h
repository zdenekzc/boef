/* time.h - C-- (Linux x86-64) */
#ifndef CMM_TIME_H
#define CMM_TIME_H
typedef long time_t;
typedef long clock_t;
struct timespec { long tv_sec; long tv_nsec; };
struct tm { int tm_sec; int tm_min; int tm_hour; int tm_mday; int tm_mon; int tm_year; int tm_wday; int tm_yday; int tm_isdst; long tm_gmtoff; const char * tm_zone; };
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1
#define CLOCKS_PER_SEC 1000000
time_t time (time_t * t);
clock_t clock ();
int clock_gettime (int clock, timespec * ts);
int nanosleep (const timespec * req, timespec * rem);
tm * localtime (const time_t * t);
tm * gmtime (const time_t * t);
tm * localtime_r (const time_t * t, tm * result);
tm * gmtime_r (const time_t * t, tm * result);
time_t mktime (tm * t);
void tzset ();
#endif
