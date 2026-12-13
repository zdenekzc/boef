/* cmfb-mem.c - cmfb.h without a screen: the frame buffer is memory, the events come from
   a script (environment variable CMFB_SCRIPT), pictures are written to files.  For tests.

   Script, one command on a line (cmfb_poll executes the next line on each call):
      wait N                      N empty polls (lets the application draw)
      mouse X Y BUTTONS           mouse event
      click X Y                   left button down and up at X, Y
      key CODE UNICODE MODS P     key event (P: 1 press, 0 release); CODE and UNICODE decimal
      type TEXT                   press and release for each character of TEXT
      dump FILE.ppm               writes the frame buffer (PPM, P6)
      hash                        prints "hash XXXXXXXX" (FNV-1a of the pixels) to stdout
      b64                         the RGB pixels as base64 on stdout ("b64 W H" ... "b64 end") - a
                                  screenshot over a serial line when a file cannot be taken out
      quit                        event CMFB_QUIT */

#include "cmfb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned int * fb_pixels = 0;
static int fb_width = 0;
static int fb_height = 0;
static FILE * script = 0;
static int waiting = 0;
static CmFbEvent pending [64];
static int pending_count = 0;
static int pending_pos = 0;

unsigned int * cmfb_open (int width, int height)
{
   const char * name = getenv ("CMFB_SCRIPT");
   fb_width = width;
   fb_height = height;
   fb_pixels = (unsigned int *) calloc ((size_t) width * height, sizeof (unsigned int));
   if (name != 0) script = fopen (name, "r");
   return fb_pixels;
}

void cmfb_close (void)
{
   if (script != 0) fclose (script);
   script = 0;
   free (fb_pixels);
   fb_pixels = 0;
}

void cmfb_flush (int x, int y, int width, int height)
{
   (void) x; (void) y; (void) width; (void) height;
}

static void push (CmFbEvent e)
{
   if (pending_count < 64) pending [pending_count ++] = e;
}

static void push_key (int key, int unicode, int modifiers, int press)
{
   CmFbEvent e;
   memset (& e, 0, sizeof (e));
   e.kind = CMFB_KEY;
   e.key = key;
   e.unicode = unicode;
   e.modifiers = modifiers;
   e.press = press;
   push (e);
}

static void push_mouse (int x, int y, int buttons)
{
   CmFbEvent e;
   memset (& e, 0, sizeof (e));
   e.kind = CMFB_MOUSE;
   e.x = x;
   e.y = y;
   e.buttons = buttons;
   push (e);
}

static void dump (const char * name)
{
   FILE * f = fopen (name, "wb");
   int i;
   if (f == 0) return;
   fprintf (f, "P6\n%d %d\n255\n", fb_width, fb_height);
   for (i = 0; i < fb_width * fb_height; i ++)
   {
      unsigned int p = fb_pixels [i];
      fputc ((int) ((p >> 16) & 255), f);
      fputc ((int) ((p >> 8) & 255), f);
      fputc ((int) (p & 255), f);
   }
   fclose (f);
}

/* b64 - the RGB pixels of the frame buffer as base64 on stdout, so that a headless
   machine can show the picture (the serial line is the only channel out of the VM);
   four base64 characters per pixel, "b64 W H" and "b64 end" delimit the data */
static void b64 (void)
{
   static const char t [] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
   int i, col = 0;
   printf ("b64 %d %d\n", fb_width, fb_height);
   for (i = 0; i < fb_width * fb_height; i ++)
   {
      unsigned int p = fb_pixels [i];
      unsigned int r = (p >> 16) & 255u;
      unsigned int g = (p >> 8) & 255u;
      unsigned int b = p & 255u;
      putchar (t [r >> 2]);
      putchar (t [((r & 3u) << 4) | (g >> 4)]);
      putchar (t [((g & 15u) << 2) | (b >> 6)]);
      putchar (t [b & 63u]);
      col += 4;
      if (col >= 76) { putchar ('\n'); col = 0; }
   }
   if (col != 0) putchar ('\n');
   printf ("b64 end\n");
   fflush (stdout);
}

static unsigned int hash (void)
{
   unsigned int h = 2166136261u;
   int i;
   for (i = 0; i < fb_width * fb_height; i ++)
   {
      unsigned int p = fb_pixels [i] & 0xffffffu;
      h = (h ^ (p & 255)) * 16777619u;
      h = (h ^ ((p >> 8) & 255)) * 16777619u;
      h = (h ^ ((p >> 16) & 255)) * 16777619u;
   }
   return h;
}

/* reads script lines until an event is ready or a wait starts */
/* words - splits the line in place and returns the number of words (at most max);
   ToaruOS sscanf understands only %d and %u, not %s, so the script is parsed by hand */
static int words (char * line, char * w [], int max)
{
   int n = 0;
   char * p = line;
   while (* p != 0 && n < max)
   {
      while (* p == ' ' || * p == '\t') p ++;
      if (* p == 0 || * p == '\n') break;
      w [n ++] = p;
      while (* p != 0 && * p != ' ' && * p != '\t' && * p != '\n') p ++;
      if (* p != 0) * p ++ = 0;
   }
   return n;
}

static void run_script (void)
{
   char line [512];
   while (pending_pos >= pending_count && waiting == 0 && script != 0)
   {
      char * w [6];
      int n;
      pending_count = 0;
      pending_pos = 0;
      if (fgets (line, sizeof (line), script) == 0)
      {
         fclose (script);
         script = 0;
         break;
      }
      if (line [0] == '#') continue;
      if (strncmp (line, "type", 4) == 0)
      {
         const char * p = line + 4;
         while (* p == ' ') p ++;
         while (* p != 0 && * p != '\n' && pending_count < 62)
         {
            int ch = (unsigned char) * p;
            int key = ch >= 'a' && ch <= 'z' ? ch - 32 : ch;
            push_key (key, ch, 0, 1);
            push_key (key, ch, 0, 0);
            p ++;
         }
         continue;
      }
      n = words (line, w, 6);
      if (n < 1) continue;
      if (strcmp (w [0], "wait") == 0) { if (n > 1) waiting = atoi (w [1]); }
      else if (strcmp (w [0], "mouse") == 0) { if (n > 3) push_mouse (atoi (w [1]), atoi (w [2]), atoi (w [3])); }
      else if (strcmp (w [0], "click") == 0)
      {
         if (n > 2)
         {
            int a = atoi (w [1]);
            int b = atoi (w [2]);
            push_mouse (a, b, 0);
            push_mouse (a, b, CMFB_LEFT);
            push_mouse (a, b, 0);
         }
      }
      else if (strcmp (w [0], "key") == 0)
      {
         if (n > 4) push_key (atoi (w [1]), atoi (w [2]), atoi (w [3]), atoi (w [4]));
      }
      else if (strcmp (w [0], "dump") == 0) { if (n > 1) dump (w [1]); }
      else if (strcmp (w [0], "hash") == 0) { printf ("hash %08x\n", hash ()); fflush (stdout); }
      else if (strcmp (w [0], "b64") == 0) { b64 (); }
      else if (strcmp (w [0], "quit") == 0)
      {
         CmFbEvent e;
         memset (& e, 0, sizeof (e));
         e.kind = CMFB_QUIT;
         push (e);
      }
   }
}

int cmfb_poll (CmFbEvent * event)
{
   memset (event, 0, sizeof (* event));
   if (pending_pos >= pending_count)
   {
      if (waiting > 0) { waiting --; return 0; }
      run_script ();
   }
   if (pending_pos < pending_count)
   {
      * event = pending [pending_pos ++];
      return 1;
   }
   return 0;
}
