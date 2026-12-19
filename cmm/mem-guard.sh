#!/bin/sh
# mem-guard.sh COMMAND ... - run a command and stop it when it takes too much memory
#   The command runs in a session of its own; when the memory (Pss) of all its processes
#   together is over GUARD_KB (default 4500000, 4.5 GB) or it runs longer than GUARD_SEC
#   (default 1800) the whole session is killed and the exit code is 137.
#   For builds and tests with the headers of Qt and libstdc++ (cmm.bin took 2.6 GB and more
#   for one source before 2026-12-14; several at once used all the memory of the machine):
#     JOBS=3 sh cmm/mem-guard.sh sh qview/build-cmm-real.sh
#     GUARD_KB=3000000 sh cmm/mem-guard.sh make -C cmm test-libstdcxx
LIMIT=${GUARD_KB:-4500000}; SEC=${GUARD_SEC:-1800}
setsid "$@" &
pid=$!
start=$(date +%s)
while kill -0 $pid 2> /dev/null
do
   # (Pss: memory shared by the copies of a process - cmm --dcl, fork - is counted once)
   rss=$(for p in $(ps -o pid= -s $pid 2> /dev/null); do cat /proc/$p/smaps_rollup 2> /dev/null; done | awk '/^Pss:/ {s+=$2} END {print s+0}')
   [ "$rss" -gt 0 ] || rss=$(ps -o rss= -s $pid 2> /dev/null | awk '{s+=$1} END {print s+0}')
   now=$(date +%s)
   if [ "$rss" -gt "$LIMIT" ] || [ $((now - start)) -gt "$SEC" ]
   then
      echo "mem-guard: killed (resident memory $rss KB, $((now - start)) s)" >&2
      pkill -9 -s $pid
      wait $pid 2> /dev/null
      exit 137
   fi
   sleep 0.5
done
wait $pid
