// mutable struct stat64 st; as a member of a class of a header (qfsfileengine_p.h)
#include <stat-member.h>
#include <stdio.h>
bool StatPriv::isDir () const
{
    if (::stat64 ("/", & st) != 0) return false;
    return (st.st_mode & S_IFMT) == S_IFDIR;
}
int main ()
{
    StatPriv p;
    ::stat ("/etc/passwd", & p.plain);
    printf ("%d %d\n", p.isDir () ? 1 : 0, S_ISREG (p.plain.st_mode) ? 1 : 0);
    return 0;
}
