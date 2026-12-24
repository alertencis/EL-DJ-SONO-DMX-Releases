/*
  Q Light Controller Plus
  tempowindow.cpp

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

#include <QSignalBlocker>
#include <QTreeWidget>
#include <QListWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QCheckBox>
#include <QSpinBox>
#include <QLabel>
#include <algorithm>

#include "functionselection.h"
#include "inputoutputmap.h"
#include "tempowindow.h"
#include "mastertimer.h"
#include "chaser.h"
#include "doc.h"

/* A longer pause between two taps begins a new tempo */
#define TAP_PAUSE 2000

TempoWindow::TempoWindow(QWidget *parent, Doc *doc)
    : QDialog(parent)
    , m_doc(doc)
{
    setWindowTitle(tr("Tempo and auto mode"));
    resize(480, 560);

    m_source = new QComboBox(this);
    m_source->addItem(tr("Music (audio input)"), InputOutputMap::Audio);
    m_source->addItem(tr("By hand"), InputOutputMap::Internal);
    m_source->addItem(tr("MIDI clock"), InputOutputMap::Plugin);
    m_source->setAccessibleName(tr("Tempo source"));

    QFont big(font());
    big.setPointSize(big.pointSize() * 2);
    big.setBold(true);

    m_bpm = new QSpinBox(this);
    m_bpm->setFont(big);
    m_bpm->setSuffix(tr(" BPM"));
    m_bpm->setKeyboardTracking(false);
    m_bpm->setAccessibleName(tr("Beats per minute"));

    m_light = new QLabel(this);
    m_light->setFixedSize(28, 28);

    QPushButton *tap = new QPushButton(tr("TAP"), this);
    tap->setFont(big);
    tap->setMinimumSize(110, 56);
    tap->setAutoDefault(false);
    tap->setToolTip(tr("Press in rhythm, at least 3 times. The space bar works too"));

    m_status = new QLabel(this);
    m_status->setWordWrap(true);

    QHBoxLayout *tempo = new QHBoxLayout;
    tempo->addWidget(m_light);
    tempo->addWidget(m_bpm, 1);
    tempo->addWidget(tap);

    QTabWidget *tabs = new QTabWidget(this);
    tabs->addTab(createAutoTab(), tr("Auto mode"));
    tabs->addTab(createEffectsTab(), tr("Effects on the tempo"));

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(m_source);
    layout->addLayout(tempo);
    layout->addWidget(m_status);
    layout->addWidget(tabs, 1);
    tap->setFocus();

    connect(m_source, SIGNAL(activated(int)), this, SLOT(slotSourceChanged(int)));
    connect(m_bpm, SIGNAL(valueChanged(int)), this, SLOT(slotBpmEdited(int)));
    /* When the button goes down, not up: it is the precise moment of the beat */
    connect(tap, SIGNAL(pressed()), this, SLOT(slotTap()));
    connect(m_doc->inputOutputMap(), SIGNAL(beat()), this, SLOT(slotBeat()));

    m_refreshTimer.setInterval(200);
    connect(&m_refreshTimer, SIGNAL(timeout()), this, SLOT(slotRefresh()));

    /* Wait for the end of the changes: a project loads all its functions at once */
    m_rebuildTimer.setSingleShot(true);
    connect(&m_rebuildTimer, SIGNAL(timeout()), this, SLOT(slotRebuild()));
    connect(m_doc, SIGNAL(functionAdded(quint32)), &m_rebuildTimer, SLOT(start()));
    connect(m_doc, SIGNAL(functionRemoved(quint32)), &m_rebuildTimer, SLOT(start()));
    connect(m_doc, SIGNAL(functionNameChanged(quint32)), &m_rebuildTimer, SLOT(start()));
}

void TempoWindow::fillBeats(QComboBox *combo, const QList<uint> &values)
{
    foreach (uint value, values)
        combo->addItem(value == 500 ? tr("Half a beat") : tr("%n beat(s)", "", value / 1000), value);
}

