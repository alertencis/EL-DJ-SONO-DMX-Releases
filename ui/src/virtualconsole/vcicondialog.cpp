/*
  Q Light Controller Plus
  vcicondialog.cpp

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

#include <QDialogButtonBox>
#include <QPushButton>
#include <QListWidget>
#include <QVBoxLayout>
#include <QTabWidget>
#include <QCheckBox>

#include "vcicondialog.h"
#include "vciconlist.h"

VCIconDialog::VCIconDialog(QWidget *parent, const QString &iconPath, bool iconOnly)
    : QDialog(parent)
    , m_tabs(new QTabWidget(this))
    , m_iconOnly(new QCheckBox(tr("Hide the button text (still shown under the mouse)"), this))
{
    setWindowTitle(tr("Icon library"));
    resize(680, 480);

    m_iconOnly->setChecked(iconOnly);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, SIGNAL(accepted()), this, SLOT(accept()));
    connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_tabs);
    layout->addWidget(m_iconOnly);
    layout->addWidget(buttons);

    auto updateOk = [this, buttons]() {
        buttons->button(QDialogButtonBox::Ok)->setEnabled(this->iconPath().isEmpty() == false);
    };

    QListWidget *list = nullptr;
    for (const auto &icon : VCICONS)
    {
        if (icon.file == nullptr)
        {
            list = new QListWidget(m_tabs);
            list->setViewMode(QListView::IconMode);
            list->setMovement(QListView::Static);
            list->setResizeMode(QListView::Adjust);
            list->setIconSize(QSize(56, 56));
            list->setGridSize(QSize(104, 96));
            list->setWordWrap(true);
            connect(list, &QListWidget::itemSelectionChanged, this, updateOk);
            connect(list, &QListWidget::itemActivated, this, &QDialog::accept);
            m_tabs->addTab(list, tr(icon.name));
            continue;
        }

        QString file = QString("%1%2.svg").arg(path(), icon.file);
        QListWidgetItem *item = new QListWidgetItem(QIcon(file), tr(icon.name), list);
        item->setData(Qt::UserRole, file);
        if (file == iconPath)
        {
            list->setCurrentItem(item);
            m_tabs->setCurrentWidget(list);
        }
    }

    connect(m_tabs, &QTabWidget::currentChanged, this, updateOk);
    updateOk();
}

QListWidget *VCIconDialog::currentList() const
{
    return static_cast<QListWidget *>(m_tabs->currentWidget());
}

QString VCIconDialog::iconPath() const
{
    QList<QListWidgetItem *> selected = currentList()->selectedItems();
    return selected.isEmpty() ? QString() : selected.first()->data(Qt::UserRole).toString();
}

bool VCIconDialog::iconOnly() const
{
    return m_iconOnly->isChecked();
}
