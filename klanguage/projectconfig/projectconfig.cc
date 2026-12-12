/*****************************************************************************
 * Copyright (c) 2016 Sven Brauch <svenbrauch@gmail.com>                     *
 *                                                                           *
 * This program is free software; you can redistribute it and/or             *
 * modify it under the terms of the GNU General Public License as            *
 * published by the Free Software Foundation; either version 2 of            *
 * the License, or (at your option) any later version.                       *
 *                                                                           *
 * This program is distributed in the hope that it will be useful,           *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the             *
 * GNU General Public License for more details.                              *
 *                                                                           *
 * You should have received a copy of the GNU General Public License         *
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.     *
 *****************************************************************************
 */

#include "projectconfig.h"
#include "ui_projectconfig.h"

#include <QIcon>

namespace Easy
{

EasyProjectConfig::EasyProjectConfig (KDevelop::IPlugin * self, const KDevelop::ProjectConfigOptions & options, QWidget * parent) :
    KDevelop::ConfigPage (self, nullptr, parent),
    m_ui (new Ui::EasyProjectConfigUI )
{
    m_configGroup = options.project->projectConfiguration()->group("easysupport");
    m_project = options.project;
    m_ui->setupUi(this);
}

EasyProjectConfig::~EasyProjectConfig()
{
    delete m_ui;
}

void EasyProjectConfig::apply()
{
    m_configGroup.writeEntry("interpreter", m_ui->pythonInterpreter->text());
}

void EasyProjectConfig::defaults()
{
    m_ui->pythonInterpreter->setText(QString());
}

void EasyProjectConfig::reset()
{
    m_ui->pythonInterpreter->setText(m_configGroup.readEntry("interpreter"));
}

QString EasyProjectConfig::name() const
{
    return i18n("Easy Language");
}

QString EasyProjectConfig::fullName() const
{
    return i18n("Easy Language Settings");
}

QIcon EasyProjectConfig::icon() const
{
    // return QIcon::fromTheme(QStringLiteral("folder-yellow"));
    return QIcon::fromTheme(QStringLiteral("weather-clear"));
}

} // end of namespace
