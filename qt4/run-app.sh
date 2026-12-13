#!/bin/sh
# run-app.sh PROGRAM [ARGS] - runs a program of Qt 4 (QWS) for the tests: first removes the font
# data base that Qt keeps in /tmp/qtembedded-0/fonts. A program with wrong code (a source of the
# mixed build that runs wrong) can leave a broken one there, and every later program - also the
# reference one of g++ - then draws its texts as boxes.
rm -f /tmp/qtembedded-0/fonts/fontdb
exec "$@"
