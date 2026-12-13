/* Minimal Qt 4.4.3 X11 configuration for a pure cmm --pasm build. */
#ifndef QT_CONFIG_H
#define QT_CONFIG_H

#define QT_ARCH_X86_64
#define QT_POINTER_SIZE 8
#define Q_BYTE_ORDER Q_LITTLE_ENDIAN
#define QT_EDITION QT_EDITION_OPENSOURCE

/* No optional large frameworks, platform features, or font services. */
#define QT_NO_QT3SUPPORT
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
#define QT_NO_STYLE_MAC
#define QT_NO_STYLE_WINDOWSVISTA
#define QT_NO_STYLE_WINDOWSXP
#define QT_NO_STYLE_WINDOWSCE
#define QT_NO_STYLE_WINDOWSMOBILE

#endif
