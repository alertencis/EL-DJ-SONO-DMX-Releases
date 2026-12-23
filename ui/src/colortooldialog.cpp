/*
  Q Light Controller Plus
  colortooldialog.cpp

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
#include <QXmlStreamReader>
#include <QSignalBlocker>
#include <QColorDialog>
#include <QInputDialog>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QGridLayout>
#include <QTabWidget>
#include <QComboBox>
#include <QFileInfo>
#include <QLineEdit>
#include <QSpinBox>
#include <QSlider>
#include <QLabel>
#include <QDebug>
#include <QDir>

#include "colortooldialog.h"
#include "qlcpalette.h"
#include "qlcconfig.h"
#include "qlcfile.h"
#include "scene.h"
#include "doc.h"

#define RGB_ROLE    Qt::UserRole
#define WAUV_ROLE   (Qt::UserRole + 1)
#define ID_ROLE     (Qt::UserRole + 2)

ColorToolDialog::ColorToolDialog(Doc *doc, int components, const QColor &rgb,
                                 const QColor &wauv, QWidget *parent)
    : QDialog(parent)
    , m_doc(doc)
{
    Q_ASSERT(doc != NULL);
    setWindowTitle(tr("Color tool"));

    QGridLayout *lay = new QGridLayout(this);

    /* RGB */
    m_picker = new QColorDialog(this);
    m_picker->setWindowFlags(Qt::Widget);
    m_picker->setOptions(QColorDialog::NoButtons | QColorDialog::DontUseNativeDialog);
    lay->addWidget(m_picker, 0, 0, 1, 3);
    m_picker->setVisible(components & RGB);
    connect(m_picker, &QColorDialog::currentColorChanged, this,
            [this]() { emit colorChanged(this->rgb(), this->wauv()); });
    // the ESC key pressed in the embedded dialog must close this one
    connect(m_picker, &QDialog::rejected, this, &QDialog::reject);

    /* White, Amber and UV */
    const QString names[] = { tr("White"), tr("Amber"), tr("UV") };
    for (int i = 0; i < 3; i++)
    {
        QLabel *label = new QLabel(names[i], this);
        QSlider *slider = new QSlider(Qt::Horizontal, this);
        QSpinBox *spin = new QSpinBox(this);
        slider->setRange(0, 255);
        slider->setMinimumWidth(200);
        slider->setAccessibleName(names[i]);
        spin->setRange(0, 255);
        label->setBuddy(spin);
        lay->addWidget(label, i + 1, 0);
        lay->addWidget(slider, i + 1, 1);
        lay->addWidget(spin, i + 1, 2);
        m_wauvSpins[i] = spin;

        connect(slider, &QSlider::valueChanged, spin, &QSpinBox::setValue);
        connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this, slider](int value)
        {
            slider->setValue(value);
            emit colorChanged(this->rgb(), this->wauv());
        });

        const bool available = components & (White << i);
        label->setVisible(available);
        slider->setVisible(available);
        spin->setVisible(available);
    }

    /* Filters and palettes */
    QTabWidget *tabs = new QTabWidget(this);
    tabs->addTab(createFiltersTab(), tr("Filters"));
    tabs->addTab(createPalettesTab(), tr("Palettes"));
    tabs->setMinimumSize(240, 320);
    lay->addWidget(tabs, 0, 3, 5, 1);
    lay->setColumnStretch(1, 1);
    lay->setColumnStretch(3, 1);
    lay->setRowStretch(4, 1);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    lay->addWidget(buttons, 5, 0, 1, 4);

    setColor(rgb, wauv);
}

QColor ColorToolDialog::rgb() const
{
    return m_picker->currentColor();
}

QColor ColorToolDialog::wauv() const
{
    return QColor(m_wauvSpins[0]->value(), m_wauvSpins[1]->value(), m_wauvSpins[2]->value());
}

void ColorToolDialog::setColor(const QColor &rgb, const QColor &wauv)
{
    // Filters can define only some of the values: the missing ones are off
    const QColor base = rgb.isValid() ? rgb : QColor(Qt::black);
    const int values[] = { wauv.isValid() ? wauv.red() : 0,
                           wauv.isValid() ? wauv.green() : 0,
                           wauv.isValid() ? wauv.blue() : 0 };
    {
        // a single notification when everything is set
        const QSignalBlocker blocker(this);
        m_picker->setCurrentColor(base);
        for (int i = 0; i < 3; i++)
            m_wauvSpins[i]->setValue(values[i]);
    }

    emit colorChanged(this->rgb(), this->wauv());
}

