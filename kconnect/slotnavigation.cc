#include "slotnavigation.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QUrl>
#include <QXmlStreamReader>

#include <KTextEditor/Document>

#include <interfaces/icore.h>
#include <interfaces/idocument.h>
#include <interfaces/idocumentcontroller.h>

#include <language/duchain/declaration.h>
#include <language/duchain/duchain.h>
#include <language/duchain/duchainlock.h>
#include <language/duchain/ducontext.h>
#include <language/duchain/functiondefinition.h>
#include <language/duchain/topducontext.h>

namespace ConnectModule
{
namespace
{

struct ClassTarget
{
   KDevelop::Declaration * declaration = nullptr;
   KDevelop::DUContext * context = nullptr;
};

QString uiClassName (const QUrl & uiUrl)
{
   QFile file (uiUrl.toLocalFile ());
   if (! file.open (QIODevice::ReadOnly | QIODevice::Text)) return QString ();

   QXmlStreamReader xml (& file);
   while (! xml.atEnd ())
   {
      if (xml.readNext () == QXmlStreamReader::StartElement &&
          xml.name () == QStringLiteral ("class"))
      {
         return xml.readElementText ().trimmed ();
      }
   }
   return QString ();
}

void collectClassTargets (KDevelop::DUContext * context,
                          const QString & className,
                          QList<ClassTarget> & targets)
{
   if (context == nullptr) return;

   const QVector<KDevelop::Declaration *> declarations = context->localDeclarations ();
   for (KDevelop::Declaration * declaration : declarations)
   {
      if (declaration == nullptr || declaration->identifier ().toString () != className)
         continue;

      KDevelop::DUContext * internal = declaration->internalContext ();
      if (internal != nullptr && internal->type () == KDevelop::DUContext::Class)
         targets.append ({declaration, internal});
   }

   const QVector<KDevelop::DUContext *> children = context->childContexts ();
   for (KDevelop::DUContext * child : children)
      collectClassTargets (child, className, targets);
}

int targetScore (const ClassTarget & target, const QDir & uiDir,
                 const QString & className)
{
   const QFileInfo header (target.declaration->url ().toUrl ().toLocalFile ());
   int score = 0;
   if (header.dir () == uiDir) score += 1000;
   if (header.baseName ().compare (className, Qt::CaseInsensitive) == 0) score += 100;
   score -= QDir (uiDir).relativeFilePath (header.filePath ()).count (QStringLiteral ("../"));
   return score;
}

KDevelop::Declaration * findMethod (const ClassTarget & target, const QString & methodName)
{
   const QVector<KDevelop::Declaration *> declarations = target.context->localDeclarations ();
   for (KDevelop::Declaration * declaration : declarations)
   {
      if (declaration == nullptr || ! declaration->isFunctionDeclaration () ||
          declaration->identifier ().toString () != methodName)
      {
         continue;
      }

      if (KDevelop::Declaration * definition = KDevelop::FunctionDefinition::definition (declaration))
         return definition;
      return declaration;
   }
   return nullptr;
}

bool isSourceUrl (const QUrl & url)
{
   const QString suffix = QFileInfo (url.toLocalFile ()).suffix ().toLower ();
   return suffix == QStringLiteral ("cpp") || suffix == QStringLiteral ("cc") ||
          suffix == QStringLiteral ("cxx") || suffix == QStringLiteral ("c++");
}

QUrl findSourceUrl (const ClassTarget & target, const QUrl & headerUrl)
{
   const QVector<KDevelop::Declaration *> declarations = target.context->localDeclarations ();
   for (KDevelop::Declaration * declaration : declarations)
   {
      if (declaration == nullptr || ! declaration->isFunctionDeclaration ()) continue;
      KDevelop::Declaration * definition = KDevelop::FunctionDefinition::definition (declaration);
      if (definition != nullptr && isSourceUrl (definition->url ().toUrl ()))
         return definition->url ().toUrl ();
   }

   const QFileInfo header (headerUrl.toLocalFile ());
   const QStringList suffixes = {QStringLiteral ("cpp"), QStringLiteral ("cc"),
                                 QStringLiteral ("cxx"), QStringLiteral ("c++")};
   for (const QString & suffix : suffixes)
   {
      const QString candidate = header.dir ().filePath (header.completeBaseName () + QLatin1Char ('.') + suffix);
      if (QFileInfo::exists (candidate)) return QUrl::fromLocalFile (candidate);
   }
   return QUrl ();
}

QStringList splitParameters (const QString & text)
{
   QStringList result;
   int depth = 0;
   int start = 0;
   for (int i = 0; i < text.size (); ++ i)
   {
      const QChar ch = text.at (i);
      if (ch == QLatin1Char ('<') || ch == QLatin1Char ('(') || ch == QLatin1Char ('['))
         ++ depth;
      else if (ch == QLatin1Char ('>') || ch == QLatin1Char (')') || ch == QLatin1Char (']'))
         depth = qMax (0, depth - 1);
      else if (ch == QLatin1Char (',') && depth == 0)
      {
         result.append (text.mid (start, i - start).trimmed ());
         start = i + 1;
      }
   }

   const QString last = text.mid (start).trimmed ();
   if (! last.isEmpty ()) result.append (last);
   return result;
}

QString methodArguments (const QString & signalSignature, const QStringList & parameterNames)
{
   const int open = signalSignature.indexOf (QLatin1Char ('('));
   const int close = signalSignature.lastIndexOf (QLatin1Char (')'));
   if (open < 0 || close <= open) return QString ();

   const QStringList types = splitParameters (signalSignature.mid (open + 1, close - open - 1));
   QStringList arguments;
   for (int i = 0; i < types.size (); ++ i)
   {
      QString name = parameterNames.value (i).trimmed ();
      if (name.isEmpty ()) name = QStringLiteral ("arg%1").arg (i + 1);
      arguments.append (types.at (i) + QLatin1Char (' ') + name);
   }
   return arguments.join (QStringLiteral (", "));
}

KTextEditor::Cursor cursorAtOffset (const QString & text, int offset)
{
   const int line = text.left (offset).count (QLatin1Char ('\n'));
   const int previousNewline = text.lastIndexOf (QLatin1Char ('\n'), offset - 1);
   const int column = previousNewline < 0 ? offset : offset - previousNewline - 1;
   return KTextEditor::Cursor (line, column);
}

bool openAt (const QUrl & url, const KTextEditor::Cursor & cursor)
{
   KDevelop::IDocument * document = KDevelop::ICore::self ()->documentController ()->openDocument (
      url, KTextEditor::Range (cursor, cursor));
   return document != nullptr;
}

} // namespace

bool navigateToSourceSlot (const QUrl & uiUrl,
                           const QString & objectName,
                           const QString & signalSignature,
                           const QStringList & parameterNames,
                           QString * resultMessage)
{
   auto fail = [resultMessage] (const QString & message) {
      if (resultMessage != nullptr) * resultMessage = message;
      return false;
   };

   if (! uiUrl.isLocalFile ())
      return fail (QStringLiteral ("Open the corresponding .ui file before using Go to slot."));

   const QString className = uiClassName (uiUrl);
   if (className.isEmpty ()) return fail (QStringLiteral ("Cannot read the class name from the .ui file."));

   const int parenthesis = signalSignature.indexOf (QLatin1Char ('('));
   const QString signalName = parenthesis < 0 ? signalSignature.trimmed ()
                                               : signalSignature.left (parenthesis).trimmed ();
   const QString methodName = QStringLiteral ("on_") + objectName + QLatin1Char ('_') + signalName;
   const QRegularExpression identifier (QStringLiteral ("^[A-Za-z_][A-Za-z0-9_]*$"));
   if (! identifier.match (objectName).hasMatch () || ! identifier.match (signalName).hasMatch ())
      return fail (QStringLiteral ("The object or signal name cannot be used in a C++ method name."));

   const QString arguments = methodArguments (signalSignature, parameterNames);
   const QDir uiDir = QFileInfo (uiUrl.toLocalFile ()).dir ();

   ClassTarget target;
   KDevelop::Declaration * existing = nullptr;
   QUrl headerUrl;
   QUrl sourceUrl;
   QString qualifiedClassName;
   KTextEditor::Cursor existingCursor;
   KTextEditor::Cursor declarationCursor;

   {
      KDevelop::DUChainReadLocker lock (KDevelop::DUChain::lock ());
      const QList<KDevelop::TopDUContext *> chains = KDevelop::DUChain::self ()->allChains ();
      QList<ClassTarget> targets;
      for (KDevelop::TopDUContext * chain : chains)
         collectClassTargets (chain, className, targets);

      int bestScore = -1000000;
      for (const ClassTarget & candidate : targets)
      {
         const int score = targetScore (candidate, uiDir, className);
         if (score > bestScore)
         {
            bestScore = score;
            target = candidate;
         }
      }

      if (target.declaration == nullptr)
      {
         return fail (QStringLiteral ("Class %1 was not found in KDevelop's parsed sources. Open its header and implementation first.").arg (className));
      }

      existing = findMethod (target, methodName);
      if (existing != nullptr)
      {
         headerUrl = existing->url ().toUrl ();
         existingCursor = existing->transformFromLocalRevision (existing->range ()).start ();
      }
      else
      {
         headerUrl = target.declaration->url ().toUrl ();
         sourceUrl = findSourceUrl (target, headerUrl);
         qualifiedClassName = target.declaration->qualifiedIdentifier ().toString ();
         declarationCursor = target.context->transformFromLocalRevision (target.context->range ()).end ();
         if (declarationCursor.column () > 0)
            declarationCursor.setColumn (declarationCursor.column () - 1);
      }
   }

   if (existing != nullptr)
   {
      if (! openAt (headerUrl, existingCursor))
         return fail (QStringLiteral ("Cannot open the document containing %1.").arg (methodName));
      if (resultMessage != nullptr)
         * resultMessage = QStringLiteral ("Found existing slot %1 in %2.").arg (methodName, headerUrl.toLocalFile ());
      return true;
   }

   if (! sourceUrl.isLocalFile ())
      return fail (QStringLiteral ("Cannot find the implementation file for class %1.").arg (className));

   KDevelop::IDocumentController * documents = KDevelop::ICore::self ()->documentController ();
   KDevelop::IDocument * headerDocument = documents->openDocument (headerUrl);
   KDevelop::IDocument * sourceDocument = documents->openDocument (sourceUrl);
   if (headerDocument == nullptr || sourceDocument == nullptr ||
       headerDocument->textDocument () == nullptr || sourceDocument->textDocument () == nullptr)
   {
      return fail (QStringLiteral ("Cannot open the header and implementation as text documents."));
   }

   KTextEditor::Document * headerText = headerDocument->textDocument ();
   KTextEditor::Document * sourceText = sourceDocument->textDocument ();

   // Textova kontrola pokryva i dosud nenaparsovane nebo prave vlozene metody.
   QString classPattern = QRegularExpression::escape (qualifiedClassName);
   classPattern.replace (QStringLiteral ("::"), QStringLiteral ("\\s*::\\s*"));
   const QRegularExpression definitionPattern (
      QStringLiteral ("\\b") + classPattern + QStringLiteral ("\\s*::\\s*") +
      QRegularExpression::escape (methodName) + QStringLiteral ("\\s*\\("));
   const QRegularExpressionMatch definitionMatch = definitionPattern.match (sourceText->text ());
   if (definitionMatch.hasMatch ())
   {
      const KTextEditor::Cursor cursor = cursorAtOffset (sourceText->text (), definitionMatch.capturedStart ());
      openAt (sourceUrl, cursor);
      if (resultMessage != nullptr)
         * resultMessage = QStringLiteral ("Found existing slot %1 in %2.").arg (methodName, sourceUrl.toLocalFile ());
      return true;
   }

   const QRegularExpression declarationPattern (
      QStringLiteral ("\\b") + QRegularExpression::escape (methodName) + QStringLiteral ("\\s*\\("));
   const bool haveDeclaration = declarationPattern.match (headerText->text ()).hasMatch ();
   if (! haveDeclaration)
   {
      if (declarationCursor.line () < 0 || declarationCursor.line () >= headerText->lines ())
         return fail (QStringLiteral ("Cannot locate the closing brace of class %1.").arg (className));

      const QString declarationText = QStringLiteral ("\nprivate slots:\n    void %1(%2);\n")
         .arg (methodName, arguments);
      if (! headerText->insertText (declarationCursor, declarationText))
         return fail (QStringLiteral ("Cannot insert the slot declaration into %1.").arg (headerUrl.toLocalFile ()));
   }

   const KTextEditor::Cursor definitionStart = sourceText->documentEnd ();
   const QString definitionText = QStringLiteral ("\nvoid %1::%2(%3)\n{\n}\n")
      .arg (qualifiedClassName, methodName, arguments);
   if (! sourceText->insertText (definitionStart, definitionText))
      return fail (QStringLiteral ("Cannot insert the slot definition into %1.").arg (sourceUrl.toLocalFile ()));

   const int definitionOffset = definitionText.indexOf (QStringLiteral ("void"));
   const int lineAdvance = definitionText.left (definitionOffset).count (QLatin1Char ('\n'));
   const KTextEditor::Cursor definitionCursor (definitionStart.line () + lineAdvance, 0);

   bool saved = true;
   if (! haveDeclaration) saved = headerDocument->save () && saved;
   saved = sourceDocument->save () && saved;

   openAt (sourceUrl, definitionCursor);
   if (resultMessage != nullptr)
   {
      * resultMessage = QStringLiteral ("Created slot %1 in %2 and %3.")
         .arg (methodName, headerUrl.toLocalFile (), sourceUrl.toLocalFile ());
      if (! saved) * resultMessage += QStringLiteral (" Warning: a document could not be saved.");
   }
   return true;
}

} // namespace ConnectModule
