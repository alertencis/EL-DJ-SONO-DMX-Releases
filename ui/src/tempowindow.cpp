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
#include <QMessageBox>
#include <QProgressBar>
#include <QTreeWidget>
#include <QListWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QCheckBox>
#include <QGroupBox>
#include <QSettings>
#include <QSpinBox>
#include <QLabel>
#include <algorithm>

#include "functionselection.h"
#include "audioplugincache.h"
#include "inputoutputmap.h"
#include "audiocapture.h"
#include "qlccapability.h"
#include "qlcchannel.h"
#include "collection.h"
#include "tempowindow.h"
#include "mastertimer.h"
#include "chaser.h"
#include "scene.h"
#include "doc.h"

/* A longer pause between two taps begins a new tempo */
#define TAP_PAUSE 2000

TempoWindow::TempoWindow(QWidget *parent, Doc *doc)
    : QDialog(parent)
    , m_doc(doc)
{
    setWindowTitle(tr("Tempo and auto mode"));
    resize(800, 640);

    m_source = new QComboBox(this);
    m_source->addItem(tr("Music (audio input)"), InputOutputMap::Audio);
    m_source->addItem(tr("By hand"), InputOutputMap::Internal);
    m_source->addItem(tr("MIDI clock"), InputOutputMap::Plugin);
    m_source->setAccessibleName(tr("Tempo source"));

    m_audioInput = new QComboBox(this);
    m_audioInput->setAccessibleName(tr("Audio input"));
    m_audioInput->setToolTip(tr("Sound card that receives the music. One plugged in after the start appears at the next start"));
    m_audioLevel = new QProgressBar(this);
    m_audioLevel->setRange(0, 100);
    m_audioLevel->setTextVisible(false);
    m_audioLevel->setFixedSize(120, 14);
    m_audioLevel->setStyleSheet("QProgressBar { background: #6b7280; border: 0; } "
                                "QProgressBar::chunk { background: #22c55e; }");
    m_audioLevel->setAccessibleName(tr("Sound level"));
    m_audioLevel->setToolTip(tr("Moves with the music when the right input is chosen"));
    QHBoxLayout *source = new QHBoxLayout;
    source->addWidget(m_source, 1);
    source->addWidget(m_audioInput, 1);
    source->addWidget(m_audioLevel);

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
    layout->addLayout(source);
    layout->addLayout(tempo);
    layout->addWidget(m_status);
    layout->addWidget(tabs, 1);
    tap->setFocus();

    connect(m_source, SIGNAL(activated(int)), this, SLOT(slotSourceChanged(int)));
    connect(m_audioInput, SIGNAL(activated(int)), this, SLOT(slotAudioInputChanged(int)));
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

QWidget *TempoWindow::createLayer(Layer layer, const QString &title, const QString &help, uint beats)
{
    QGroupBox *box = new QGroupBox(title, this);

    QLabel *helpLabel = new QLabel(help, box);
    helpLabel->setWordWrap(true);

    QListWidget *steps = new QListWidget(box);
    steps->setSelectionMode(QAbstractItemView::ExtendedSelection);
    steps->setAccessibleName(title);

    QPushButton *add = new QPushButton(QIcon(":/edit_add.png"), tr("Add..."), box);
    QPushButton *remove = new QPushButton(QIcon(":/edit_remove.png"), tr("Remove"), box);
    add->setAutoDefault(false);
    remove->setAutoDefault(false);

    QComboBox *beatsCombo = new QComboBox(box);
    fillBeats(beatsCombo, QList<uint>() << 1000 << 2000 << 4000 << 8000 << 16000 << 32000 << 64000);
    beatsCombo->setCurrentIndex(beatsCombo->findData(beats));
    QLabel *beatsLabel = new QLabel(tr("Change every"), box);
    beatsLabel->setBuddy(beatsCombo);
    QCheckBox *random = new QCheckBox(tr("Random order"), box);
    random->setChecked(true);

    QHBoxLayout *tools = new QHBoxLayout;
    tools->addWidget(add);
    tools->addWidget(remove);
    QHBoxLayout *options = new QHBoxLayout;
    options->addWidget(beatsLabel);
    options->addWidget(beatsCombo, 1);

    QVBoxLayout *layout = new QVBoxLayout(box);
    layout->addWidget(helpLabel);
    layout->addWidget(steps, 1);
    layout->addLayout(tools);
    layout->addLayout(options);
    layout->addWidget(random);

    m_layers[layer].steps = steps;
    m_layers[layer].beats = beatsCombo;
    m_layers[layer].random = random;
    connect(add, &QPushButton::clicked, this, [this, layer]() { selectSteps(layer); });
    connect(remove, &QPushButton::clicked, this, [this, layer]() { removeSteps(layer); });
    connect(beatsCombo, QOverload<int>::of(&QComboBox::activated), this, [this, layer]() { updateOptions(layer); });
    connect(random, &QCheckBox::clicked, this, [this, layer]() { updateOptions(layer); });
    return box;
}

QWidget *TempoWindow::createAutoTab()
{
    QWidget *tab = new QWidget(this);

    QLabel *help = new QLabel(tr("<b>1.</b> Choose the tempo above. <b>2.</b> Fill the three lists. <b>3.</b> Start.<br>"
                                 "One colour, one movement and one effect play together, and each list goes to its next "
                                 "line at its own pace. The line being played is in bold."), tab);
    help->setWordWrap(true);

    QPushButton *fillButton = new QPushButton(tr("Fill with my functions"), tab);
    fillButton->setToolTip(tr("Sorts the scenes, movements, matrices and chasers of the project into the three lists"));
    m_startStop = new QPushButton(tab);
    m_startStop->setMinimumHeight(44);
    fillButton->setMinimumHeight(44);
    foreach (QPushButton *button, QList<QPushButton*>() << fillButton << m_startStop)
        button->setAutoDefault(false);

    QHBoxLayout *layers = new QHBoxLayout;
    layers->addWidget(createLayer(Colours, tr("Colours"), tr("Scenes that only change the colour"), 8000), 1);
    layers->addWidget(createLayer(Movements, tr("Movements"), tr("EFX and scenes that place the fixtures"), 32000), 1);
    layers->addWidget(createLayer(Effects, tr("Effects and lighting"),
                                  tr("Matrices, chasers, or a scene that turns the light on"), 16000), 1);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(fillButton);
    buttons->addWidget(m_startStop, 1);

    QVBoxLayout *layout = new QVBoxLayout(tab);
    layout->addWidget(help);
    layout->addLayout(layers, 1);
    layout->addLayout(buttons);

    connect(fillButton, SIGNAL(clicked()), this, SLOT(slotFill()));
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

void TempoWindow::fillAudioInputs()
{
    m_audioInput->clear();
    m_audioInput->addItem(tr("Default input of the computer"), QString());
    foreach (const AudioDeviceInfo &info, m_doc->audioPluginCache()->audioDevicesList())
    {
        if (info.capabilities & AUDIO_CAP_INPUT)
            m_audioInput->addItem(info.deviceName, info.privateName);
    }
    /* The default one is used too when the chosen one is unplugged */
    const QString current = QSettings().value(SETTINGS_AUDIO_INPUT_DEVICE).toString();
    m_audioInput->setCurrentIndex(qMax(0, m_audioInput->findData(current)));
}

void TempoWindow::slotAudioInputChanged(int index)
{
    /* The same setting as the Audio tab of the inputs and outputs */
    QSettings settings;
    const QString name = m_audioInput->itemData(index).toString();
    if (name.isEmpty())
        settings.remove(SETTINGS_AUDIO_INPUT_DEVICE);
    else
        settings.setValue(SETTINGS_AUDIO_INPUT_DEVICE, name);
    m_audioLevel->setValue(0);
    m_doc->destroyAudioCapture();
    slotRefresh();
}

void TempoWindow::slotAudioLevel(double *bands, int size, double maxMagnitude, quint32 power)
{
    Q_UNUSED(bands);
    Q_UNUSED(size);
    Q_UNUSED(maxMagnitude);
    m_audioLevel->setValue(qMin(100, int(power * 100 / 0x7FFF)));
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
    m_audioInput->setVisible(type == InputOutputMap::Audio);
    m_audioLevel->setVisible(type == InputOutputMap::Audio);
    if (type == InputOutputMap::Audio)
    {
        connect(m_doc->audioInputCapture().data(), SIGNAL(dataProcessed(double*,int,double,quint32)),
                this, SLOT(slotAudioLevel(double*,int,double,quint32)), Qt::UniqueConnection);
    }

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
        m_status->setText(tr("Listening. If the level next to the audio input doesn't move, choose another input."));
    else
        m_status->setText(tr("Waiting for the clock. The MIDI input must be selected in the Inputs/Outputs tab."));

    const Collection *mode = autoMode();
    m_startStop->setText(mode != NULL && mode->isRunning() ? tr("Stop the auto mode") : tr("Start the auto mode"));

    for (const auto &layer : m_layers)
    {
        const Chaser *chaser = layerChaser(int(&layer - m_layers));
        const int current = chaser != NULL && chaser->isRunning() ? chaser->currentStepIndex() : -1;
        for (int i = 0; i < layer.steps->count(); i++)
        {
            QFont font = layer.steps->item(i)->font();
            if (font.bold() == (i == current))
                continue;
            font.setBold(i == current);
            layer.steps->item(i)->setFont(font);
        }
    }
}

/*****************************************************************************
 * Auto mode
 *****************************************************************************/

QString TempoWindow::layerName(int layer)
{
    return layer == Colours ? tr("Auto mode - colours") : layer == Movements ? tr("Auto mode - movements")
                                                                             : tr("Auto mode - effects");
}

Chaser *TempoWindow::layerChaser(int layer) const
{
    /* shortcut: found by its name, store its ID in the project if users rename it */
    Chaser *old = NULL;
    foreach (Function *function, m_doc->functionsByType(Function::ChaserType))
    {
        if (function->name() == layerName(layer))
            return qobject_cast<Chaser*>(function);
        /* The auto mode was a single chaser before */
        if (layer == Effects && function->name() == tr("Auto mode"))
            old = qobject_cast<Chaser*>(function);
    }
    return old;
}

Collection *TempoWindow::autoMode() const
{
    foreach (Function *function, m_doc->functionsByType(Function::CollectionType))
    {
        if (function->name() == tr("Auto mode"))
            return qobject_cast<Collection*>(function);
    }
    return NULL;
}

TempoWindow::Layer TempoWindow::layerOf(const Doc *doc, const Function *function)
{
    if (function->type() == Function::EFXType)
        return Movements;
    if (function->type() == Function::RGBMatrixType)
        return Effects;

    if (function->type() == Function::ChaserType)
    {
        /* Those of colours and movements would only repeat the other lists */
        const QList<ChaserStep> steps = qobject_cast<const Chaser*>(function)->steps();
        foreach (const ChaserStep &step, steps)
        {
            const Function *child = doc->function(step.fid);
            if (child == NULL || child->type() != Function::SceneType || layerOf(doc, child) != Lighting)
                return Other;
        }
        return steps.isEmpty() ? Other : Effects;
    }
    if (function->type() != Function::SceneType)
        return Other;

    int colours = 0, positions = 0, dimmers = 0;
    foreach (const SceneValue &value, qobject_cast<const Scene*>(function)->values())
    {
        const Fixture *fixture = doc->fixture(value.fxi);
        const QLCChannel *channel = fixture == NULL ? NULL : fixture->channel(value.channel);
        if (channel == NULL || value.value == 0)
            continue;

        if (channel->group() == QLCChannel::Pan || channel->group() == QLCChannel::Tilt)
            positions++;
        else if (channel->group() == QLCChannel::Colour || channel->colour() != QLCChannel::NoColour)
            colours++;
        else if (channel->group() == QLCChannel::Intensity)
            dimmers++;
        else if (channel->group() == QLCChannel::Shutter)
        {
            /* A strobe during the whole evening would tire everybody */
            const QLCCapability *capability = channel->searchCapability(value.value);
            if (channel->capabilities().count() < 2
                || (capability != NULL && capability->name().contains("strob", Qt::CaseInsensitive)))
                return Other;
        }
    }
    /* A few forgotten channels don't change what a scene is for */
    if (colours > 3 * positions)
        return Colours;
    if (positions > 3 * colours)
        return Movements;
    return dimmers > 0 && colours == 0 ? Lighting : Other;
}

void TempoWindow::selectSteps(int layer)
{
    /* Neither the auto mode itself nor what starts it: it would never end */
    QList<quint32> own, disabled;
    for (int i = 0; i < LayerCount; i++)
    {
        if (const Chaser *chaser = layerChaser(i))
            own << chaser->id();
    }
    if (const Collection *mode = autoMode())
        own << mode->id();
    foreach (Function *function, m_doc->functions())
    {
        foreach (quint32 id, own)
        {
            if (function->id() == id || function->contains(id))
                disabled << function->id();
        }
    }

    FunctionSelection dialog(this, m_doc);
    dialog.setMultiSelection(true);
    dialog.setFilter(Function::SceneType | Function::ChaserType | Function::EFXType |
                     Function::CollectionType | Function::RGBMatrixType);
    dialog.setDisabledFunctions(disabled);
    if (dialog.exec() == QDialog::Accepted && dialog.selection().isEmpty() == false)
        addSteps(layer, dialog.selection());
}

void TempoWindow::addSteps(int layer, const QList<quint32> &ids)
{
    Chaser *chaser = layerChaser(layer);
    if (chaser == NULL)
    {
        chaser = new Chaser(m_doc);
        chaser->setName(layerName(layer));
        if (m_doc->addFunction(chaser) == false)
        {
            delete chaser;
            return;
        }
        updateOptions(layer);
    }
    foreach (quint32 id, ids)
        chaser->addStep(ChaserStep(id));
    updateAutoMode();
    slotRebuild();
}

void TempoWindow::removeSteps(int layer)
{
    Chaser *chaser = layerChaser(layer);
    if (chaser == NULL)
        return;

    QList<int> rows;
    foreach (const QModelIndex &index, m_layers[layer].steps->selectionModel()->selectedRows())
        rows << index.row();
    std::sort(rows.begin(), rows.end(), std::greater<int>());
    foreach (int row, rows)
        chaser->removeStep(row);
    updateAutoMode();
    slotRebuild();
}

void TempoWindow::updateOptions(int layer)
{
    Chaser *chaser = layerChaser(layer);
    if (chaser == NULL)
        return;

    setBeats(chaser, m_layers[layer].beats->currentData().toUInt());
    chaser->setRunOrder(m_layers[layer].random->isChecked() ? Function::Random : Function::Loop);
}

void TempoWindow::updateAutoMode()
{
    QList<quint32> wanted;
    for (int i = 0; i < LayerCount; i++)
    {
        const Chaser *chaser = layerChaser(i);
        if (chaser != NULL && chaser->stepsCount() > 0)
            wanted << chaser->id();
    }

    Collection *mode = autoMode();
    if (mode == NULL)
    {
        if (wanted.isEmpty())
            return;
        mode = new Collection(m_doc);
        mode->setName(tr("Auto mode"));
        if (m_doc->addFunction(mode) == false)
        {
            delete mode;
            return;
        }
    }
    if (mode->functions() == wanted)
        return;

    const bool running = mode->isRunning();
    if (running)
        mode->stopAndWait();
    foreach (quint32 id, mode->functions())
        mode->removeFunction(id);
    foreach (quint32 id, wanted)
        mode->addFunction(id);
    if (running && wanted.isEmpty() == false)
        mode->start(m_doc->masterTimer(), FunctionParent::master());
}

QList<int> TempoWindow::fill()
{
    QList<quint32> own;
    QList<quint32> ids[LayerCount];
    for (int i = 0; i < LayerCount; i++)
    {
        const Chaser *chaser = layerChaser(i);
        if (chaser == NULL)
            continue;
        own << chaser->id();
        foreach (const ChaserStep &step, chaser->steps())
            own << step.fid;
    }
    foreach (const Function *function, m_doc->functions())
    {
        const Layer layer = layerOf(m_doc, function);
        if (layer < LayerCount && function->isVisible() && own.contains(function->id()) == false)
            ids[layer] << function->id();
    }

    QList<int> counts;
    for (int i = 0; i < LayerCount; i++)
    {
        counts << ids[i].count();
        if (ids[i].isEmpty() == false)
            addSteps(i, ids[i]);
    }
    return counts;
}

void TempoWindow::slotFill()
{
    const QList<int> added = fill();
    QMessageBox::information(this, tr("Auto mode"),
                             tr("Added: %1 colours, %2 movements, %3 effects.\n\nThe strobes, the blackouts and the scenes "
                                "that do several things at once are left out. Add them yourself if you want them, and "
                                "remove what you don't want.")
                             .arg(added.at(Colours)).arg(added.at(Movements)).arg(added.at(Effects)));
}

void TempoWindow::slotStartStop()
{
    updateAutoMode();
    Collection *mode = autoMode();
    if (mode == NULL || mode->functions().isEmpty())
    {
        slotFill();
        mode = autoMode();
        if (mode == NULL || mode->functions().isEmpty())
            return;
    }

    if (mode->isRunning())
        mode->stop(FunctionParent::master());
    else
        mode->start(m_doc->masterTimer(), FunctionParent::master());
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

    QList<const Function*> own;
    own << autoMode();
    for (int i = 0; i < LayerCount; i++)
    {
        const Chaser *chaser = layerChaser(i);
        own << chaser;
        m_layers[i].steps->clear();
        if (chaser == NULL)
            continue;

        foreach (const ChaserStep &step, chaser->steps())
        {
            const Function *function = m_doc->function(step.fid);
            /* One row per step, always: the rows are used to remove the steps */
            m_layers[i].steps->addItem(function == NULL ? new QListWidgetItem(tr("Deleted function"))
                                                        : new QListWidgetItem(function->getIcon(), function->name()));
        }
        const int index = m_layers[i].beats->findData(beats(chaser));
        if (index >= 0)
            m_layers[i].beats->setCurrentIndex(index);
        m_layers[i].random->setChecked(chaser->runOrder() == Function::Random);
    }

    m_effects->clear();
    foreach (Function *function, m_doc->functions())
    {
        if (own.contains(function) || function->isVisible() == false)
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
    fillAudioInputs();
    slotRebuild();
    m_refreshTimer.start();
}
