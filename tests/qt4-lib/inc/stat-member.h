// a member declared with an elaborated type of C (mutable struct stat64 st; of QFSFileEnginePrivate)
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
class StatPriv
{
public:
    StatPriv () : tried (0) { }
    bool isDir () const;
    int tried;
    mutable struct stat64 st;
    struct stat plain;
};
