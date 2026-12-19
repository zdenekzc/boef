// a friend function declared in a class of a header and named by a method of the class
// (friend void qt_signal_handler (int); of QSegfaultHandler, qcrashhandler_p.h)
typedef void (* FHandler) (int);
class FSeg
{
    friend void fseg_handler (int);
    static int count;
public:
    static void initialize (FHandler * out);
    static int calls () { return count; }
};
struct FHelper { int a; };
extern const FHelper * fhelper_ptr;   // (qMetaTypeGuiHelper: the target is const, the pointer a variable)
