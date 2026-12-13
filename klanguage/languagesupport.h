
#ifndef EASY_LANGUAGE_SUPPORT_H
#define EASY_LANGUAGE_SUPPORT_H

#include <interfaces/iplugin.h>
#include <interfaces/ilanguagecheck.h>
#include <interfaces/ilanguagecheckprovider.h>
#include <interfaces/ilanguagecontroller.h>
#include <language/interfaces/ilanguagesupport.h>
#include <language/duchain/topducontext.h>

#include <language/codecompletion/codecompletion.h>
#include <KPluginFactory>

#ifdef COMPLETION
   #include "model.h"
#endif

#ifdef HIGHLIGHTING
   #include "highlighting.h"
#endif

namespace KDevelop
{
   class ParseJob;
   class IDocument;
   // class IProject;
   class ICodeHighlighting;
   // class SimpleCursor;
}

namespace Easy {

#ifdef NOTEVIEW
  class NoteViewFactory;
#endif

class EasyLanguageSupport :
    public KDevelop::IPlugin,
    public KDevelop::ILanguageSupport
    // public KDevelop::ILanguageCheckProvider
{
   Q_OBJECT
   Q_INTERFACES (KDevelop::ILanguageSupport)
   // Q_INTERFACES (KDevelop::ILanguageCheckProvider)

   public:
      explicit EasyLanguageSupport (QObject *parent, const KPluginMetaData& metaData,
                                     const QVariantList& args = QVariantList());
      virtual ~ EasyLanguageSupport () override;

      /* Name Of the Language */
      virtual QString name () const override;

      /* Parsejob used by background parser to parse given Url */
      virtual KDevelop::ParseJob * createParseJob (const KDevelop::IndexedString & url) override;

      #ifdef HIGHLIGHTING
      /* the code highlighter */
      virtual KDevelop::ICodeHighlighting * codeHighlighting () const override;
      #endif

      // KDevelop::BasicRefactoring* refactoring() const override;

      // KDevelop::ContextMenuExtension contextMenuExtension(KDevelop::Context* context, QWidget* parent) override;

     static EasyLanguageSupport * self ();

     virtual void unload () override;

      #ifdef SETTINGS
      int configPages() const override;
      KDevelop::ConfigPage* configPage(int number, QWidget* parent) override;
      #endif

      #ifdef PROJECTCONFIG
      int perProjectConfigPages() const override;
      KDevelop::ConfigPage* perProjectConfigPage(int number, const KDevelop::ProjectConfigOptions& options, QWidget* parent) override;
      #endif

      // QStringList extensions() const;

   #if 0
   private Q_SLOTS:
       void documentLoaded (KDevelop::IDocument * document);
       void documentClosed (KDevelop::IDocument * document);
       void projectOpened( KDevelop::IProject * project);
       void projectClosing (KDevelop::IProject * project);
       void documentChanged (KDevelop::IDocument * document);
       void documentActivated (KDevelop::IDocument * document);
   #endif

   #if 0
   /**
    * The following functions are used to allow navigation-features, tooltips, etc. for non-duchain language objects.
    * In C++, they are used to allow highlighting and navigation of macro-uses.
    * */

   /**Should return the local range within the given url that belongs to the
     *special language-object that contains @param position, or (KUrl(), SimpleRange:invalid()) */
   virtual KDevelop::SimpleRange specialLanguageObjectRange (const KUrl & url, const KDevelop::SimpleCursor & position);

   /**Should return a navigation-widget for the
     *special language-object that contains @param position refers, or 0. */
   virtual QWidget* specialLanguageObjectNavigationWidget(const KUrl& url, const KDevelop::SimpleCursor& position);

   /**Should return the source-range and source-document that the
     *special language-object that contains @param position refers to, or SimpleRange:invalid(). */
   virtual QPair<KUrl, KDevelop::SimpleCursor> specialLanguageObjectJumpCursor(const KUrl& url, const KDevelop::SimpleCursor& position);
   #endif

   private Q_SLOTS:
      void run ();

   private:
      static EasyLanguageSupport* m_self;

      #ifdef HIGHLIGHTING
      KDevelop::CodeHighlighting* m_highlighting;
      #endif

      #ifdef NOTEVIEW
      NoteViewFactory * m_note_factory;
      #endif
};

/* ----------------------------------------------------------------------- */

// K_PLUGIN_FACTORY_WITH_JSON (EasyLanguageSupportFactory, "klanguage.json", registerPlugin <EasyLanguageSupport>(); )

/*
class EasyLanguageSupportFactory : public KPluginFactory
{
    Q_OBJECT
    Q_INTERFACES (KPluginFactory)
    Q_PLUGIN_METADATA (IID "org.kde.KPluginFactory" FILE "easysupport.json")
public:
    explicit EasyLanguageSupportFactory () { registerPlugin <EasyLanguageSupport> (); }
    ~ EasyLanguageSupportFactory () { }
};
*/

// myplugin.moc: myplugin.h
//        $(MOC) $< -o $@ -I /usr/include/KF5/KCoreAddons

} // end of namespace

#endif // EASYLANGUAGESUPPORT_H
