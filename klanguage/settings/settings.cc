/* KDevelop CCMake Support
 *
 * Copyright 2012 Aleix Pol Gonzalez <aleixpol@kde.org>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301, USA.
 */

#include "settings.h"
#include "ui_settings.h"

#include <QIcon>
#include <QWidget>

#include <kconfigskeleton.h>

#include <iostream>
using namespace std;

namespace Easy
{

EasySettings::EasySettings (KDevelop::IPlugin * plugin, QWidget * parent) :
    KDevelop::ConfigPage (plugin, new KConfigSkeleton /* important */, parent),
    m_configWidget (new Ui::EasySettingsUI )
{
    // cout << endl << endl << "   ***    EasyConfig::EasyConfig   ***" << endl << endl;
    m_configWidget->setupUi (this);
}

EasySettings::~EasySettings()
{
    delete m_configWidget;
}

QString EasySettings::name() const
{
    return i18n ("Easy Language");
}

QString EasySettings::fullName() const
{
    return i18n ("Easy Language Settings");
}

QIcon EasySettings::icon() const
{
    // return QIcon::fromTheme ("folder-yellow");
    return QIcon::fromTheme ("weather-clear");
}

} // end of namespace

