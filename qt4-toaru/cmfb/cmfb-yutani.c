/* cmfb-yutani.c - cmfb.h over Yutani, the ToaruOS compositing window system

   The Yutani window's backing buffer is the frame buffer (0xAARRGGBB, exactly what
   cmfb.h wants), yutani_flip_region() shows changed rectangles and yutani_poll_async()
   delivers key and mouse events.

   The top rows of the window are the title bar of the ToaruOS client-side decoration
   library (libtoaru_decorations.so, theme from WM_THEME - "fancy" is the default):
   decorations are rendered there and decor_handle_event() gets the mouse events in
   that area (drag, close, maximize, resize); Qt draws into the rest of the window
   (qtview is built with Qt::FramelessWindowHint, so Qt/QWS adds no second frame).

   Build: dynamic ToaruOS executable, linked with libtoaru_yutani.so and
   libtoaru_decorations.so (see qt4-toaru/hybrid/toaru-gxx-dyn). */

#include "cmfb.h"

#include <toaru/yutani.h>
#include <toaru/kbd.h>
#include <toaru/mouse.h>
#include <toaru/graphics.h>
#include <toaru/decorations.h>

#include <stdlib.h>
#include <string.h>

static yutani_t * server;
static yutani_window_t * window;
static gfx_context_t gfx;             /* for the decorations (the whole window) */
static int content_top = 0;           /* height of the title bar */
static int close_requested = 0;

static void on_close (yutani_window_t * w)
{
   (void) w;
   close_requested = 1;
}

unsigned int * cmfb_open (int width, int height)
{
   /* the theme decides the title bar height; ask for it before the window exists */
   if (getenv ("WM_THEME") == 0) setenv ("WM_THEME", "fancy", 1);
   const char * theme = getenv ("WM_THEME");
   int guess = (theme != 0 && strcmp (theme, "simple") == 0) ? 24 : 33;
   server = yutani_init ();
   if (server == 0) return 0;
   window = yutani_window_create (server, width, height + guess);
   if (window == 0) return 0;
   yutani_window_advertise (server, window, "qview");
   yutani_focus_window (server, window->wid);
   window->focused = 1;

   init_decorations ();
   decor_set_close_callback (on_close);
   struct decor_bounds bounds;
   decor_get_bounds (window, & bounds);
   content_top = bounds.top_height > 0 ? (int) bounds.top_height : guess;

   memset (& gfx, 0, sizeof (gfx));
   gfx.width = window->width;
   gfx.height = window->height;
   gfx.depth = 32;
   gfx.size = window->width * window->height * 4;
   gfx.stride = window->width * 4;
   gfx._true_stride = gfx.stride;
   gfx.buffer = window->buffer;
   gfx.backbuffer = window->buffer;
   render_decorations (window, & gfx, "qview");

   const char * warp = getenv ("CMFB_WARP");    /* CMFB_WARP=x,y - for tests */
   if (warp != 0)
   {
      int x = 0, y = 0;
      if (sscanf (warp, "%d,%d", & x, & y) == 2) yutani_window_warp_mouse (server, window, x, y);
   }
   return (unsigned int *) (window->buffer + (size_t) content_top * gfx.stride);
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
      yutani_flip_region (server, window, x, y + content_top, width, height);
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

   /* the decorations first: title bar drag, buttons, focus redraw */
   int decor = decor_handle_event_flags (server, msg, DECOR_HANDLE_WINDOW_FOCUS);
   if (decor == DECOR_REDRAW) render_decorations (window, & gfx, "qview");
   if (close_requested)
   {
      event->kind = CMFB_QUIT;
      free (msg);
      return 1;
   }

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
         if (me->new_y < content_top) break;   /* title bar: the decorator had it */
         event->kind = CMFB_MOUSE;
         event->x = me->new_x;
         event->y = me->new_y - content_top;
         event->buttons = 0;
         if (me->buttons & LEFT_CLICK) event->buttons |= CMFB_LEFT;
         if (me->buttons & RIGHT_CLICK) event->buttons |= CMFB_RIGHT;
         if (me->buttons & MIDDLE_CLICK) event->buttons |= CMFB_MIDDLE;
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
