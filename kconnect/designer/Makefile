.DEFAULT_GOAL := all

CXXFLAGS += -std=c++17 -fPIC -MMD -MP

# Registrace odpovida Qt 6 prikladu Custom Widget Plugin (Analog Clock).
# QDesignerIntegrationInterface navic vyzaduje Designer a DesignerComponents.
QT_MODULES = Qt6Widgets Qt6Designer Qt6UiPlugin Qt6DBus
QT_CFLAGS = $(shell pkg-config $(QT_MODULES) --cflags)
CXXFLAGS += $(QT_CFLAGS)
LDLIBS += $(shell pkg-config $(QT_MODULES) --libs) -lQt6DesignerComponents

QT_LIBEXECDIR = $(shell pkg-config Qt6Core --variable=libexecdir)
MOC = $(QT_LIBEXECDIR)/moc

OBJECTS = connectionplugin.o connectionwidget.o \
          connectionplugin_moc.o connectionwidget_moc.o

all: libconnectionplugin.so

connectionplugin_moc.cpp: connectionplugin.h connectionplugin.json
	$(MOC) $< -o $@ $(QT_CFLAGS)

connectionwidget_moc.cpp: connectionwidget.h
	$(MOC) $< -o $@ $(QT_CFLAGS)

%.o: %.cc
	$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

libconnectionplugin.so: $(OBJECTS)
	$(CXX) -shared $^ -o $@ $(LDLIBS)

-include $(OBJECTS:.o=.d)

# Lokalni obdoba $$[QT_INSTALL_PLUGINS]/designer z oficialniho Qt prikladu.
PLUGIN_DIR = ../_library/lib64/qt6/plugins/designer

install: all
	mkdir -p $(PLUGIN_DIR)
	cp libconnectionplugin.so $(PLUGIN_DIR)

clean:
	rm -f $(OBJECTS) $(OBJECTS:.o=.d) \
	      connectionplugin_moc.cpp connectionwidget_moc.cpp libconnectionplugin.so

.PHONY: all install clean
