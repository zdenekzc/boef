// the name of a friend function in a method of its class is the function of the namespace
// (SignalAction.sa_handler = qt_signal_handler; in QSegfaultHandler::initialize - the symbol was
// QSegfaultHandler::qt_signal_handler); const T * p = 0; at the top level is a variable with
// external linkage (qMetaTypeGuiHelper of qmetatype.cpp was a local symbol)
#include <friend-func-value.h>
#include <stdio.h>
int FSeg::count = 0;
void fseg_handler (int sig) { FSeg::count += sig; }
void FSeg::initialize (FHandler * out) { * out = fseg_handler; fseg_handler (1); }
static const FHelper helpers [2] = { { 5 }, { 6 } };
const FHelper * fhelper_ptr = 0;
const char * ftext_ptr = "text";
int main ()
{
    FHandler h = 0;
    FSeg::initialize (& h);
    h (10);
    fhelper_ptr = helpers;
    printf ("%d %d %c\n", FSeg::calls (), fhelper_ptr [1].a, ftext_ptr [1]);
    return 0;
}
