#!/bin/sh
# census.sh - how much of the sources of Qt 4.4.3 cmm can read
#
#   Every .cpp of QtCore and QtGui that the reference build compiles (the list comes from the
#   log of make in ../_build/qt4/ref) is read by cmm.bin --lib-headers --uses: the headers
#   are library headers (declarations, bodies skipped), the source itself is read with its
#   bodies; a declaration or a statement that cannot be read is skipped and counted.
#   Result: ../_output/qt4/census.txt (one line per source: declarations and statements read,
#   skipped, or the fatal error) and a summary.  Reading is not compiling - this is the
#   upper bound of what the parser accepts today.
#
#   sh census.sh [PATTERN]     only sources whose path contains PATTERN

cd "$(dirname "$0")" || exit 2
TOP=$(cd .. && pwd)
SRC=$TOP/_library/qt4-cmm
REF=$TOP/_build/qt4/ref
OUT=$TOP/_build/qt4/census
CMM=${CMM:-$TOP/cmm/cmm.bin}
JOBS=${JOBS:-$(nproc 2> /dev/null || echo 2)}
[ -f $REF/make.log ] || { echo "!!! missing the reference build (sh qt4/build-ref.sh)"; exit 2; }
mkdir -p $OUT $TOP/_output/qt4

# sources of QtCore and QtGui compiled by the reference build (no moc output, no 3rdparty C)
cat $REF/make*.log | grep -E '^(g\+\+|gcc) -c ' | grep -oE '[^ ]+\.cpp$' | sort -u |
   grep -E '/src/(corelib|gui)/' | grep -v '/3rdparty/' | grep -- "${1:-/}" > $OUT/sources.txt

cat > $OUT/one.sh <<ONE
#!/bin/sh
# one source: \$1 = path
f=\$1
case \$f in
   */src/corelib/*) mod=corelib; defs="-D QT_BUILD_CORE_LIB -D HB_EXPORT=Q_CORE_EXPORT" ;;
   *)               mod=gui;     defs="-D QT_BUILD_GUI_LIB -D QT_RASTER_IMAGEENGINE -D QT_RASTER_PAINTENGINE -D QT_NO_FONTCONFIG -D QT_NO_FREETYPE -D QT_NO_OPENTYPE -D QT_NO_STYLE_MAC -D QT_NO_STYLE_WINDOWSVISTA -D QT_NO_STYLE_WINDOWSXP -D QT_NO_STYLE_WINDOWSCE -D QT_NO_STYLE_WINDOWSMOBILE -D Q_INTERNAL_QAPP_SRC -D QT_CORE_LIB" ;;
esac
name=\$(echo \$f | sed 's|.*/src/||; s|/|_|g; s|\\.cpp\$||')
cd \$(dirname \$f)
timeout 300 $CMM --lib-headers --uses $OUT/\$name.uses \\
   -D _REENTRANT -D QT_NO_QWS_MULTIPROCESS -D QT_NO_USING_NAMESPACE -D QT_NO_CAST_TO_ASCII -D QT_ASCII_CAST_WARNINGS \\
   -D QT_MOC_COMPAT -D QT_NO_DEBUG -D _LARGEFILE64_SOURCE -D _LARGEFILE_SOURCE \$defs \\
   -I $SRC/mkspecs/qws/linux-x86_64-g++ -I $SRC/src/\$mod -I $REF/include -I $REF/include/QtCore -I $REF/include/QtGui \\
   -I $REF/src/\$mod/global -I $SRC/src/3rdparty/zlib -I $SRC/src/3rdparty/libpng -I $SRC/src/3rdparty/harfbuzz/src \\
   -I $SRC/src/gui/dialogs -I $REF/src/\$mod/.moc/release-static-emb-x86_64 -I $REF/src/\$mod/.uic/release-static-emb-x86_64 \\
   -I $REF/src/\$mod \$f > $OUT/\$name.log 2>&1
code=\$?
line=\$(grep '^sources:' $OUT/\$name.log | sed 's/[^0-9 ]//g')
if [ \$code = 0 ] && [ -n "\$line" ]
then set -- \$line; echo "\$name	\$1	\$2	ok"
else echo "\$name	0	0	\$(grep -m1 'error: \\|Signal\\|abort' $OUT/\$name.log | cut -c1-160)"
fi
ONE
chmod +x $OUT/one.sh
xargs -P $JOBS -n 1 $OUT/one.sh < $OUT/sources.txt | sort > $TOP/_output/qt4/census.txt

awk -F '\t' '
   { n ++ }
   $4 == "ok" { ok ++; read += $2; skipped += $3; if ($3 == 0) clean ++ }
   $4 != "ok" { fatal ++ }
   END {
      printf "%d sources: %d read to the end (%d without a skipped item), %d with a fatal error\n", n, ok, clean, fatal
      if (read > 0) printf "%d declarations and statements read, %d skipped (%.1f %%)\n", read, skipped, 100.0 * skipped / read
   }' $TOP/_output/qt4/census.txt | tee $TOP/_output/qt4/census-summary.txt
echo "details: $TOP/_output/qt4/census.txt"
