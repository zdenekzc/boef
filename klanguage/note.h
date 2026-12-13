
/* note.h */

#ifndef NOTE_H
#define NOTE_H

class QString;

/* ----------------------------------------------------------------------- */

namespace Easy {

/* ----------------------------------------------------------------------- */

void note_open (QString text); // open branch
void note_close (); // close branch
void note (QString text);

void note_top (QString text); // add top level item
void note_restart (QString text); // re-initialize

/* ----------------------------------------------------------------------- */

} // end of namespace

#endif // NOTE_H
