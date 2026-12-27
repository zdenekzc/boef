#!/bin/sh
# test-getenv.sh - no compiler reads an environment variable (docs/env-options.md):
# every switch of cmm, cmini and pasm is an option, listed by --help. Allowed: TMPDIR of
# cmini (the convention of the system) and the getenv that a compiled program calls
# (the text of the runtime library in cmini/instr.c, a comment in comp-token.cc).
cd "$(dirname "$0")" || exit 2
found=$(grep -n "getenv *(" *.cc *.h *.inc ../cmini/*.c ../cmini/*.h ../asm/*.c ../asm/*.h 2> /dev/null |
        grep -v 'getenv ("TMPDIR")' | grep -v '^comp-token.cc:.*getenv ("PATH")')
if [ -n "$found" ]
then
   echo "$found"
   echo "  getenv     FAIL  a switch read from the environment: make it an option (cmm_options in cmm_main.cc)"
   echo "  0 OK, 1 FAIL"
   exit 1
fi
echo "  getenv     OK    no environment variable is read by cmm, cmini, pasm"
echo "  1 OK, 0 FAIL"
