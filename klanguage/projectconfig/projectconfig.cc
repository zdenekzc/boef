#include "projectconfig.h"
#include "ui_projectconfig.h"

#include <QIcon>
#include <QPlainTextEdit>

#include <interfaces/icore.h>
#include <interfaces/iprojectcontroller.h>

namespace Easy
{

EasyProjectConfig::EasyProjectConfig (KDevelop::IPlugin * self, const KDevelop::ProjectConfigOptions & options, QWidget * parent) :
    KDevelop::ConfigPage (self, nullptr, parent),
    m_ui (new Ui::EasyProjectConfigUI)
{
    m_configGroup = options.project->projectConfiguration()->group ("easysupport");
    m_project = options.project;
    m_ui->setupUi (this);
    connect (m_ui->sourcePatterns, &QPlainTextEdit::textChanged,
             this, &KDevelop::ConfigPage::changed);
}

EasyProjectConfig::~EasyProjectConfig ()
{
    delete m_ui;
}

void EasyProjectConfig::apply ()
{
    QStringList patterns;
    const QStringList lines = m_ui->sourcePatterns->toPlainText ().split (QLatin1Char ('\n'));
    for (const QString & line : lines)
    {
        const QString pattern = line.trimmed ();
        if (! pattern.isEmpty ()) patterns.append (pattern);
    }

    const QStringList previous = m_configGroup.readEntry ("sourcePatterns", QStringList ());
    m_configGroup.writeEntry ("sourcePatterns", patterns);
    m_configGroup.sync ();

    if (patterns != previous && KDevelop::ICore::self ())
        KDevelop::ICore::self ()->projectController ()->reparseProject (m_project, true, false);
}

void EasyProjectConfig::defaults ()
{
    m_ui->sourcePatterns->clear ();
}

void EasyProjectConfig::reset ()
{
    const QStringList patterns = m_configGroup.readEntry ("sourcePatterns", QStringList ());
    m_ui->sourcePatterns->setPlainText (patterns.join (QLatin1Char ('\n')));
}

QString EasyProjectConfig::name () const
{
    return i18n ("C-- Language");
}

QString EasyProjectConfig::fullName () const
{
    return i18n ("C-- Language Settings");
}

QIcon EasyProjectConfig::icon () const
{
    return QIcon::fromTheme (QStringLiteral ("text-x-c++src"));
}

} // namespace Easy
