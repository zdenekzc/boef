/* toaru-big-stack.c - main of a program of Qt on a stack of 16 MiB from the heap: the stack of a
 * program of ToaruOS has 512 KiB, the painting of the widgets of qedit (QTabBar with the style
 * sheet, QTextEngine::itemize with its QVarLengthArray of 4096 items, about 55 frames of cmm)
 * needs more on aarch64. Linked with ld --wrap=main (build-qedit.sh, QT_ISA=arm64): crt0 calls
 * __wrap_main, which calls the main of the program (__real_main) on the new stack by
 * gl_call_on_stack of ../../toaru-compile/cmm-toaru/glibc-rt-aarch64.S. */
#include <stdlib.h>

#define BIG_STACK_SIZE (16UL * 1024 * 1024)

extern int __real_main (int argc, char * * argv, char * * envp);
extern void * gl_call_on_stack (void * (* fn) (void *), void * arg, void * stack_top);

static int big_argc;
static char * * big_argv;
static char * * big_envp;
static int big_result;

static void * big_main (void * arg)
{
	(void) arg;
	big_result = __real_main (big_argc, big_argv, big_envp);
	return NULL;
}

int __wrap_main (int argc, char * * argv, char * * envp)
{
	char * stack = malloc (BIG_STACK_SIZE);
	if (stack == NULL) return __real_main (argc, argv, envp);
	big_argc = argc;
	big_argv = argv;
	big_envp = envp;
	gl_call_on_stack (big_main, NULL, stack + BIG_STACK_SIZE - 64);
	return big_result;
}
