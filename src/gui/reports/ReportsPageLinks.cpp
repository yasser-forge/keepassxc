/*
 *  Copyright (C) 2026 KeePassXC Team <team@keepassxc.org>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 2 or (at your option)
 *  version 3 of the License.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "ReportsPageLinks.h"

#include "ReportsWidgetLinks.h"
#include "gui/Icons.h"

ReportsPageLinks::ReportsPageLinks()
    : m_linksWidget(new ReportsWidgetLinks())
{
}

QString ReportsPageLinks::name()
{
    return QObject::tr("Links & Recovery");
}

QIcon ReportsPageLinks::icon()
{
    return icons()->icon(QStringLiteral("preferences-system-network-sharing"));
}

QWidget* ReportsPageLinks::createWidget()
{
    return m_linksWidget;
}

void ReportsPageLinks::loadSettings(QWidget* widget, QSharedPointer<Database> db)
{
    const auto settingsWidget = reinterpret_cast<ReportsWidgetLinks*>(widget);
    settingsWidget->loadSettings(db);
}

void ReportsPageLinks::saveSettings(QWidget* widget)
{
    const auto settingsWidget = reinterpret_cast<ReportsWidgetLinks*>(widget);
    settingsWidget->saveSettings();
}
