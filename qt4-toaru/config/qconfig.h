/* Everything */

/* Qt Edition */
#ifndef QT_EDITION
#  define QT_EDITION QT_EDITION_OPENSOURCE
#endif

#define QT_BUILD_KEY "generic linux g++ full-config QT_NO_QWS_MULTIPROCESS"

/* Machine byte-order */
#define Q_BIG_ENDIAN 4321
#define Q_LITTLE_ENDIAN 1234

#ifdef QT_BOOTSTRAPPED
#define Q_BYTE_ORDER Q_LITTLE_ENDIAN
#else
#define Q_BYTE_ORDER Q_LITTLE_ENDIAN
#endif
/* Machine Architecture */
#ifndef QT_BOOTSTRAPPED
# define QT_ARCH_GENERIC
#else
# define QT_ARCH_X86_64
#endif
/* Compile time features */
#define QT_POINTER_SIZE 8

#if defined(QT_NO_ACCESSIBILITY) && defined(QT_ACCESSIBILITY)
# undef QT_NO_ACCESSIBILITY
#elif !defined(QT_NO_ACCESSIBILITY) && !defined(QT_ACCESSIBILITY)
# define QT_NO_ACCESSIBILITY
#endif

#if defined(QT_NO_CLOCK_MONOTONIC) && defined(QT_CLOCK_MONOTONIC)
# undef QT_NO_CLOCK_MONOTONIC
#elif !defined(QT_NO_CLOCK_MONOTONIC) && !defined(QT_CLOCK_MONOTONIC)
# define QT_NO_CLOCK_MONOTONIC
#endif

#if defined(QT_NO_CUPS) && defined(QT_CUPS)
# undef QT_NO_CUPS
#elif !defined(QT_NO_CUPS) && !defined(QT_CUPS)
# define QT_NO_CUPS
#endif

#if defined(QT_NO_DBUS) && defined(QT_DBUS)
# undef QT_NO_DBUS
#elif !defined(QT_NO_DBUS) && !defined(QT_DBUS)
# define QT_NO_DBUS
#endif

#if defined(QT_NO_EXCEPTIONS) && defined(QT_EXCEPTIONS)
# undef QT_NO_EXCEPTIONS
#elif !defined(QT_NO_EXCEPTIONS) && !defined(QT_EXCEPTIONS)
# define QT_NO_EXCEPTIONS
#endif

#if defined(QT_NO_GETADDRINFO) && defined(QT_GETADDRINFO)
# undef QT_NO_GETADDRINFO
#elif !defined(QT_NO_GETADDRINFO) && !defined(QT_GETADDRINFO)
# define QT_NO_GETADDRINFO
#endif

#if defined(QT_NO_GETIFADDRS) && defined(QT_GETIFADDRS)
# undef QT_NO_GETIFADDRS
#elif !defined(QT_NO_GETIFADDRS) && !defined(QT_GETIFADDRS)
# define QT_NO_GETIFADDRS
#endif

#if defined(QT_NO_GLIB) && defined(QT_GLIB)
# undef QT_NO_GLIB
#elif !defined(QT_NO_GLIB) && !defined(QT_GLIB)
# define QT_NO_GLIB
#endif

#if defined(QT_NO_GSTREAMER) && defined(QT_GSTREAMER)
# undef QT_NO_GSTREAMER
#elif !defined(QT_NO_GSTREAMER) && !defined(QT_GSTREAMER)
# define QT_NO_GSTREAMER
#endif

#if defined(QT_NO_ICONV) && defined(QT_ICONV)
# undef QT_NO_ICONV
#elif !defined(QT_NO_ICONV) && !defined(QT_ICONV)
# define QT_NO_ICONV
#endif

#if defined(QT_NO_IPV6) && defined(QT_IPV6)
# undef QT_NO_IPV6
#elif !defined(QT_NO_IPV6) && !defined(QT_IPV6)
# define QT_NO_IPV6
#endif

#if defined(QT_NO_IPV6IFNAME) && defined(QT_IPV6IFNAME)
# undef QT_NO_IPV6IFNAME
#elif !defined(QT_NO_IPV6IFNAME) && !defined(QT_IPV6IFNAME)
# define QT_NO_IPV6IFNAME
#endif

