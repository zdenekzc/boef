Nahradni hlavicky pro C-- (cmm.bin --c): deklarace v syntaxi cmm.g.
cmm.bin hleda #include <...> nejdriv zde (adresar include vedle cmm.bin);
deklarace z techto souboru c2c.cc do C nevypisuje - vystup ma vlastni
#include <stdio.h>, ... a "cminirt.h" (std::string => cm_string).
Nenalezene systemove hlavicky se ignoruji.

Samopreklad cmm (2026-11-05): limits.h, climits, setjmp.h, csetjmp, ctype.h, cctype,
stdint.h, cstdint, dlfcn.h, sys/mman.h, unistd.h, ffi.h (libffi).  Makra C
(PROT_READ, RTLD_DEFAULT, FFI_FN, ...) jsou zde deklarovana jako vycet, promenna
nebo funkce - ve vystupu C zustane jmeno a plati makro z <x.h>.  c2c.cc vlozi
#include <x.h> pro kazdou pouzitou hlavicku x.h (i sys/x.h), cx => <x.h>.

2026-11-07 (zdroje cmini a asm v _output/cmm-*): stdarg.h, cstdarg (va_list
jako typedef - v C typ z <stdarg.h>), sys/wait.h, sys/stat.h; stdio.h:
fseek, ftell, ferror, fileno, remove, vsnprintf, SEEK_SET .. SEEK_END a EOF
(vycet se stejnymi hodnotami jako makra - plati i v nasm, pasm, llvm);
unistd.h: fork, pipe, dup2, close, read, write, execvp, _exit, chdir, rmdir.