void ColorToolDialog::addColorItem(QListWidget *list, const Filter &color, quint32 id)
{
    QPixmap pixmap(32, 20);
    pixmap.fill(color.rgb.isValid() ? color.rgb : QColor(Qt::black));

    QListWidgetItem *item = new QListWidgetItem(QIcon(pixmap), color.name, list);
    item->setData(RGB_ROLE, color.rgb);
    item->setData(WAUV_ROLE, color.wauv);
    item->setData(ID_ROLE, id);
}

/****************************************************************************
 * Filters
 ****************************************************************************/

QWidget *ColorToolDialog::createFiltersTab()
{
    QWidget *tab = new QWidget(this);
    QVBoxLayout *lay = new QVBoxLayout(tab);

    m_filterFileCombo = new QComboBox(tab);
    m_filterFileCombo->setAccessibleName(tr("Filters collection"));
    lay->addWidget(m_filterFileCombo);

    m_searchEdit = new QLineEdit(tab);
    m_searchEdit->setPlaceholderText(tr("Search a filter"));
    m_searchEdit->setClearButtonEnabled(true);
    lay->addWidget(m_searchEdit);

    m_filterList = new QListWidget(tab);
    m_filterList->setAccessibleName(tr("Filters"));
    m_filterList->setIconSize(QSize(32, 20));
    m_filterList->setUniformItemSizes(true);
    lay->addWidget(m_filterList);

    const QDir dirs[] =
    {
        QLCFile::systemDirectory(QString(COLORFILTERSDIR), QString(KExtColorFilters)),
        QLCFile::userDirectory(QString(USERCOLORFILTERSDIR), QString(COLORFILTERSDIR),
                               QStringList() << QString("*%1").arg(KExtColorFilters))
    };
    for (const QDir &dir : dirs)
    {
        const QFileInfoList files = dir.entryInfoList(QStringList() << QString("*%1").arg(KExtColorFilters),
                                                      QDir::Files, QDir::Name);
        for (const QFileInfo &file : files)
        {
            QString name;
            if (loadFilters(file.absoluteFilePath(), name).isEmpty() == false)
                m_filterFileCombo->addItem(name, file.absoluteFilePath());
        }
    }

    auto apply = [this](QListWidgetItem *item)
    {
        setColor(item->data(RGB_ROLE).value<QColor>(), item->data(WAUV_ROLE).value<QColor>());
    };
    connect(m_filterList, &QListWidget::itemClicked, this, apply);
    connect(m_filterList, &QListWidget::itemActivated, this, apply);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &ColorToolDialog::slotSearch);
    connect(m_filterFileCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ColorToolDialog::slotFilterFileChanged);

    slotFilterFileChanged();

    return tab;
}

QList<ColorToolDialog::Filter> ColorToolDialog::loadFilters(const QString &fileName, QString &name)
{
    QList<Filter> list;
    name = QFileInfo(fileName).completeBaseName();

    QFile file(fileName);
    if (file.open(QIODevice::ReadOnly) == false)
    {
        qWarning() << Q_FUNC_INFO << "Unable to read" << fileName;
        return list;
    }

    QXmlStreamReader doc(&file);
    if (doc.readNextStartElement() == false || doc.name() != QLatin1String("ColorFilters"))
        return list;

    while (doc.readNextStartElement())
    {
        if (doc.name() == QLatin1String("Name"))
        {
            name = doc.readElementText();
            continue;
        }
        if (doc.name() == QLatin1String("Color"))
        {
            const QXmlStreamAttributes attrs = doc.attributes();
            Filter filter;
            filter.name = attrs.value("Name").toString();
            filter.rgb = QColor(attrs.value("RGB").toString());
            filter.wauv = QColor(attrs.value("WAUV").toString());
            if (filter.name.isEmpty() == false && (filter.rgb.isValid() || filter.wauv.isValid()))
                list << filter;
        }
        doc.skipCurrentElement();
    }
    if (doc.hasError())
        qWarning() << Q_FUNC_INFO << fileName << doc.errorString();

    return list;
}