#if defined(QT_NO_MREMAP) && defined(QT_MREMAP)
# undef QT_NO_MREMAP
#elif !defined(QT_NO_MREMAP) && !defined(QT_MREMAP)
# define QT_NO_MREMAP
#endif

#if defined(QT_NO_NAS) && defined(QT_NAS)
# undef QT_NO_NAS
#elif !defined(QT_NO_NAS) && !defined(QT_NAS)
# define QT_NO_NAS
#endif

#if defined(QT_NO_NIS) && defined(QT_NIS)
# undef QT_NO_NIS
#elif !defined(QT_NO_NIS) && !defined(QT_NIS)
# define QT_NO_NIS
#endif

#if defined(QT_NO_OPENGL) && defined(QT_OPENGL)
# undef QT_NO_OPENGL
#elif !defined(QT_NO_OPENGL) && !defined(QT_OPENGL)
# define QT_NO_OPENGL
#endif

#if defined(QT_NO_OPENSSL) && defined(QT_OPENSSL)
# undef QT_NO_OPENSSL
#elif !defined(QT_NO_OPENSSL) && !defined(QT_OPENSSL)
# define QT_NO_OPENSSL
#endif

#if defined(QT_NO_PHONON) && defined(QT_PHONON)
# undef QT_NO_PHONON
#elif !defined(QT_NO_PHONON) && !defined(QT_PHONON)
# define QT_NO_PHONON
#endif

#if defined(QT_NO_QWS_KBD_QVFB) && defined(QT_QWS_KBD_QVFB)
# undef QT_NO_QWS_KBD_QVFB
#elif !defined(QT_NO_QWS_KBD_QVFB) && !defined(QT_QWS_KBD_QVFB)
# define QT_NO_QWS_KBD_QVFB
#endif

#if defined(QT_NO_QWS_KBD_SL5000) && defined(QT_QWS_KBD_SL5000)
# undef QT_NO_QWS_KBD_SL5000
#elif !defined(QT_NO_QWS_KBD_SL5000) && !defined(QT_QWS_KBD_SL5000)
# define QT_NO_QWS_KBD_SL5000
#endif

#if defined(QT_NO_QWS_KBD_TTY) && defined(QT_QWS_KBD_TTY)
# undef QT_NO_QWS_KBD_TTY
#elif !defined(QT_NO_QWS_KBD_TTY) && !defined(QT_QWS_KBD_TTY)
# define QT_NO_QWS_KBD_TTY
#endif

#if defined(QT_NO_QWS_KBD_UM) && defined(QT_QWS_KBD_UM)
# undef QT_NO_QWS_KBD_UM
#elif !defined(QT_NO_QWS_KBD_UM) && !defined(QT_QWS_KBD_UM)
# define QT_NO_QWS_KBD_UM
#endif

#if defined(QT_NO_QWS_KBD_USB) && defined(QT_QWS_KBD_USB)
# undef QT_NO_QWS_KBD_USB
#elif !defined(QT_NO_QWS_KBD_USB) && !defined(QT_QWS_KBD_USB)
# define QT_NO_QWS_KBD_USB
#endif

#if defined(QT_NO_QWS_KBD_VR41XX) && defined(QT_QWS_KBD_VR41XX)
# undef QT_NO_QWS_KBD_VR41XX
#elif !defined(QT_NO_QWS_KBD_VR41XX) && !defined(QT_QWS_KBD_VR41XX)
# define QT_NO_QWS_KBD_VR41XX
#endif

#if defined(QT_NO_QWS_KBD_YOPY) && defined(QT_QWS_KBD_YOPY)
# undef QT_NO_QWS_KBD_YOPY
#elif !defined(QT_NO_QWS_KBD_YOPY) && !defined(QT_QWS_KBD_YOPY)
# define QT_NO_QWS_KBD_YOPY
#endif

#if defined(QT_NO_QWS_LINUXFB) && defined(QT_QWS_LINUXFB)
# undef QT_NO_QWS_LINUXFB
#elif !defined(QT_NO_QWS_LINUXFB) && !defined(QT_QWS_LINUXFB)
# define QT_NO_QWS_LINUXFB
#endif

