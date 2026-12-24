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
class QPushButton;
class QComboBox;
class QCheckBox;
class QSpinBox;
class Function;
class QLabel;
class Chaser;
class Doc;

/** Tempo of the show, given by the music, by hand or by a MIDI clock.
 *  The auto mode is a normal chaser counted in beats, so that it is saved in
 *  the project and can be put on a button of the virtual console */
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

    void slotAddSteps();
    void slotRemoveSteps();
    void slotAutoOptionsChanged();
    void slotStartStop();

private:
    QWidget *createAutoTab();
    QWidget *createEffectsTab();

    /** The chaser of the auto mode, or NULL if it doesn't exist yet */
    Chaser *autoChaser() const;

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

    QListWidget *m_steps;
    QComboBox *m_autoBeats;
    QCheckBox *m_random;
    QPushButton *m_startStop;

    QTreeWidget *m_effects;
};

#endif
