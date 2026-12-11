#!/bin/sh
# test RewindInput::mark / rewind / LA (utils/textio.cc)
cd "$(dirname "$0")/.." || exit 2
OUT=../_build/test/rewind
mkdir -p $OUT
g++ -g -w -I . tests/test-rewind.cc textio.cc conv.cc str.cc inf.cc -o $OUT/test-rewind || exit 1
$OUT/test-rewind
