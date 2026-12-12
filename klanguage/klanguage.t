project "klanguage";

make
{
   // automake = true;
   // autoinit = true;
   autoclean = true;
   debug = true;
   kdevelop = true;

   // completion ... from kdev-python and extra-plugins/java
   // parsing ... from extra-plugins/ruby
   // highlighting ... from kdev-python
   // navigation ... from kdev-python
   // easylanguagesupport ... from kdev-python
   // settings ... from kdevelop/plugins/cmakebuilder
   // projectconfig ... from kdev-python

   #define COMPLETION
   #define HIGHLIGHTING
   // #define NAVIGATION
   #define USE

   #define SETTINGS
   #define PROJECTCONFIG

   #define TRACEVIEW

   library "easylanguagesupport"
   {
      use_utils;
      use_code;

      cc_source "parsing/node.cc";
      cc_source "parsing/editorintegrator.cc";
      cc_source "parsing/visitor.cc";
      cc_source "parsing/contextbuilder.cc";
      cc_source "parsing/typebuilder.cc";
      cc_source "parsing/declarationbuilder.cc";
      cc_source "parsing/parser.cc";
      cc_source "parsing/parsesession.cc";
      cc_source "parsing/ducontext.cc";

      #ifdef COMPLETION
      cxxflags "-D COMPLETION";
      cc_source "completion/model.cc";
      cc_source "completion/worker.cc";
      cc_source "completion/items.cc";
      cc_source "completion/context.cc";
      // cc_source "completion/helpers.cc";
      // moc_rule  "completion/model";
      #endif

      #ifdef HIGHLIGHTING
      cxxflags "-D HIGHLIGHTING";
      cc_source "highlighting/easyhighlighting.cc";
      moc_rule "highlighting/easyhighlighting";
      #endif

      #ifdef NAVIGATION
      cxxflags "-D NAVIGATION";
      cc_source "navigation/declarationnavigationcontext.cc";
      cc_source "navigation/navigationwidget.cc";
      #endif

      #ifdef USE
      cxxflags "-D USE";
      cc_source "parsing/usebuilder.cc";
      #endif

      #ifdef SETTINGS
      cxxflags "-D SETTINGS";
      h_cc_source "settings/easyconfig.cc";
      // moc_rule  "settings/easyconfig";
      uic_rule  "settings/easyconfig";
      #endif

      #ifdef PROJECTCONFIG
      cxxflags "-D PROJECTCONFIG";
      h_cc_source "projectconfig/projectconfigpage.cc";
      moc_rule  "projectconfig/projectconfigpage";
      uic_rule  "projectconfig/projectconfigpage";
      #endif

      #ifdef TRACEVIEW
      cxxflags "-D TRACEVIEW";
      cc_source "traceview.cc";
      moc_rule "traceview";
      #endif

      cc_source "trace.cc";

      cc_source "easyparsejob.cc";

      cc_source "easylanguagesupport.cc";
      moc_kdevelop5 "easylanguagesupport";
      rcc_rule "easysupport" { use_name = "easylanguagesupport.cc"; }
      rule "easylanguagesupport.o: easysupport.json easysupport.rc easysupport.qrc";

      cxxflags "-I .";

      cxxflags "-I ./parsing";

      #ifdef HIGHLIGHTING
      cxxflags "-I ./highlighting";
      #endif

      #ifdef NAVIGATION
      cxxflags "-I ./navigation";
      #endif

      #ifdef COMPLETION
      cxxflags "-I ./completion";
      #endif

      #ifdef SETTINGS
      cxxflags "-I ./settings";
      #endif

      #ifdef PROJECTCONFIG
      cxxflags "-I ./projectconfig";
      #endif
   }


   /* libraries */

   lib_qt5;
   lib_kdevelop5;

   cxxflags "-Wl,--no-undefined";
   ldflags "-lKF5CoreAddons";
   ldflags "-lKF5ConfigCore";
   ldflags "-lKF5ConfigGui";
   ldflags "-lKF5I18n";
   ldflags "-lKF5IconThemes";
   ldflags "-lKF5TextEditor";
   ldflags "-lKF5ThreadWeaver";
   ldflags "-lKF5XmlGui";
   ldflags "-lKDevPlatformInterfaces";
   ldflags "-lKDevPlatformLanguage";
   ldflags "-lKDevPlatformSerialization";

   /* INSTALL */

   defn "PLUGIN = easylanguagesupport";

   install_kdevelop "lib/qt/plugins/kdevplatform/$(KDEVPLATFORM_VER)/$(PLUGIN).so" { exec=true; }

   defn "MIME_PACKAGE = package-x-easy.xml";
   defn "MIME_DIR = text"; // only for uninstall
   defn "MIME_FILE = x-easy.xml"; // only for uninstall

   install_kdevelop "share/mime/packages/$(MIME_PACKAGE)";
   uninstall_kdevelop "share/mime/$(MIME_DIR)/$(MIME_FILE)";
   mime_kdevelop;

   defn "SYNTAX_FILE = easy.xml";

   install_kdevelop "share/apps/katepart/syntax/$(SYNTAX_FILE)" { sub_dir = "highlighting"; }

   /* RUN */

   rule "run: install";
   rule "";
}

// dnf install kdevelop-devel kf5-kxmlgui-devel kf5-ktexteditor-devel kf5-kiconthemes-devel kf5-threadweaver-devel
