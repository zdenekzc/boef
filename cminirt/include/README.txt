Nahradni hlavicky pro C-- (cmm.bin --pasm): deklarace v syntaxi cmm.g.
cmm.bin hleda #include <...> nejdriv zde (adresar include vedle cmm.bin);
deklarace z techto souboru se neprekladaji - funkce jsou v libc a v behove
knihovne ../cminirt.c (std::string => cm_string).
Nenalezene systemove hlavicky se ignoruji.

Samopreklad cmm (2026-11-05): limits.h, climits, setjmp.h, csetjmp, ctype.h, cctype,
stdint.h, cstdint, dlfcn.h, sys/mman.h, unistd.h.  Makra C (PROT_READ,
RTLD_DEFAULT, ...) jsou zde deklarovana jako vycet, promenna nebo funkce
se stejnymi hodnotami jako v glibc.

2026-11-07 (zdroje cmini a asm v _output/cmm-*): stdarg.h, cstdarg (va_list
jako typedef - v C typ z <stdarg.h>), sys/wait.h, sys/stat.h; stdio.h:
fseek, ftell, ferror, fileno, remove, vsnprintf, SEEK_SET .. SEEK_END a EOF
(vycet se stejnymi hodnotami jako makra);
unistd.h: fork, pipe, dup2, close, read, write, execvp, _exit, chdir, rmdir.
