.DEFAULT_GOAL := all

LIBRARY = kpascal.so
FACTORY = languagesupport_factory.cpp
UTILS = ../utils
GRM_DIR = ../grm
GRAMMAR = parsing/minipas.g

GENERATED = \
   parsing/minipas_data.hpp parsing/minipas_data.cpp \
   parsing/minipas_lexer.hpp parsing/minipas_lexer.cpp \
   parsing/minipas_parser.hpp parsing/minipas_parser.cpp

OBJECTS = \
   parsing/parsesession.o parsing/editorintegrator.o \
   parsing/minipas_data.o parsing/minipas_lexer.o parsing/minipas_parser.o \
   parsing/minipas_lexer_impl.o parsing/parser.o parsing/visitor.o \
   parsing/contextbuilder.o parsing/typebuilder.o parsing/declarationbuilder.o \
   parsing/usebuilder.o parsing/ducontext.o \
   parsejob.o languagesupport.o \
   highlighting/highlighting.o \
   navigation/navigationcontext.o navigation/navigationwidget.o \
   completion/context.o completion/items.o completion/model.o completion/worker.o \
   graph/area.o graph/classview.o graph/classview_moc.o \
   languagesupport_moc.o highlighting/highlighting_moc.o kpascal_qrc.o

$(OBJECTS): $(GENERATED)

all: $(FACTORY) $(LIBRARY)

CXXFLAGS += -std=c++17 -w -fPIC -MMD -MP -D NAVIGATION
CXXFLAGS += -I . -I parsing -I highlighting -I navigation -I completion -I graph -I $(UTILS)
CXXFLAGS += -I /usr/include/kdevplatform
CXXFLAGS += -I /usr/include/KF6/KXmlGui -I /usr/include/KF6/KTextEditor
CXXFLAGS += -I /usr/include/KF6/KWidgetsAddons -I /usr/include/KF6/KI18n
CXXFLAGS += -I /usr/include/KF6/KParts -I /usr/include/KF6/KCoreAddons
CXXFLAGS += -I /usr/include/KF6/KConfigWidgets -I /usr/include/KF6/KConfigGui
CXXFLAGS += -I /usr/include/KF6/KConfig -I /usr/include/KF6/KConfigCore
CXXFLAGS += -I /usr/include/KF6/ThreadWeaver -I /usr/include/KF6/KSyntaxHighlighting

LDFLAGS += -lKDevPlatformInterfaces -lKDevPlatformLanguage -lKDevPlatformProject
LDFLAGS += -lKDevPlatformSerialization -lKDevPlatformUtil
LDFLAGS += -lKF6XmlGui -lKF6I18n -lKF6CoreAddons -lKF6TextEditor -lKF6ThreadWeaver

QT_MODULES = Qt6Widgets
CXXFLAGS += $(shell pkg-config $(QT_MODULES) --cflags)
LDFLAGS += $(shell pkg-config $(QT_MODULES) --libs)
QT_LIBEXECDIR = $(shell pkg-config Qt6Core --variable=libexecdir)
MOC = $(QT_LIBEXECDIR)/moc
RCC = $(QT_LIBEXECDIR)/rcc

languagesupport_moc.cpp: languagesupport.h
	$(MOC) $< -o $@ --include /usr/include/kdevplatform/language/interfaces/ilanguagesupport.h

highlighting/highlighting_moc.cpp: highlighting/highlighting.h
	$(MOC) $< -o $@

graph/classview_moc.cpp: graph/classview.h
	$(MOC) $< -o $@

languagesupport_factory.cpp: languagesupport.cc kpascal.json
	$(MOC) $< -o $@ -I/usr/include/KF6/KCoreAddons

languagesupport.o: languagesupport_factory.cpp

kpascal_qrc.cpp: kpascal.qrc
	$(RCC) $< -o $@ --name kpascal

# Parser MiniPas z minipas.g (pocatecni podmnozina /abc/grm/lang/pas.g).
parsing/.parser.stamp: $(GRAMMAR) $(wildcard $(GRM_DIR)/*.py)
	cd $(GRM_DIR) && python3 cparser.py --cpp --gram-compat --mark-type 'InputItem *' \
	   --namespace-open OPEN_NAMESPACE --namespace-close CLOSE_NAMESPACE \
	   --header ../kpascal/parsing/minipas_parser.hpp \
	   --code ../kpascal/parsing/minipas_parser.cpp ../kpascal/parsing/minipas.g
	touch $@

$(GENERATED): parsing/.parser.stamp
parser: parsing/.parser.stamp

UTIL_OBJECTS = _utils/conv.o _utils/str.o _utils/inf.o _utils/textio.o _utils/envio.o
_utils/%.o: $(UTILS)/%.cc
	@mkdir -p _utils
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(LIBRARY): $(OBJECTS) $(UTIL_OBJECTS)
	$(LINK.cc) -shared $(OBJECTS) $(UTIL_OBJECTS) -o $@

-include $(OBJECTS:.o=.d) $(UTIL_OBJECTS:.o=.d)

$(UTILS)/libutils.a: FORCE
	$(MAKE) -C $(UTILS) libutils.a

PARSER_TEST_SOURCES = parsing/minipas_data.cpp parsing/minipas_lexer.cpp \
   parsing/minipas_parser.cpp parsing/minipas_lexer_impl.cc parsing/test-minipas-parser.cc

test-parser: $(GENERATED) $(UTILS)/libutils.a
	$(CXX) -std=c++17 -w -I parsing -I $(UTILS) $(PARSER_TEST_SOURCES) \
	   $(UTILS)/libutils.a -o _parser-test
	./_parser-test tests/program.pas tests/unit.pas tests/library.pas
	./_parser-test --expect-error tests/invalid.pas

KDEV_PLUGIN_VERSION = $(shell sed -n 's/^set(KDEV_PLUGIN_VERSION \([0-9][0-9]*\)).*/\1/p' /usr/lib64/cmake/KDevPlatform/KDevPlatformConfig.cmake)
INSTALL_DIR = _library
LIBRARY_DIR = $(INSTALL_DIR)/lib64/qt6/plugins/kdevplatform/$(KDEV_PLUGIN_VERSION)
PACKAGE_DIR = $(INSTALL_DIR)/share/mime/packages
SYNTAX_DIR = $(INSTALL_DIR)/share/org.kde.syntax-highlighting/syntax

install: all
	mkdir -p $(LIBRARY_DIR) $(PACKAGE_DIR) $(SYNTAX_DIR)
	cp $(LIBRARY) $(LIBRARY_DIR)
	cp package-x-pascal.xml $(PACKAGE_DIR)
	cp highlighting/pascal.xml $(SYNTAX_DIR)
	cd $(PACKAGE_DIR)/../../.. && update-mime-database share/mime

CLEAN_FILES = *_moc.cpp *_factory.cpp *_qrc.cpp *.o *.d *.so _parser-test
CLEAN_FILES += parsing/*.o parsing/*.d highlighting/*.o highlighting/*.d highlighting/*_moc.cpp
CLEAN_FILES += navigation/*.o navigation/*.d completion/*.o completion/*.d _utils/*.o _utils/*.d
CLEAN_FILES += graph/*.o graph/*.d graph/*_moc.cpp

clean:
	rm -f $(CLEAN_FILES)

clean-parser:
	rm -f $(GENERATED) parsing/.parser.stamp

FORCE:
.PHONY: all parser install clean clean-parser test-parser FORCE
