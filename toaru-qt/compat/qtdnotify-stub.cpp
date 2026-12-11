/* QDnotifyFileSystemWatcherEngine::create() without the dnotify engine (ToaruOS has no
   dnotify): the same mangled symbol, an empty class declaration is enough */
class QDnotifyFileSystemWatcherEngine
{
public:
    static QDnotifyFileSystemWatcherEngine * create ();
};
QDnotifyFileSystemWatcherEngine * QDnotifyFileSystemWatcherEngine::create () { return 0; }
