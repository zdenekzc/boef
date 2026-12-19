# host.sh - the host tool chain for a program compiled by cmm against the real libstdc++
# (sourced by ../../qview/build-cmm-real.sh and ../build-cmm-real.sh; docs/gcc-in-qview-build.md
# part 5): the directories of the headers of libstdc++ and of C, the predefined macros of its
# compiler, the link. They are found WITHOUT running gcc / g++ when the installed libstdc++ is
# the one a copy of the macros is kept for (predef-TRIPLET-VERSION.h in this directory);
# otherwise, and with HOST_GXX=1, g++ is asked (g++ -E -v, g++ -dM -E) and is the driver of the
# linker.
#   host_probe FILE      sets STD (-isystem ...), HOST_DIR (the directory of gcc, "" = g++ is
#                        used), writes the macros to FILE; needs TOP
#   host_link OUT ERR ARGS...   links the program OUT from ARGS (objects, libraries, -l...),
#                        the messages of the linker go to ERR

host_probe ()
{
   STD=""; HOST_DIR=""
   if [ -z "$HOST_GXX" ]
   then
      HOST_V=$(ls /usr/include/c++ 2> /dev/null | grep '^[0-9][0-9.]*$' | sort -n | tail -1)
      HOST_T=$(cd /usr/include/c++/$HOST_V 2> /dev/null && ls -d *-linux* 2> /dev/null | head -1)
      HOST_DIR=/usr/lib/gcc/$HOST_T/$HOST_V
      HOST_PREDEF=$TOP/cmm/host/predef-$HOST_T-$HOST_V.h
      if [ -n "$HOST_V" ] && [ -n "$HOST_T" ] && [ -f $HOST_PREDEF ] && [ -f $HOST_DIR/crtbegin.o ] && [ -d $HOST_DIR/include ]
      then
         for d in /usr/include/c++/$HOST_V /usr/include/c++/$HOST_V/$HOST_T /usr/include/c++/$HOST_V/backward $HOST_DIR/include /usr/local/include /usr/include
         do [ -d "$d" ] && STD="$STD -isystem $d"
         done
         grep '^#define' $HOST_PREDEF > $1
      else
         echo "  (no copy of the predefined macros for libstdc++ $HOST_V $HOST_T: g++ is asked)"
         HOST_DIR=""
      fi
   fi
   if [ -z "$HOST_DIR" ]
   then
      for d in $(echo | g++ -std=c++11 -E -x c++ -v - 2>&1 |
                 sed -n '/#include <...> search starts here:/,/End of search list./p' | grep '^ ')
      do [ -d "$d" ] && STD="$STD -isystem $(cd $d && pwd)"
      done
      [ -n "$STD" ] || { echo "  FAIL: no include directories from g++ -E -v"; exit 2; }
      g++ -std=c++11 -dM -E -x c++ /dev/null | grep -v ' __cplusplus \| __STDC__ \|__has_include' > $1
   fi
}

host_link ()
{
   host_out=$1; host_err=$2; shift 2
   if [ -n "$HOST_DIR" ]
   then
      # the linker itself, with what the driver g++ adds: the start files of the C library and of
      # gcc, libstdc++, libgcc (the same order)
      CRT=/usr/lib64; [ -f $CRT/crt1.o ] || CRT=/usr/lib/x86_64-linux-gnu; [ -f $CRT/crt1.o ] || CRT=/usr/lib
      ld --build-id --eh-frame-hdr --hash-style=gnu -m elf_x86_64 -export-dynamic -dynamic-linker /lib64/ld-linux-x86-64.so.2 \
         --gc-sections --no-demangle -o $host_out $CRT/crt1.o $CRT/crti.o $HOST_DIR/crtbegin.o -L$HOST_DIR -L$CRT \
         "$@" -lstdc++ -lm -lgcc_s -lgcc -lc -lgcc_s -lgcc $HOST_DIR/crtend.o $CRT/crtn.o 2> $host_err
   else
      g++ -g -no-pie -Wl,--gc-sections -Wl,--no-demangle "$@" -rdynamic -o $host_out 2> $host_err
   fi
}
