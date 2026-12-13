/* sys/shm.h - C-- (Linux x86-64) */
#ifndef CMM_SYS_SHM_H
#define CMM_SYS_SHM_H
#include <sys/ipc.h>
#define SHM_RDONLY 010000
#define SHM_RND 020000
struct shmid_ds { long __data [14]; };
int shmget (key_t key, size_t size, int flags);
void * shmat (int id, const void * addr, int flags);
int shmdt (const void * addr);
int shmctl (int id, int cmd, shmid_ds * buf);
#endif
