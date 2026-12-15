
.DEFAULT_GOAL := all

# KF6 odvozuje KPluginMetaData::pluginId() z nazvu souboru.
LIBRARY = easylanguagesupport.so

FACTORY = languagesupport_factory.cpp

# knihovna utils (EnvInput, TextInput, Dictionary, Sequence) - parser C--
UTILS = ../utils
GRM_DIR = ../grm
GRAMMAR = ../cmm/cmm.g

GENERATED = \
   parsing/cmm_data.hpp \
   parsing/cmm_data.cpp \
   parsing/cmm_lexer.hpp \
   parsing/cmm_lexer.cpp \
   parsing/cmm_parser.hpp \
   parsing/cmm_parser.cpp

OBJECTS += parsing/parsesession.o
OBJECTS += parsing/node.o
OBJECTS += parsing/cmm_data.o
OBJECTS += parsing/cmm_lexer.o
OBJECTS += parsing/cmm_parser.o
OBJECTS += parsing/cmm_lexer_impl.o
OBJECTS += parsing/cmm_ide_parser.o
OBJECTS += parsing/editorintegrator.o
OBJECTS += parsing/typebuilder.o
OBJECTS += parsing/ducontext.o
OBJECTS += parsing/usebuilder.o
OBJECTS += parsing/declarationbuilder.o
OBJECTS += parsing/parser.o
OBJECTS += parsing/visitor.o
OBJECTS += parsing/contextbuilder.o
OBJECTS += cmmfiles.o
OBJECTS += projectconfig/sourcepatterns.o
OBJECTS += note.o
OBJECTS += navigation/navigationcontext.o
OBJECTS += navigation/navigationwidget.o
OBJECTS += projectconfig/projectconfig.o
OBJECTS += parsejob.o
OBJECTS += highlighting/highlighting.o
# OBJECTS += noteview.o
OBJECTS += languagesupport.o
OBJECTS += completion/context.o
OBJECTS += completion/worker.o
OBJECTS += completion/model.o
OBJECTS += completion/helpers.o
OBJECTS += completion/items.o
# OBJECTS += settings/settings.o

OBJECTS += languagesupport_moc.o
# OBJECTS += noteview_moc.o
OBJECTS += highlighting/highlighting_moc.o
OBJECTS += projectconfig/projectconfig_moc.o
# OBJECTS += settings/settings_moc.o

OBJECTS += easysupport_qrc.o

# vsechny objekty zavisí na generovanem parseru (hlavicky z cmm.g)
$(OBJECTS): $(GENERATED)

all: $(FACTORY) $(LIBRARY)

# ---------------------------------------------------------------------------

CXXFLAGS += -w
CXXFLAGS += -fPIC
CXXFLAGS += -MMD -MP

CXXFLAGS += -D COMPLETION
CXXFLAGS += -D HIGHLIGHTING
CXXFLAGS += -D NAVIGATION
CXXFLAGS += -D USE
# CXXFLAGS += -D SETTINGS
CXXFLAGS += -D PROJECTCONFIG
# CXXFLAGS += -D NOTEVIEW
# CXXFLAGS += -D USE_TRACE -D USE_DEMANGLE -D USE_BFD

CXXFLAGS += -I .
CXXFLAGS += -I $(UTILS)
CXXFLAGS += -I completion
CXXFLAGS += -I highlighting
CXXFLAGS += -I parsing
CXXFLAGS += -I navigation
CXXFLAGS += -I settings
CXXFLAGS += -I projectconfig

# ---------------------------------------------------------------------------

CXXFLAGS += -I /usr/include/kdevplatform
LDFLAGS += -lKDevPlatformInterfaces -lKDevPlatformLanguage
LDFLAGS += -lKDevPlatformProject -lKDevPlatformSerialization -lKDevPlatformUtil
# dnf install kdevelop-devel

