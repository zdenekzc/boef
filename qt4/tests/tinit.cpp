// compiled by g++: uses the global objects of tinit-cmm.cpp
#include <QtGui/QtGui>
#include <stdio.h>
#include "tinit.h"
int main () { printf ("%d %s %s | %d %d %d %d\n", GI::count (), qPrintable (GI::text (0)), qPrintable (GI::text (1)), GI::color (0), GI::color (1), GI::color (2), GI::color (3)); return 0; }
