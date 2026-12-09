/* sys/wait.h - C-- (v C <sys/wait.h>; WIFEXITED, ... jsou v C makra) */
#ifndef CMM_SYS_WAIT_H
#define CMM_SYS_WAIT_H
#include <unistd.h>
pid_t waitpid (pid_t pid, int * status, int options);
bool WIFEXITED (int status);
bool WIFSIGNALED (int status);
int WEXITSTATUS (int status);
int WTERMSIG (int status);
#endif
