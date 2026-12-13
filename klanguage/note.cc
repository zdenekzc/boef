
/* note.cc */

#include "note.h"

#include <QString>

namespace Easy {

/* ----------------------------------------------------------------------- */

#ifndef NOTEVIEW

void note_open (QString text) { }
void note_close () { }

void note (QString text) { }

void note_top (QString text) { }

void note_restart (QString text) { }

#endif

/* ----------------------------------------------------------------------- */

} // end of namespace
