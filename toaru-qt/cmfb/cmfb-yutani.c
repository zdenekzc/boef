/* cmfb-yutani.c - cmfb.h over Yutani, the ToaruOS compositing window system

   A window of the desktop is the frame buffer (Yutani hands out the window's backing
   buffer in 0xAARRGGBB, exactly what cmfb.h wants), yutani_flip_region() shows the
   changed rectangle, yutani_poll_async() delivers key and mouse events.

   The client library is part of ToaruOS as a shared object (libtoaru_yutani.so), so the
   sources from the system (src/lib/{yutani,hashmap,list,pex,graphics,decorations}.c)
   are compiled into the static program. */

#include "cmfb.h"

#include <toaru/yutani.h>
#include <toaru/kbd.h>
#include <toaru/mouse.h>

#include <stdlib.h>
#include <string.h>

static yutani_t * server;
static yutani_window_t * window;
static int dragging = 0;              /* a compositor-side window drag is in progress */
static int previous_buttons = 0;
static int drag_bar_height = 34;      /* the height of Qt's title bar (CMFB_DRAGBAR, 0 = off) */

unsigned int * cmfb_open (int width, int height)
{
   const char * drag_bar = getenv ("CMFB_DRAGBAR");
   drag_bar_height = drag_bar ? atoi (drag_bar) : 34;
   server = yutani_init ();
   if (server == 0) return 0;
   window = yutani_window_create (server, width, height);
   if (window == 0) return 0;
   yutani_window_advertise (server, window, "qview");
   yutani_focus_window (server, window->wid);   /* keyboard without a click */
   const char * warp = getenv ("CMFB_WARP");    /* CMFB_WARP=x,y - for tests */
   if (warp != 0)
   {
      int x = 0, y = 0;
      if (sscanf (warp, "%d,%d", & x, & y) == 2) yutani_window_warp_mouse (server, window, x, y);
   }
   return (unsigned int *) window->buffer;
}

void cmfb_close (void)
{
   if (server != 0 && window != 0) yutani_close (server, window);
   window = 0;
   server = 0;
}

void cmfb_flush (int x, int y, int width, int height)
{
   if (server != 0 && window != 0)
      yutani_flip_region (server, window, x, y, width, height);
}

/* ToaruOS keycodes to Qt::Key values (cmfb.h CMFB_KEY_*); ToaruOS reports Enter
   as the control code of KEY_CTRL_M (13) or KEY_CTRL_J (10), often without the
   character, and Ctrl+I has the same code as Tab (9) - the modifiers decide. */
static int qt_key (kbd_key_t keycode, int ch, int modifiers)
{
   if ((modifiers & CMFB_CTRL) && ch >= 1 && ch <= 26) return 'A' + ch - 1;
   switch (keycode)
   {
      case KEY_ESCAPE: return CMFB_KEY_ESCAPE;
      case KEY_BACKSPACE: return CMFB_KEY_BACKSPACE;
      case KEY_CTRL_I: return (modifiers & CMFB_CTRL) ? 'I' : CMFB_KEY_TAB;
      case KEY_CTRL_J: return (modifiers & CMFB_CTRL) ? 'J' : CMFB_KEY_RETURN;
      case KEY_CTRL_M: return (modifiers & CMFB_CTRL) ? 'M' : CMFB_KEY_RETURN;
      case KEY_ARROW_LEFT: return CMFB_KEY_LEFT;
      case KEY_ARROW_UP: return CMFB_KEY_UP;
      case KEY_ARROW_RIGHT: return CMFB_KEY_RIGHT;
      case KEY_ARROW_DOWN: return CMFB_KEY_DOWN;
      case KEY_HOME: return CMFB_KEY_HOME;
      case KEY_END: return CMFB_KEY_END;
      case KEY_DEL: return CMFB_KEY_DELETE;
      case KEY_INSERT: return CMFB_KEY_INSERT;
      case KEY_PAGE_UP: return CMFB_KEY_PAGEUP;
      case KEY_PAGE_DOWN: return CMFB_KEY_PAGEDOWN;
      case KEY_F1: case KEY_F2: case KEY_F3: case KEY_F4: case KEY_F5: case KEY_F6:
      case KEY_F7: case KEY_F8: case KEY_F9: case KEY_F10: case KEY_F11: case KEY_F12:
         return CMFB_KEY_F1 + (int) (keycode - KEY_F1);
      case KEY_LEFT_SHIFT: case KEY_RIGHT_SHIFT: return CMFB_KEY_SHIFT;
      case KEY_LEFT_CTRL: case KEY_RIGHT_CTRL: return CMFB_KEY_CONTROL;
      case KEY_LEFT_ALT: case KEY_RIGHT_ALT: return CMFB_KEY_ALT;
      default: break;
   }
   if (ch == 9) return CMFB_KEY_TAB;
   if (ch == 13) return CMFB_KEY_RETURN;
   if (ch >= 'a' && ch <= 'z') return ch - 'a' + 'A';
   if (ch > 0 && ch < 128) return ch;
   return 0;
}