QWidget *TempoWindow::createAutoTab()
{
    QWidget *tab = new QWidget(this);

    QLabel *help = new QLabel(tr("The scenes and effects of this list follow one another with the tempo."), tab);
    help->setWordWrap(true);

    m_steps = new QListWidget(tab);
    m_steps->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_steps->setAccessibleName(tr("Scenes and effects of the auto mode"));

    QPushButton *add = new QPushButton(QIcon(":/edit_add.png"), tr("Add..."), tab);
    QPushButton *remove = new QPushButton(QIcon(":/edit_remove.png"), tr("Remove"), tab);

    m_autoBeats = new QComboBox(tab);
    fillBeats(m_autoBeats, QList<uint>() << 1000 << 2000 << 4000 << 8000 << 16000 << 32000 << 64000);
    m_autoBeats->setCurrentIndex(m_autoBeats->findData(16000));
    QLabel *beatsLabel = new QLabel(tr("Change every"), tab);
    beatsLabel->setBuddy(m_autoBeats);
    m_random = new QCheckBox(tr("Random order"), tab);

    m_startStop = new QPushButton(tab);
    m_startStop->setMinimumHeight(44);
    foreach (QPushButton *button, QList<QPushButton*>() << add << remove << m_startStop)
        button->setAutoDefault(false);

    QHBoxLayout *tools = new QHBoxLayout;
    tools->addWidget(add);
    tools->addWidget(remove);
    tools->addStretch();
    QHBoxLayout *options = new QHBoxLayout;
    options->addWidget(beatsLabel);
    options->addWidget(m_autoBeats);
    options->addStretch();
    options->addWidget(m_random);

    QVBoxLayout *layout = new QVBoxLayout(tab);
    layout->addWidget(help);
    layout->addWidget(m_steps, 1);
    layout->addLayout(tools);
    layout->addLayout(options);
    layout->addWidget(m_startStop);

    connect(add, SIGNAL(clicked()), this, SLOT(slotAddSteps()));
    connect(remove, SIGNAL(clicked()), this, SLOT(slotRemoveSteps()));
    connect(m_autoBeats, SIGNAL(activated(int)), this, SLOT(slotAutoOptionsChanged()));
    connect(m_random, SIGNAL(clicked()), this, SLOT(slotAutoOptionsChanged()));
    connect(m_startStop, SIGNAL(clicked()), this, SLOT(slotStartStop()));
    return tab;
}

QWidget *TempoWindow::createEffectsTab()
{
    QWidget *tab = new QWidget(this);

    QLabel *help = new QLabel(tr("Choose the speed of an effect in beats: one turn for a movement, one step for a "
                                 "chaser or a matrix. It then follows every change of tempo."), tab);
    help->setWordWrap(true);

    m_effects = new QTreeWidget(tab);
    m_effects->setRootIsDecorated(false);
    m_effects->setHeaderLabels(QStringList() << tr("Effect") << tr("Speed"));
    m_effects->header()->setStretchLastSection(false);
    m_effects->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_effects->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    QVBoxLayout *layout = new QVBoxLayout(tab);
    layout->addWidget(help);
    layout->addWidget(m_effects, 1);
    return tab;
}

/*****************************************************************************
 * Tempo
 *****************************************************************************/

int TempoWindow::tappedBpm(const QList<qint64> &gaps)
{
    if (gaps.count() < 2)
        return 0;

    qint64 total = 0;
    foreach (qint64 gap, gaps)
        total += gap;
    return total > 0 ? qRound(60000.0 * gaps.count() / total) : 0;
}

void TempoWindow::slotSourceChanged(int index)
{
    m_doc->inputOutputMap()->setBeatGeneratorType(
        InputOutputMap::BeatGeneratorType(m_source->itemData(index).toInt()));
    m_doc->setModified();
    slotRefresh();
}

void TempoWindow::slotBpmEdited(int bpm)
{
    if (m_doc->inputOutputMap()->beatGeneratorType() == InputOutputMap::Internal)
        m_doc->inputOutputMap()->setBpmNumber(bpm);
}

void TempoWindow::slotTap()
{
    const qint64 gap = m_tapTimer.isValid() ? m_tapTimer.elapsed() : TAP_PAUSE;
    m_tapTimer.start();

    /* Another rhythm: forget the previous one */
    if (gap >= TAP_PAUSE || (m_tapGaps.isEmpty() == false && qAbs(gap - m_tapGaps.last()) > m_tapGaps.last() * 0.4))
        m_tapGaps.clear();
    if (gap < TAP_PAUSE)
        m_tapGaps.append(gap);
    if (m_tapGaps.count() > 8)
        m_tapGaps.removeFirst();

    const int bpm = tappedBpm(m_tapGaps);
    if (bpm < 30 || bpm > 300)
        return;

    InputOutputMap *map = m_doc->inputOutputMap();
    map->setBeatGeneratorType(InputOutputMap::Internal);
    map->setBpmNumber(bpm);
    m_doc->masterTimer()->syncBeat(0);
    slotRefresh();
}

