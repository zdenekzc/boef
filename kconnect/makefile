
all: connect_factory.cpp kconnect.so

CXXFLAGS += -w
CXXFLAGS += -fPIC
CXXFLAGS += -MMD -MP

CXXFLAGS += -I /usr/include/kdevplatform
LDFLAGS += -lKDevPlatformInterfaces -lKDevPlatformLanguage -lKDevPlatformSerialization -lKDevPlatformSublime
# dnf install kdevelop-devel

CXXFLAGS += -I /usr/include/KF6/KXmlGui
CXXFLAGS += -I /usr/include/KF6/KTextEditor
CXXFLAGS += -I /usr/include/KF6/KWidgetsAddons
CXXFLAGS += -I /usr/include/KF6/KI18n
CXXFLAGS += -I /usr/include/KF6/KParts
CXXFLAGS += -I /usr/include/KF6/KCoreAddons
CXXFLAGS += -I /usr/include/KF6/KConfigWidgets
CXXFLAGS += -I /usr/include/KF6/KConfigGui
CXXFLAGS += -I /usr/include/KF6/KConfig
CXXFLAGS += -I /usr/include/KF6/KConfigCore
CXXFLAGS += -I /usr/include/KF6/KSyntaxHighlighting
LDFLAGS += -lKF6XmlGui -lKF6I18n -lKF6CoreAddons
# dnf install kf6-kxmlgui-devel kf6-ktexteditor-devel

QT_MODULES = Qt6Widgets Qt6Designer Qt6DBus
CXXFLAGS += $(shell pkg-config $(QT_MODULES) --cflags)
LDFLAGS += $(shell pkg-config $(QT_MODULES) --libs)
QT_LIBEXECDIR = $(shell pkg-config Qt6Core --variable=libexecdir)
MOC = $(QT_LIBEXECDIR)/moc
RCC = $(QT_LIBEXECDIR)/rcc
# dnf install qt6-qtbase-devel qt6-qttools-devel

# ---------------------------------------------------------------------------

connect_moc.cpp : connect.h
	$(MOC) $^ -o $@

connect_factory.cpp : connect.cc kconnect.json
	$(MOC) $< -o $@ -I/usr/include/KF6/KCoreAddons

connect_qrc.cpp : kconnect.qrc
	$(RCC) $^ -o $@ --name kconnect

connect.o : connect_factory.cpp

kconnect.so : connect.o slotnavigation.o connect_moc.o connect_qrc.o
	$(LINK.cc) -shared $^ -o $@

-include connect.d slotnavigation.d connect_moc.d connect_qrc.d

# ---------------------------------------------------------------------------

KDEV_PLUGIN_VERSION = $(shell sed -n 's/^set(KDEV_PLUGIN_VERSION \([0-9][0-9]*\)).*/\1/p' /usr/lib64/cmake/KDevPlatform/KDevPlatformConfig.cmake)
INSTALL_DIR = "_library/lib64/qt6/plugins/kdevplatform/$(KDEV_PLUGIN_VERSION)"

install : all
	mkdir -p $(INSTALL_DIR)
	cp kconnect.so $(INSTALL_DIR)
	$(MAKE) -C designer install

# ---------------------------------------------------------------------------

# CLEAN

CLEAN_FILES = *_moc.cpp *_factory.cpp *_qrc.cpp *.o *.d *.so

clean:
	- rm -rf .deps
	test -z "$(CLEAN_FILES)" || rm -f $(CLEAN_FILES)
	$(MAKE) -C designer clean

.PHONY: all install clean

# ---------------------------------------------------------------------------
