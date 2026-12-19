/* Minimal Qt 4.4.3 X11 configuration for a pure cmm --pasm build. */
#ifndef QT_CONFIG_H
#define QT_CONFIG_H

#define QT_ARCH_X86_64
#define QT_POINTER_SIZE 8
/* (configure of Qt writes these two; without them every #if Q_BYTE_ORDER == Q_BIG_ENDIAN
   was true: 0 == 0) */
#define Q_BIG_ENDIAN 4321
#define Q_LITTLE_ENDIAN 1234
#define Q_BYTE_ORDER Q_LITTLE_ENDIAN
#define QT_EDITION QT_EDITION_OPENSOURCE

/* No optional large frameworks, platform features, or font services. */
/* Parts of Qt that qview, qedit and qdesigner do not use (decided 2026-12-17: a smaller
   configuration instead of compiling everything): printing, sound, MDI, QtConcurrent, menu
   effects, QPicture, shared memory, the X input method, the watcher of files, the tray icon. */
#define QT_NO_PRINTER
#define QT_NO_PRINTDIALOG
#define QT_NO_PRINTPREVIEWWIDGET
#define QT_NO_PRINTPREVIEWDIALOG
#define QT_NO_SOUND
#define QT_NO_MDIAREA
#define QT_NO_WORKSPACE
#define QT_NO_CONCURRENT
#define QT_NO_QFUTURE
#define QT_NO_THREAD   /* (one thread; it makes QT_NO_PROCESS: QProcess in qedit and qview is under
                         #ifndef QT_NO_PROCESS) */
#define QT_NO_EFFECTS
#define QT_NO_PICTURE
#define QT_NO_SHAREDMEMORY
#define QT_NO_SYSTEMSEMAPHORE
#define QT_NO_XIM
#define QT_NO_FILESYSTEMWATCHER
#define QT_NO_SYSTEMTRAYICON
#define QT_NO_DESKTOPSERVICES   /* (the X11 part starts a program by QProcess) */

#define QT_NO_QT3SUPPORT
#define QT_NO_NAS   /* (qsound_x11.cpp: no headers of the Network Audio System) */
#define QT_NO_WEBKIT
#define QT_NO_PHONON
#define QT_NO_PHONON_BACKEND
#define QT_NO_SVG
#define QT_NO_XMLPATTERNS
#define QT_NO_OPENGL
#define QT_NO_OPENSSL
#define QT_NO_DBUS
#define QT_NO_NIS
#define QT_NO_CUPS
#define QT_NO_ICONV
#define QT_NO_CODECS   /* (without iconv Qt puts the asian codecs of src/plugins/codecs into QtCore -
                         GB18030, Big5, Shift-JIS, EUC-KR, ..., about 2.7 MB of tables - and the font
                         codecs of X11; qview on ToaruOS uses UTF-8 and Latin-1, decided 2026-12-18.
                         It also leaves out TSCII and ISCII.) */
#define QT_NO_GLIB
#define QT_NO_ACCESSIBILITY
#define QT_NO_FREETYPE
#define QT_NO_FONTCONFIG
#define QT_NO_OPENTYPE
#define QT_NO_LIBTIFF
#define QT_NO_LIBMNG
#define QT_NO_LIBJPEG
#define QT_NO_GIF

/* X11: Xlib only; no optional extensions. */
#define QT_NO_XRENDER
#define QT_NO_XRANDR
#define QT_NO_XINERAMA
#define QT_NO_XFIXES
#define QT_NO_XCURSOR
#define QT_NO_XCOMPOSITE
#define QT_NO_XSYNC
#define QT_NO_XINPUT
#define QT_NO_TABLET
#define QT_NO_XKB
#define QT_NO_SM
#define QT_NO_SESSIONMANAGER

/* Platform styles that are not part of this build. */
#define QT_NO_STYLE_MOTIF   /* (Cleanlooks, Plastique and Windows stay) */
#define QT_NO_STYLE_CDE
#define QT_NO_STYLE_MAC
#define QT_NO_STYLE_WINDOWSVISTA
#define QT_NO_STYLE_WINDOWSXP
#define QT_NO_STYLE_WINDOWSCE
#define QT_NO_STYLE_WINDOWSMOBILE

#endif