void ColorToolDialog::slotFilterFileChanged()
{
    m_filterList->clear();

    QString name;
    const QString fileName = m_filterFileCombo->currentData().toString();
    if (fileName.isEmpty() == false)
    {
        const QList<Filter> filters = loadFilters(fileName, name);
        for (const Filter &filter : filters)
            addColorItem(m_filterList, filter);
    }

    slotSearch(m_searchEdit->text());
}

void ColorToolDialog::slotSearch(const QString &text)
{
    for (int i = 0; i < m_filterList->count(); i++)
    {
        QListWidgetItem *item = m_filterList->item(i);
        item->setHidden(item->text().contains(text.trimmed(), Qt::CaseInsensitive) == false);
    }
}

/****************************************************************************
 * Palettes
 ****************************************************************************/

QWidget *ColorToolDialog::createPalettesTab()
{
    QWidget *tab = new QWidget(this);
    QVBoxLayout *lay = new QVBoxLayout(tab);

    m_paletteList = new QListWidget(tab);
    m_paletteList->setAccessibleName(tr("Palettes"));
    m_paletteList->setIconSize(QSize(32, 20));
    lay->addWidget(m_paletteList);

    QPushButton *addButton = new QPushButton(tr("Save the current color..."), tab);
    lay->addWidget(addButton);
    m_deletePaletteButton = new QPushButton(tr("Delete"), tab);
    lay->addWidget(m_deletePaletteButton);

    // OK is the only button to trigger with the ENTER key
    addButton->setAutoDefault(false);
    m_deletePaletteButton->setAutoDefault(false);

    auto apply = [this](QListWidgetItem *item)
    {
        setColor(item->data(RGB_ROLE).value<QColor>(), item->data(WAUV_ROLE).value<QColor>());
    };
    connect(m_paletteList, &QListWidget::itemClicked, this, apply);
    connect(m_paletteList, &QListWidget::itemActivated, this, apply);
    connect(m_paletteList, &QListWidget::itemSelectionChanged, this, [this]()
    {
        m_deletePaletteButton->setEnabled(m_paletteList->selectedItems().isEmpty() == false);
    });
    connect(addButton, &QPushButton::clicked, this, &ColorToolDialog::slotAddPalette);
    connect(m_deletePaletteButton, &QPushButton::clicked, this, &ColorToolDialog::slotDeletePalette);

    updatePalettes();

    return tab;
}

void ColorToolDialog::updatePalettes()
{
    m_paletteList->clear();
    const QList<QLCPalette*> palettes = m_doc->palettes();
    for (const QLCPalette *palette : palettes)
    {
        if (palette->type() == QLCPalette::Color)
            addColorItem(m_paletteList, { palette->name(), palette->rgbValue(), palette->wauvValue() },
                         palette->id());
    }
    m_deletePaletteButton->setEnabled(false);
}

void ColorToolDialog::addPalette(const QString &name)
{
    QLCPalette *palette = new QLCPalette(QLCPalette::Color, m_doc);
    palette->setName(name);
    palette->setValue(QLCPalette::colorToString(rgb(), wauv()));
    if (m_doc->addPalette(palette) == false)
        delete palette;

    updatePalettes();
}

void ColorToolDialog::slotAddPalette()
{
    const QString name = QInputDialog::getText(this, tr("Save the current color"),
                                               tr("Palette name")).trimmed();
    if (name.isEmpty() == false)
        addPalette(name);
}

void ColorToolDialog::slotDeletePalette()
{
    const QList<QListWidgetItem*> selected = m_paletteList->selectedItems();
    if (selected.isEmpty())
        return;

    const quint32 id = selected.first()->data(ID_ROLE).toUInt();
    QString text = tr("Do you want to delete the palette \"%1\"?").arg(selected.first()->text());

    // projects made with QLC+ 5 can have scenes linked to a palette
    const QList<Function*> scenes = m_doc->functionsByType(Function::SceneType);
    for (const Function *function : scenes)
    {
        const Scene *scene = qobject_cast<const Scene*>(function);
        if (scene != NULL && scene->palettes().contains(id))
        {
            text += "\n" + tr("It is used by the scene \"%1\", which will lose this color.").arg(scene->name());
            break;
        }
    }

    if (QMessageBox::question(this, tr("Delete a palette"), text,
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
    {
        m_doc->deletePalette(id);
        updatePalettes();
    }
}
