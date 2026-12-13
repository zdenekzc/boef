/* fcntl.h - C-- (Linux x86-64) */
#ifndef CMM_FCNTL_H
#define CMM_FCNTL_H
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_ACCMODE 3
#define O_CREAT 0100
#define O_EXCL 0200
#define O_NOCTTY 0400
#define O_TRUNC 01000
#define O_APPEND 02000
#define O_NONBLOCK 04000
#define O_NDELAY O_NONBLOCK
#define O_SYNC 04010000
#define O_LARGEFILE 0
#define O_CLOEXEC 02000000
#define F_DUPFD 0
#define F_GETFD 1
#define F_SETFD 2
#define F_GETFL 3
#define F_SETFL 4
#define FD_CLOEXEC 1
int open (const char * name, int flags, ...);
int open64 (const char * name, int flags, ...);
int creat (const char * name, int mode);
int fcntl (int fd, int cmd, ...);
#endif