#if defined(QT_NO_QWS_MOUSE_BUS) && defined(QT_QWS_MOUSE_BUS)
# undef QT_NO_QWS_MOUSE_BUS
#elif !defined(QT_NO_QWS_MOUSE_BUS) && !defined(QT_QWS_MOUSE_BUS)
# define QT_NO_QWS_MOUSE_BUS
#endif

#if defined(QT_NO_QWS_MOUSE_LINUXTP) && defined(QT_QWS_MOUSE_LINUXTP)
# undef QT_NO_QWS_MOUSE_LINUXTP
#elif !defined(QT_NO_QWS_MOUSE_LINUXTP) && !defined(QT_QWS_MOUSE_LINUXTP)
# define QT_NO_QWS_MOUSE_LINUXTP
#endif

#if defined(QT_NO_QWS_MOUSE_PC) && defined(QT_QWS_MOUSE_PC)
# undef QT_NO_QWS_MOUSE_PC
#elif !defined(QT_NO_QWS_MOUSE_PC) && !defined(QT_QWS_MOUSE_PC)
# define QT_NO_QWS_MOUSE_PC
#endif

#if defined(QT_NO_QWS_MOUSE_QVFB) && defined(QT_QWS_MOUSE_QVFB)
# undef QT_NO_QWS_MOUSE_QVFB
#elif !defined(QT_NO_QWS_MOUSE_QVFB) && !defined(QT_QWS_MOUSE_QVFB)
# define QT_NO_QWS_MOUSE_QVFB
#endif

#if defined(QT_NO_QWS_MOUSE_TSLIB) && defined(QT_QWS_MOUSE_TSLIB)
# undef QT_NO_QWS_MOUSE_TSLIB
#elif !defined(QT_NO_QWS_MOUSE_TSLIB) && !defined(QT_QWS_MOUSE_TSLIB)
# define QT_NO_QWS_MOUSE_TSLIB
#endif

#if defined(QT_NO_QWS_MOUSE_VR41XX) && defined(QT_QWS_MOUSE_VR41XX)
# undef QT_NO_QWS_MOUSE_VR41XX
#elif !defined(QT_NO_QWS_MOUSE_VR41XX) && !defined(QT_QWS_MOUSE_VR41XX)
# define QT_NO_QWS_MOUSE_VR41XX
#endif

#if defined(QT_NO_QWS_MOUSE_YOPY) && defined(QT_QWS_MOUSE_YOPY)
# undef QT_NO_QWS_MOUSE_YOPY
#elif !defined(QT_NO_QWS_MOUSE_YOPY) && !defined(QT_QWS_MOUSE_YOPY)
# define QT_NO_QWS_MOUSE_YOPY
#endif

#if defined(QT_NO_QWS_MULTISCREEN) && defined(QT_QWS_MULTISCREEN)
# undef QT_NO_QWS_MULTISCREEN
#elif !defined(QT_NO_QWS_MULTISCREEN) && !defined(QT_QWS_MULTISCREEN)
# define QT_NO_QWS_MULTISCREEN
#endif

#if defined(QT_NO_QWS_QVFB) && defined(QT_QWS_QVFB)
# undef QT_NO_QWS_QVFB
#elif !defined(QT_NO_QWS_QVFB) && !defined(QT_QWS_QVFB)
# define QT_NO_QWS_QVFB
#endif

#if defined(QT_NO_QWS_TRANSFORMED) && defined(QT_QWS_TRANSFORMED)
# undef QT_NO_QWS_TRANSFORMED
#elif !defined(QT_NO_QWS_TRANSFORMED) && !defined(QT_QWS_TRANSFORMED)
# define QT_NO_QWS_TRANSFORMED
#endif

#if defined(QT_NO_QWS_VNC) && defined(QT_QWS_VNC)
# undef QT_NO_QWS_VNC
#elif !defined(QT_NO_QWS_VNC) && !defined(QT_QWS_VNC)
# define QT_NO_QWS_VNC
#endif

#if defined(QT_NO_SESSIONMANAGER) && defined(QT_SESSIONMANAGER)
# undef QT_NO_SESSIONMANAGER
#elif !defined(QT_NO_SESSIONMANAGER) && !defined(QT_SESSIONMANAGER)
# define QT_NO_SESSIONMANAGER
#endif