void TempoWindow::slotBeat()
{
    if (isVisible() == false)
        return;

    m_light->setStyleSheet("background: #f59e0b; border-radius: 14px;");
    QTimer::singleShot(100, m_light, [this]() {
        m_light->setStyleSheet("background: #6b7280; border-radius: 14px;");
    });
}

void TempoWindow::slotRefresh()
{
    if (isVisible() == false)
    {
        m_refreshTimer.stop();
        return;
    }

    InputOutputMap *map = m_doc->inputOutputMap();
    /* Projects made without this window have no tempo */
    if (map->beatGeneratorType() == InputOutputMap::Disabled)
        map->setBeatGeneratorType(InputOutputMap::Internal);

    const InputOutputMap::BeatGeneratorType type = map->beatGeneratorType();
    const int bpm = map->bpmNumber();
    m_source->setCurrentIndex(m_source->findData(type));

    /* Do not disturb the user who is typing */
    if (type != InputOutputMap::Internal || m_bpm->hasFocus() == false)
    {
        QSignalBlocker blocker(m_bpm);
        m_bpm->setRange(type == InputOutputMap::Internal ? 30 : 0, 300);
        m_bpm->setSpecialValueText(type == InputOutputMap::Internal ? QString() : QString("..."));
        m_bpm->setValue(bpm);
        m_bpm->setEnabled(type == InputOutputMap::Internal);
    }

    if (type == InputOutputMap::Internal)
        m_status->setText(tr("Tap the rhythm or type a number."));
    else if (bpm > 0)
        m_status->setText(tr("The lights follow this tempo."));
    else if (type == InputOutputMap::Audio)
        m_status->setText(tr("Listening. Nothing after 10 seconds? Check the audio input in the Inputs/Outputs tab, "
                             "Audio."));
    else
        m_status->setText(tr("Waiting for the clock. The MIDI input must be selected in the Inputs/Outputs tab."));

    const Chaser *chaser = autoChaser();
    m_startStop->setText(chaser != NULL && chaser->isRunning() ? tr("Stop the auto mode") : tr("Start the auto mode"));
}

/*****************************************************************************
 * Auto mode
 *****************************************************************************/

Chaser *TempoWindow::autoChaser() const
{
    /* shortcut: found by its name, store its ID in the project if users rename it */
    foreach (Function *function, m_doc->functionsByType(Function::ChaserType))
    {
        if (function->name() == tr("Auto mode"))
            return qobject_cast<Chaser*>(function);
    }
    return NULL;
}

void TempoWindow::slotAddSteps()
{
    Chaser *chaser = autoChaser();

    /* Neither the auto mode itself nor what starts it: it would never end */
    QList<quint32> disabled;
    foreach (Function *function, m_doc->functions())
    {
        if (chaser != NULL && (function == chaser || function->contains(chaser->id())))
            disabled << function->id();
    }

    FunctionSelection dialog(this, m_doc);
    dialog.setMultiSelection(true);
    dialog.setFilter(Function::SceneType | Function::ChaserType | Function::EFXType |
                     Function::CollectionType | Function::RGBMatrixType);
    dialog.setDisabledFunctions(disabled);
    if (dialog.exec() != QDialog::Accepted || dialog.selection().isEmpty())
        return;

    if (chaser == NULL)
    {
        chaser = new Chaser(m_doc);
        chaser->setName(tr("Auto mode"));
        if (m_doc->addFunction(chaser) == false)
        {
            delete chaser;
            return;
        }
        setBeats(chaser, m_autoBeats->currentData().toUInt());
        chaser->setRunOrder(m_random->isChecked() ? Function::Random : Function::Loop);
    }
    foreach (quint32 id, dialog.selection())
        chaser->addStep(ChaserStep(id));
    slotRebuild();
}

void TempoWindow::slotRemoveSteps()
{
    Chaser *chaser = autoChaser();
    if (chaser == NULL)
        return;

    QList<int> rows;
    foreach (const QModelIndex &index, m_steps->selectionModel()->selectedRows())
        rows << index.row();
    std::sort(rows.begin(), rows.end(), std::greater<int>());
    foreach (int row, rows)
        chaser->removeStep(row);
    slotRebuild();
}

