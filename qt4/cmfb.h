/* cmfb.h - the simplest display, keyboard and mouse for Qt 4.4.3 (QWS) compiled by cmm

   The whole "graphics backend" a system has to provide: a frame buffer in memory with
   32-bit pixels (0xAARRGGBB), a notice that a rectangle of it changed, and a queue of
   keyboard and mouse events that is polled.  Qt (cmfb-qws.cpp) draws everything by its
   raster engine into the frame buffer.

   Implementations:
      cmfb-mem.c   no screen: memory only, events from a script, pictures to files (tests)
      cmfb-x11.c   a window of X11 that shows the frame buffer (to look at the result)
   A small hobby system implements these functions over its video memory and its
   keyboard and mouse drivers. */

#ifndef CMFB_H
#define CMFB_H

#ifdef __cplusplus
extern "C" {
#endif

enum { CMFB_NONE = 0, CMFB_KEY = 1, CMFB_MOUSE = 2, CMFB_QUIT = 3 };

/* buttons (mouse event) */
enum { CMFB_LEFT = 1, CMFB_RIGHT = 2, CMFB_MIDDLE = 4 };

/* modifiers (key event) */
enum { CMFB_SHIFT = 1, CMFB_CTRL = 2, CMFB_ALT = 4 };

/* key codes of keys without a character (the values of Qt::Key) */
enum
{
   CMFB_KEY_ESCAPE = 0x01000000, CMFB_KEY_TAB = 0x01000001, CMFB_KEY_BACKSPACE = 0x01000003,
   CMFB_KEY_RETURN = 0x01000004, CMFB_KEY_INSERT = 0x01000006, CMFB_KEY_DELETE = 0x01000007,
   CMFB_KEY_HOME = 0x01000010, CMFB_KEY_END = 0x01000011, CMFB_KEY_LEFT = 0x01000012,
   CMFB_KEY_UP = 0x01000013, CMFB_KEY_RIGHT = 0x01000014, CMFB_KEY_DOWN = 0x01000015,
   CMFB_KEY_PAGEUP = 0x01000016, CMFB_KEY_PAGEDOWN = 0x01000017, CMFB_KEY_SHIFT = 0x01000020,
   CMFB_KEY_CONTROL = 0x01000021, CMFB_KEY_ALT = 0x01000023, CMFB_KEY_F1 = 0x01000030
};

typedef struct CmFbEvent
{
   int kind;        /* CMFB_NONE, CMFB_KEY, CMFB_MOUSE, CMFB_QUIT */
   int key;         /* key: code (character in upper case or CMFB_KEY_...) */
   int unicode;     /* key: character, 0 = none */
   int modifiers;   /* key: CMFB_SHIFT | CMFB_CTRL | CMFB_ALT */
   int press;       /* key: 1 = pressed, 0 = released */
   int x, y;        /* mouse: position */
   int buttons;     /* mouse: CMFB_LEFT | CMFB_RIGHT | CMFB_MIDDLE that are down */
} CmFbEvent;

/* opens the display; returns the frame buffer (width * height pixels, row by row), 0 = failed */
unsigned int * cmfb_open (int width, int height);
void cmfb_close (void);

/* the rectangle of the frame buffer changed (show it) */
void cmfb_flush (int x, int y, int width, int height);

/* next event; returns 0 and kind CMFB_NONE when there is none (does not wait) */
int cmfb_poll (CmFbEvent * event);

#ifdef __cplusplus
}
#endif

#endif
