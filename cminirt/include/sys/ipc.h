/* sys/ipc.h - C-- (Linux) */
#ifndef CMM_SYS_IPC_H
#define CMM_SYS_IPC_H
#include <sys/types.h>
#define IPC_CREAT 01000
#define IPC_EXCL 02000
#define IPC_NOWAIT 04000
#define IPC_RMID 0
#define IPC_SET 1
#define IPC_STAT 2
#define IPC_PRIVATE 0
key_t ftok (const char * path, int id);
#endif
