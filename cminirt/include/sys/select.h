/* sys/select.h - C-- (Linux x86-64) */
#ifndef CMM_SYS_SELECT_H
#define CMM_SYS_SELECT_H
#include <sys/time.h>
struct fd_set { long fds_bits [16]; };
#define FD_SETSIZE 1024
#define FD_ZERO(s) memset ((s), 0, sizeof (fd_set))
#define FD_SET(fd, s) ((s)->fds_bits [(fd) / 64] |= (1L << ((fd) % 64)))
#define FD_CLR(fd, s) ((s)->fds_bits [(fd) / 64] &= ~ (1L << ((fd) % 64)))
#define FD_ISSET(fd, s) (((s)->fds_bits [(fd) / 64] & (1L << ((fd) % 64))) != 0)
int select (int n, fd_set * r, fd_set * w, fd_set * e, timeval * timeout);
#endif
