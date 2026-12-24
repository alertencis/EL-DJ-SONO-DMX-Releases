/*
  Q Light Controller Plus
  tempowindow.h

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

#ifndef TEMPOWINDOW_H
#define TEMPOWINDOW_H

#include <QElapsedTimer>
#include <QDialog>
#include <QTimer>
#include <QList>

class QTreeWidget;
class QListWidget;
class QProgressBar;
class Collection;
class QPushButton;
class QComboBox;
class QCheckBox;
class QSpinBox;
class Function;
class QLabel;
class Chaser;
class Doc;

/** Tempo of the show, given by the music, by hand or by a MIDI clock.
 *  The auto mode plays three lists together: colours, movements and effects. Each
 *  one is a normal chaser counted in beats, and a collection starts them all, so that
 *  it is saved in the project and can be put on a button of the virtual console */
class TempoWindow final : public QDialog
{
    Q_OBJECT

public:
    TempoWindow(QWidget *parent, Doc *doc);

    /** Tempo of regular taps, given the ms between them. 0 if there are not enough */
    static int tappedBpm(const QList<qint64> &gaps);

    /** Beats of a function that follows the tempo * 1000, otherwise 0 */
    static uint beats(const Function *function);

    /** Make a function follow the tempo. 0 to go back to its speed in seconds */
    static void setBeats(Function *function, uint beats);

    /** Lists of the auto mode, then what is never added to them automatically */
    enum Layer { Colours, Movements, Effects, LayerCount, Lighting = LayerCount, Other };

    /** List of the auto mode that suits a function, from what it really does */
    static Layer layerOf(const Doc *doc, const Function *function);

protected:
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *object, QEvent *event) override;

private slots:
    void slotSourceChanged(int index);
    void slotBpmEdited(int bpm);
    void slotTap();
    void slotBeat();
    void slotRefresh();
    void slotRebuild();

    void slotAudioInputChanged(int index);
    void slotAudioLevel(double *bands, int size, double maxMagnitude, quint32 power);

    void slotFill();
    void slotStartStop();

private:
    QWidget *createAutoTab();
    QWidget *createEffectsTab();

    QWidget *createLayer(Layer layer, const QString &title, const QString &help, uint beats);
    void fillAudioInputs();

    static QString layerName(int layer);

    /** The chaser of a list of the auto mode, or NULL if it doesn't exist yet */
    Chaser *layerChaser(int layer) const;

    /** What starts the lists together, or NULL if it doesn't exist yet */
    Collection *autoMode() const;

    /** Add to the auto mode the functions that suit it. Returns how many for each list */
    QList<int> fill();

    void selectSteps(int layer);
    void addSteps(int layer, const QList<quint32> &ids);
    void removeSteps(int layer);
    void updateOptions(int layer);

    /** Make the auto mode start the lists that are not empty */
    void updateAutoMode();

    /** List of the speeds a function can have, in beats */
    static void fillBeats(QComboBox *combo, const QList<uint> &values);

private:
    Doc *m_doc;
    QTimer m_refreshTimer;
    QTimer m_rebuildTimer;

    QComboBox *m_source;
    QSpinBox *m_bpm;
    QLabel *m_light;
    QLabel *m_status;
    QElapsedTimer m_tapTimer;
    QList<qint64> m_tapGaps;

    QComboBox *m_audioInput;
    QProgressBar *m_audioLevel;

    struct
    {
        QListWidget *steps;
        QComboBox *beats;
        QCheckBox *random;
    } m_layers[LayerCount];
    QPushButton *m_startStop;

    QTreeWidget *m_effects;
};

#endif
