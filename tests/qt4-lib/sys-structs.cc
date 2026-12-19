// structs of C of the system as members and variables: fd_set (the size of its array is
// 1024 / (8 * (int) sizeof (__fd_mask))), inotify_event (char name [] at its end), struct stat
#include <sys/select.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <QList>
struct SockType { QList <int> list; fd_set select_fds; fd_set enabled_fds; };
struct Priv { int n; SockType sn_vec [3]; int tail; };
int main ()
{
    fd_set fds;
    FD_ZERO (& fds);
    FD_SET (5, & fds);
    FD_SET (70, & fds);
    Priv p;
    p.tail = 9;
    FD_ZERO (& p.sn_vec [1].select_fds);
    FD_SET (3, & p.sn_vec [1].select_fds);
    p.sn_vec [2].list.append (4);
    char buffer [256];
    inotify_event * ev = (inotify_event *) buffer;
    ev->wd = 2; ev->len = 4;
    struct stat st;
    int r = ::stat ("/", & st);
    printf ("%d %d %d %d %d %d\n", (int) sizeof (fd_set), (int) sizeof (inotify_event), FD_ISSET (70, & fds) ? 1 : 0, FD_ISSET (6, & fds) ? 1 : 0,
            (int) sizeof (Priv), (FD_ISSET (3, & p.sn_vec [1].select_fds) ? 1 : 0) + p.tail + p.sn_vec [2].list.size ());
    printf ("%d %d\n", r, S_ISDIR (st.st_mode) ? 1 : 0);
    return 0;
}