CXXFLAGS += -I /usr/include/KF6/KXmlGui
CXXFLAGS += -I /usr/include/KF6/KTextEditor
CXXFLAGS += -I /usr/include/KF6/KWidgetsAddons
CXXFLAGS += -I /usr/include/KF6/KI18n
CXXFLAGS += -I /usr/include/KF6/KParts
CXXFLAGS += -I /usr/include/KF6/KCoreAddons
CXXFLAGS += -I /usr/include/KF6/KConfigWidgets
CXXFLAGS += -I /usr/include/KF6/KConfig
CXXFLAGS += -I /usr/include/KF6/KConfigGui
CXXFLAGS += -I /usr/include/KF6/KConfigCore
CXXFLAGS += -I /usr/include/KF6/ThreadWeaver
CXXFLAGS += -I /usr/include/KF6/KSyntaxHighlighting
LDFLAGS += -lKF6XmlGui -lKF6I18n -lKF6CoreAddons -lKF6TextEditor -lKF6ThreadWeaver
# dnf install kf6-ktexteditor-devel kf6-threadweaver-devel

QT_MODULES = Qt6Widgets Qt6Designer Qt6DBus Qt6Core5Compat
CXXFLAGS += $(shell pkg-config $(QT_MODULES) --cflags)
LDFLAGS += $(shell pkg-config $(QT_MODULES) --libs)
QT_LIBEXECDIR = $(shell pkg-config Qt6Core --variable=libexecdir)
MOC = $(QT_LIBEXECDIR)/moc
RCC = $(QT_LIBEXECDIR)/rcc
UIC = $(QT_LIBEXECDIR)/uic
# dnf install qt6-qtbase-devel qt6-qttools-devel

# ---------------------------------------------------------------------------

languagesupport_moc.cpp : languagesupport.h
	$(MOC) $^ -o $@ --include /usr/include/kdevplatform/language/interfaces/ilanguagesupport.h

noteview_moc.cpp : noteview.h
	$(MOC) $^ -o $@

highlighting/highlighting_moc.cpp : highlighting/highlighting.h
	$(MOC) $^ -o $@

projectconfig/projectconfig_moc.cpp : projectconfig/projectconfig.h
	$(MOC) $^ -o $@

projectconfig/ui_projectconfig.h : projectconfig/projectconfig.ui
	$(UIC) $< -o $@

projectconfig/projectconfig.o : projectconfig/ui_projectconfig.h

settings/settings_moc.cpp : settings/settings.h
	$(MOC) $^ -o $@

languagesupport_factory.cpp : languagesupport.cc easysupport.json
	$(MOC) $< -o $@ -I/usr/include/KF6/KCoreAddons

languagesupport.o : languagesupport_factory.cpp


easysupport_qrc.cpp : easysupport.qrc
	$(RCC) $^ -o $@ --name kview

# ---------------------------------------------------------------------------
# parser C-- se generuje z cmm/cmm.g (grm); zdroje jsou v parsing/

