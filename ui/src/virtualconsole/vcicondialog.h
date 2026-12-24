/*
  Q Light Controller Plus
  vcicondialog.h

  Licensed under the Apache License, Version 2.0 (the "License");
  you may not use this file except in compliance with the License.
  You may obtain a copy of the License at

      http://www.apache.org/licenses/LICENSE-2.0.txt

  Unless required by applicable law or agreed to in writing, software
  distributed under the License is distributed on an "AS IS" BASIS,
  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  See the License for the specific language governing permissions and
  limitations under the License.
*/

#ifndef VCICONDIALOG_H
#define VCICONDIALOG_H

#include <QDialog>

class QListWidget;
class QTabWidget;
class QCheckBox;

/** @addtogroup ui_vc_widgets
 * @{
 */

/** Choice of a button icon in the built-in library */
class VCIconDialog final : public QDialog
{
    Q_OBJECT

public:
    VCIconDialog(QWidget *parent, const QString &iconPath, bool iconOnly);

    /** Where the icons are stored in the resources */
    static QString path() { return QStringLiteral(":/vcicons/"); }

    /** Empty if nothing is selected */
    QString iconPath() const;
    bool iconOnly() const;

private:
    QListWidget *currentList() const;

private:
    QTabWidget *m_tabs;
    QCheckBox *m_iconOnly;
};

/** @} */

#endif
