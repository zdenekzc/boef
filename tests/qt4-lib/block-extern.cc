// extern with a qualified type in a block (extern Qt::HANDLE qt_application_thread_id; in the
// constructor of QEventDispatcherUNIXPrivate): a declaration - it was a definition of a second
// variable (the text of the token :: was ":")
#include <QString>
#include <stdio.h>
namespace NS { typedef void * Handle; struct Pair { int a, b; }; }
struct Watcher
{
    bool main;
    Watcher () { extern NS::Handle app_handle; main = app_handle != 0; }
};
static int sum ()
{
    extern NS::Pair app_pair;
    extern Qt::HANDLE app_qt_handle;
    return app_pair.a + app_pair.b + (app_qt_handle != 0 ? 100 : 0);
}
NS::Handle app_handle = (NS::Handle) 16;
NS::Pair app_pair = { 3, 4 };
Qt::HANDLE app_qt_handle = (Qt::HANDLE) 8;
int main ()
{
    Watcher w;
    printf ("%d %d\n", w.main, sum ());
    return 0;
}
