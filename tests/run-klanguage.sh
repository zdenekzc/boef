#!/bin/sh
# run-klanguage.sh - sestavi KDevelop plugin a otevre testovaci projekt C--.
# Dalsi argumenty se predaji programu kdevelop (napr. --open-session NAME).

set -eu

TESTS_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
TOP_DIR=$(CDPATH= cd -- "$TESTS_DIR/.." && pwd)
KLANGUAGE_DIR="$TOP_DIR/klanguage"
PROJECT_DIR=${KLANGUAGE_PROJECT_DIR:-"$KLANGUAGE_DIR/__project"}
SOURCE=${KLANGUAGE_SOURCE:-"$PROJECT_DIR/code.cmm"}
JOBS=${JOBS:-4}

# Na Fedore over RPM zavislosti drive, nez preklad skonci na chybejici hlavicce.
make -C "$KLANGUAGE_DIR" test-fedora

# Cil parser ma zavislost na cmm.g a generovacich skriptech; pregeneruje se
# pouze tehdy, kdyz je nektera zavislost novejsi nez parsing/.parser.stamp.
make -C "$KLANGUAGE_DIR" parser

# Cil install sestavi plugin a nakopiruje jej i MIME definici do _library,
# odkud je pri spusteni nacte klanguage/start.
make -C "$KLANGUAGE_DIR" -j"$JOBS" install

# --project v KDevelop 26 pouze vybere existujici session. Novy projekt se
# otevre z pozicniho argumentu s adresarem obsahujicim .kdev4 soubor.
exec "$KLANGUAGE_DIR/start" "$SOURCE" "$PROJECT_DIR" "$@"
