#ifndef PASCAL_LANGUAGE_SUPPORT_H
#define PASCAL_LANGUAGE_SUPPORT_H

#include <interfaces/iplugin.h>
#include <language/interfaces/ilanguagesupport.h>
#include <language/duchain/topducontext.h>
#include <KPluginFactory>

namespace KDevelop
{
class CodeHighlighting;
class IToolViewFactory;
}

namespace Pascal
{

class PascalHighlighting;
class PascalParseJob;

class PascalLanguageSupport : public KDevelop::IPlugin, public KDevelop::ILanguageSupport
{
   Q_OBJECT
   Q_INTERFACES (KDevelop::ILanguageSupport)

public:
   PascalLanguageSupport (QObject * parent, const KPluginMetaData & metaData,
                          const QVariantList & args = QVariantList ());
   ~PascalLanguageSupport () override;

   QString name () const override;
   KDevelop::ParseJob * createParseJob (const KDevelop::IndexedString & url) override;
   KDevelop::ICodeHighlighting * codeHighlighting () const override;

   static PascalLanguageSupport * self ();
   void unload () override;

private Q_SLOTS:
   void run ();

private:
   static PascalLanguageSupport * m_self;
   KDevelop::CodeHighlighting * m_highlighting;
   KDevelop::IToolViewFactory * m_classViewFactory;
};

} // namespace Pascal

#endif // PASCAL_LANGUAGE_SUPPORT_H