#if defined(QT_NO_SOUND) && defined(QT_SOUND)
# undef QT_NO_SOUND
#elif !defined(QT_NO_SOUND) && !defined(QT_SOUND)
# define QT_NO_SOUND
#endif

#if defined(QT_NO_SVG) && defined(QT_SVG)
# undef QT_NO_SVG
#elif !defined(QT_NO_SVG) && !defined(QT_SVG)
# define QT_NO_SVG
#endif

#if defined(QT_NO_SXE) && defined(QT_SXE)
# undef QT_NO_SXE
#elif !defined(QT_NO_SXE) && !defined(QT_SXE)
# define QT_NO_SXE
#endif

#if defined(QT_NO_WEBKIT) && defined(QT_WEBKIT)
# undef QT_NO_WEBKIT
#elif !defined(QT_NO_WEBKIT) && !defined(QT_WEBKIT)
# define QT_NO_WEBKIT
#endif

#if defined(QT_NO_XMLPATTERNS) && defined(QT_XMLPATTERNS)
# undef QT_NO_XMLPATTERNS
#elif !defined(QT_NO_XMLPATTERNS) && !defined(QT_XMLPATTERNS)
# define QT_NO_XMLPATTERNS
#endif

#if defined(QT_QWS_DEPTH_32) && defined(QT_NO_QWS_DEPTH_32)
# undef QT_QWS_DEPTH_32
#elif !defined(QT_QWS_DEPTH_32) && !defined(QT_NO_QWS_DEPTH_32)
# define QT_QWS_DEPTH_32
#endif

#if defined(QT_RUNTIME_XCURSOR) && defined(QT_NO_RUNTIME_XCURSOR)
# undef QT_RUNTIME_XCURSOR
#elif !defined(QT_RUNTIME_XCURSOR) && !defined(QT_NO_RUNTIME_XCURSOR)
# define QT_RUNTIME_XCURSOR
#endif

#if defined(QT_RUNTIME_XFIXES) && defined(QT_NO_RUNTIME_XFIXES)
# undef QT_RUNTIME_XFIXES
#elif !defined(QT_RUNTIME_XFIXES) && !defined(QT_NO_RUNTIME_XFIXES)
# define QT_RUNTIME_XFIXES
#endif

#if defined(QT_RUNTIME_XINERAMA) && defined(QT_NO_RUNTIME_XINERAMA)
# undef QT_RUNTIME_XINERAMA
#elif !defined(QT_RUNTIME_XINERAMA) && !defined(QT_NO_RUNTIME_XINERAMA)
# define QT_RUNTIME_XINERAMA
#endif

/* The smaller configuration of ../qt4-x11/config/qconfig.h (2026-12-19): one thread (so no
   QProcess of Qt, no QtConcurrent), no codecs of Asia, no printer, no effects, workspace,
   picture, sound, tablet, shared memory, file system watcher - what qedit and qview do not
   need and what cmm was taught with the X11 sources of the same Qt. */
#define QT_NO_THREAD
#define QT_NO_CONCURRENT
#define QT_NO_QFUTURE
#define QT_NO_CODECS
#define QT_NO_EFFECTS
#define QT_NO_PICTURE
#define QT_NO_WORKSPACE
#define QT_NO_FILESYSTEMWATCHER
#define QT_NO_SHAREDMEMORY
#define QT_NO_SYSTEMSEMAPHORE
#define QT_NO_PRINTER
#define QT_NO_PRINTDIALOG
#define QT_NO_PRINTPREVIEWDIALOG
#define QT_NO_PRINTPREVIEWWIDGET
#define QT_NO_SOUND
#define QT_NO_TABLET
#define QT_NO_SYSTEMTRAYICON
#define QT_NO_SESSIONMANAGER
#define QT_NO_STYLE_CDE
#define QT_NO_STYLE_MOTIF
#define QT_NO_MDIAREA
#define QT_NO_QWS_SIGNALHANDLER
#define QT_NO_DESKTOPSERVICES

#ifndef Q_WS_QWS
# define Q_WS_QWS
#endif

