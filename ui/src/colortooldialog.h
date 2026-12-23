/*
  Q Light Controller Plus
  colortooldialog.h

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

#ifndef COLORTOOLDIALOG_H
#define COLORTOOLDIALOG_H

#include <QDialog>
#include <QColor>
#include <QList>

class QColorDialog;
class QListWidget;
class QPushButton;
class QComboBox;
class QLineEdit;
class QSpinBox;
class Doc;

/** @addtogroup ui_functions
 * @{
 */

/** Dialog to choose a color by hand, from the color filters or from the
 *  palettes of the project. White, Amber and UV are handled like in
 *  QLCPalette: they are the red, green and blue values of a second color */
class ColorToolDialog final : public QDialog
{
    Q_OBJECT

public:
    enum Component
    {
        RGB = 1 << 0,
        White = 1 << 1,
        Amber = 1 << 2,
        UV = 1 << 3
    };

    /**
     * @param components The components (see above) that can be changed
     * @param rgb The initial RGB color
     * @param wauv The initial White/Amber/UV values
     */
    ColorToolDialog(Doc *doc, int components, const QColor &rgb, const QColor &wauv,
                    QWidget *parent = 0);

    QColor rgb() const;
    QColor wauv() const;

    /** Set all the values at once */
    void setColor(const QColor &rgb, const QColor &wauv);

    struct Filter
    {
        QString name;
        QColor rgb;
        QColor wauv;
    };

    /** Load a file of color filters. $name is set to the name of the collection */
    static QList<Filter> loadFilters(const QString &fileName, QString &name);

    /** Add the current color to the palettes of the project */
    void addPalette(const QString &name);

signals:
    void colorChanged(const QColor &rgb, const QColor &wauv);

private slots:
    void slotFilterFileChanged();
    void slotSearch(const QString &text);
    void slotAddPalette();
    void slotDeletePalette();

private:
    QWidget *createFiltersTab();
    QWidget *createPalettesTab();
    void updatePalettes();
    void addColorItem(QListWidget *list, const Filter &color, quint32 id = 0);

private:
    Doc *m_doc;
    QColorDialog *m_picker;
    QSpinBox *m_wauvSpins[3];

    QComboBox *m_filterFileCombo;
    QLineEdit *m_searchEdit;
    QListWidget *m_filterList;

    QListWidget *m_paletteList;
    QPushButton *m_deletePaletteButton;
};

/** @} */

#endif
