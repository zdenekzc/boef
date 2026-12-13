/* sys/types.h - C-- (Linux x86-64) */
#ifndef CMM_SYS_TYPES_H
#define CMM_SYS_TYPES_H
#include <stddef.h>
#include <unistd.h>
typedef int key_t;
typedef unsigned int uid_t;
typedef unsigned int gid_t;
typedef unsigned int mode_t;
typedef long off_t;
typedef long off64_t;
typedef unsigned long dev_t;
typedef unsigned long ino_t;
typedef unsigned long nlink_t;
typedef unsigned int socklen_t;
/* (glibc: sys/types.h includes sys/select.h - fd_set, FD_SETSIZE) */
#include <sys/select.h>
#endif