int cmfb_poll (CmFbEvent * event)
{
   memset (event, 0, sizeof (* event));
   if (server == 0) return 0;
   yutani_msg_t * msg = yutani_poll_async (server);
   if (msg == 0) return 0;
   int result = 0;
   switch (msg->type)
   {
      case YUTANI_MSG_KEY_EVENT:
      {
         struct yutani_msg_key_event * ke = (struct yutani_msg_key_event *) msg->data;
         key_event_t * ev = &ke->event;
         if (window != 0 && ke->wid != window->wid) break;
         event->kind = CMFB_KEY;
         event->press = ev->action == KEY_ACTION_DOWN;
         if (ev->modifiers & (KEY_MOD_LEFT_SHIFT | KEY_MOD_RIGHT_SHIFT)) event->modifiers |= CMFB_SHIFT;
         if (ev->modifiers & (KEY_MOD_LEFT_CTRL | KEY_MOD_RIGHT_CTRL)) event->modifiers |= CMFB_CTRL;
         if (ev->modifiers & (KEY_MOD_LEFT_ALT | KEY_MOD_RIGHT_ALT)) event->modifiers |= CMFB_ALT;
         event->unicode = (ev->key >= 32 && ev->key < 127) ? ev->key : 0;
         event->key = qt_key (ev->keycode, ev->key, event->modifiers);
         result = 1;
         break;
      }
      case YUTANI_MSG_WINDOW_MOUSE_EVENT:
      {
         struct yutani_msg_window_mouse_event * me = (struct yutani_msg_window_mouse_event *) msg->data;
         if (window != 0 && me->wid != window->wid) break;
         event->kind = CMFB_MOUSE;
         event->x = me->new_x;
         event->y = me->new_y;
         event->buttons = 0;
         if (me->buttons & LEFT_CLICK) event->buttons |= CMFB_LEFT;
         if (me->buttons & RIGHT_CLICK) event->buttons |= CMFB_RIGHT;
         if (me->buttons & MIDDLE_CLICK) event->buttons |= CMFB_MIDDLE;
         /* The title bar is drawn by Qt/QWS inside the Yutani window; a press on it
            starts a compositor-side window drag (the same thing the ToaruOS decoration
            library does).  The window buttons on the right stay Qt's. */
         if (! dragging && ! (previous_buttons & CMFB_LEFT) && (event->buttons & CMFB_LEFT) &&
             event->y >= 0 && event->y < drag_bar_height &&
             event->x > 20 && event->x < (int) window->width - 80)
         {
            yutani_window_drag_start (server, window);
            dragging = 1;
         }
         previous_buttons = event->buttons;
         if (dragging)
         {
            if (! (event->buttons & CMFB_LEFT)) dragging = 0;
            result = 0;
            break;
         }
         result = 1;
         break;
      }
      case YUTANI_MSG_WINDOW_CLOSE:
      {
         struct yutani_msg_window_close * we = (struct yutani_msg_window_close *) msg->data;
         if (window != 0 && we->wid != window->wid) break;
         event->kind = CMFB_QUIT;
         result = 1;
         break;
      }
      default:
         break;
   }
   free (msg);
   return result;
}