parsing/.parser.stamp : $(GRAMMAR) $(wildcard $(GRM_DIR)/*.py)
	cd $(GRM_DIR) && python3 cparser.py --cpp --gram-compat \
	   --namespace-open OPEN_NAMESPACE --namespace-close CLOSE_NAMESPACE \
	   --header ../klanguage/parsing/cmm_parser.hpp \
	   --code ../klanguage/parsing/cmm_parser.cpp ../cmm/cmm.g
	touch $@

$(GENERATED) : parsing/.parser.stamp

parser : parsing/.parser.stamp

# samostatny test parseru (bez KDevelop): prelozi parser a projde testovaci zdroje
TEST_PARSER_DIR = ../cmm/tests-basic
TEST_EXAMPLES_DIR = ../tests/examples

# preproc.cc: v #if 0 je samostatna uvozovka; lexer EnvInput cte i preskoceny
# text a ohlasi "character constant exceeds line" (kompilator tam ma includy)
TEST_EXAMPLES = $(filter-out $(TEST_EXAMPLES_DIR)/preproc.cc,$(wildcard $(TEST_EXAMPLES_DIR)/*.cc))

PARSER_TEST_SOURCES = \
   parsing/cmm_data.cpp \
   parsing/cmm_lexer.cpp \
   parsing/cmm_parser.cpp \
   parsing/cmm_lexer_impl.cc \
   parsing/cmm_ide_parser.cc \
   parsing/test-cmm-parser.cc

test-parser : $(GENERATED) $(UTILS)/libutils.a
	g++ -std=c++11 -w -I parsing -I $(UTILS) $(PARSER_TEST_SOURCES) \
	   $(UTILS)/libutils.a -o _parser-test
	./_parser-test $(TEST_PARSER_DIR)/*.c $(TEST_EXAMPLES)

# RPM zavislosti pluginu; na jinych systemech se kontrola preskoci.
test-fedora :
	../tests/test-fedora-klanguage.sh

test-metadata :
	python3 ../tests/test-klanguage-metadata.py

test-sourcepatterns :
	$(CXX) -std=c++17 -fPIC -I projectconfig projectconfig/sourcepatterns.cc \
	   projectconfig/test-sourcepatterns.cc $(shell pkg-config Qt6Core --cflags --libs) \
	   -o _sourcepatterns-test
	./_sourcepatterns-test

# GUI integracni test; neni soucasti beznych testu bez X session.
test-routing :
	../tests/test-klanguage-routing.sh

# utils se do pluginu (shared) musi prelozit s -fPIC; hotova libutils.a
# z root Makefile je bez -fPIC, proto si zdroje prekladame sami
UTIL_OBJECTS = \
   _utils/conv.o \
   _utils/str.o \
   _utils/inf.o \
   _utils/textio.o \
   _utils/envio.o

_utils/%.o : $(UTILS)/%.cc
	@mkdir -p _utils
	$(CXX) $(CXXFLAGS) -c $< -o $@

-include $(OBJECTS:.o=.d) $(UTIL_OBJECTS:.o=.d)

$(UTILS)/libutils.a : FORCE
	$(MAKE) -C $(UTILS) libutils.a

FORCE:

$(LIBRARY) : $(OBJECTS) $(UTIL_OBJECTS)
	$(LINK.cc) -shared $(OBJECTS) $(UTIL_OBJECTS) -o $@

# ---------------------------------------------------------------------------

INSTALL_DIR = "_library"
KDEV_PLUGIN_VERSION = $(shell sed -n 's/^set(KDEV_PLUGIN_VERSION \([0-9][0-9]*\)).*/\1/p' /usr/lib64/cmake/KDevPlatform/KDevPlatformConfig.cmake)
LIBRARY_DIR = "$(INSTALL_DIR)/lib64/qt6/plugins/kdevplatform/$(KDEV_PLUGIN_VERSION)"
PACKAGE_DIR = "$(INSTALL_DIR)/share/mime/packages"
SYNTAX_DIR = "$(INSTALL_DIR)/share/org.kde.syntax-highlighting/syntax"

install : all
	mkdir -p $(LIBRARY_DIR)
	cp $(LIBRARY) $(LIBRARY_DIR)
	mkdir -p $(PACKAGE_DIR)
	rm -f $(PACKAGE_DIR)/package-x-easy.xml
	cp package-x-cmm.xml $(PACKAGE_DIR)
	mkdir -p $(SYNTAX_DIR)
	cp highlighting/easy.xml $(SYNTAX_DIR)
	cd $(PACKAGE_DIR)/../../.. ; update-mime-database share/mime

# ---------------------------------------------------------------------------

# CLEAN

CLEAN_FILES = *_moc.cpp *_factory.cpp *_qrc.cpp *.o *.so _parser-test _sourcepatterns-test
CLEAN_FILES += completion/*.o
CLEAN_FILES += highlighting/*.o highlighting/*_moc.cpp
CLEAN_FILES += navigation/*.o
CLEAN_FILES += parsing/*.o
CLEAN_FILES += projectconfig/*.o projectconfig/*_moc.cpp projectconfig/ui_projectconfig.h
CLEAN_FILES += settings/*.o settings/*_moc.cpp
CLEAN_FILES += _utils/*.o
CLEAN_FILES += $(OBJECTS:.o=.d) $(UTIL_OBJECTS:.o=.d)

clean:
	- rm -rf .deps
	test -z "$(CLEAN_FILES)" || rm -f $(CLEAN_FILES)

clean-parser:
	rm -f $(GENERATED) parsing/.parser.stamp

.PHONY: all clean clean-parser parser test-parser test-fedora test-metadata test-sourcepatterns test-routing

# ---------------------------------------------------------------------------