void TempoWindow::slotAutoOptionsChanged()
{
    Chaser *chaser = autoChaser();
    if (chaser == NULL)
        return;

    setBeats(chaser, m_autoBeats->currentData().toUInt());
    chaser->setRunOrder(m_random->isChecked() ? Function::Random : Function::Loop);
}

void TempoWindow::slotStartStop()
{
    Chaser *chaser = autoChaser();
    if (chaser == NULL || chaser->stepsCount() == 0)
    {
        slotAddSteps();
        chaser = autoChaser();
        if (chaser == NULL || chaser->stepsCount() == 0)
            return;
    }

    if (chaser->isRunning())
        chaser->stop(FunctionParent::master());
    else
        chaser->start(m_doc->masterTimer(), FunctionParent::master());
}

/*****************************************************************************
 * Effects
 *****************************************************************************/

uint TempoWindow::beats(const Function *function)
{
    if (function->tempoType() != Function::Beats)
        return 0;

    /* The turn of an EFX comes after its fade in */
    return function->type() == Function::EFXType
           ? Function::speedSubtract(function->duration(), function->fadeInSpeed()) : function->duration();
}

void TempoWindow::setBeats(Function *function, uint beats)
{
    if (beats == 0)
    {
        function->setTempoType(Function::Time);
        return;
    }

    if (function->tempoType() != Function::Beats)
    {
        /* Never 0, even for a moment: the function may be running */
        function->setDuration(Function::beatsToTime(beats, function->doc()->masterTimer()->beatTimeDuration()));
        function->setTempoType(Function::Beats);
    }
    function->setDuration(function->type() == Function::EFXType
                          ? Function::speedAdd(beats, function->fadeInSpeed()) : beats);
}

void TempoWindow::slotRebuild()
{
    if (isVisible() == false)
        return;

    const Chaser *chaser = autoChaser();
    m_steps->clear();
    if (chaser != NULL)
    {
        foreach (const ChaserStep &step, chaser->steps())
        {
            const Function *function = m_doc->function(step.fid);
            /* One row per step, always: the rows are used to remove the steps */
            m_steps->addItem(function == NULL ? new QListWidgetItem(tr("Deleted function"))
                                              : new QListWidgetItem(function->getIcon(), function->name()));
        }
        const int index = m_autoBeats->findData(beats(chaser));
        if (index >= 0)
            m_autoBeats->setCurrentIndex(index);
        m_random->setChecked(chaser->runOrder() == Function::Random);
    }

    m_effects->clear();
    foreach (Function *function, m_doc->functions())
    {
        if (function == chaser || function->isVisible() == false)
            continue;

        /* A chaser with a different time for each step has no single speed */
        const Chaser *other = function->type() == Function::ChaserType ? qobject_cast<Chaser*>(function) : NULL;
        if (function->type() != Function::EFXType && function->type() != Function::RGBMatrixType &&
            (other == NULL || other->durationMode() == Chaser::PerStep))
            continue;

        QTreeWidgetItem *item = new QTreeWidgetItem(m_effects);
        item->setIcon(0, function->getIcon());
        item->setText(0, function->name());

        QComboBox *combo = new QComboBox;
        combo->setAccessibleName(function->name());
        /* The wheel is for the list, not for a speed changed by accident */
        combo->setFocusPolicy(Qt::StrongFocus);
        combo->installEventFilter(this);
        combo->addItem(tr("In seconds"), 0);
        fillBeats(combo, QList<uint>() << 500 << 1000 << 2000 << 4000 << 8000 << 16000 << 32000);
        const uint current = beats(function);
        if (combo->findData(current) < 0)
            combo->addItem(tr("%1 beats").arg(current / 1000.0), current);
        combo->setCurrentIndex(combo->findData(current));

        const quint32 id = function->id();
        connect(combo, QOverload<int>::of(&QComboBox::activated), this, [this, combo, id]() {
            if (Function *changed = m_doc->function(id))
                setBeats(changed, combo->currentData().toUInt());
        });
        m_effects->setItemWidget(item, 1, combo);
    }
    m_effects->sortItems(0, Qt::AscendingOrder);
    slotRefresh();
}

bool TempoWindow::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Wheel)
    {
        event->ignore();
        return true;
    }
    return QDialog::eventFilter(object, event);
}

void TempoWindow::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    slotRebuild();
    m_refreshTimer.start();
}
