/*
  Q Light Controller Plus
  efxzonedialog.cpp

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

#include <QRegularExpression>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QSignalBlocker>
#include <QButtonGroup>
#include <QPushButton>
#include <QListWidget>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QCheckBox>
#include <QComboBox>
#include <QSettings>
#include <QPainter>
#include <QSpinBox>
#include <QLabel>
#include <QThread>
#include <QTimer>
#include <cmath>

#include "efxpatterndialog.h"
#include "monitorproperties.h"
#include "qlcfixturemode.h"
#include "efxzonedialog.h"
#include "qlccapability.h"
#include "qlcphysical.h"
#include "inputoutputmap.h"
#include "universe.h"
#include "mastertimer.h"
#include "qlcchannel.h"
#include "monitor.h"
#include "fixture.h"
#include "doc.h"

/* Most moving heads, when the definition doesn't tell */
#define DEFAULT_PAN  540
#define DEFAULT_TILT 270

/* The beam must not pass over the fixture: it would light what is behind */
#define MAX_ELEVATION 85

#define SETTINGS_HUNG   "efxzone/hung"
#define SETTINGS_CABLES "efxzone/cables"

/** How the fixtures share a movement */
enum Spread
{
    Together,
    Alternate, //! one out of two does the opposite
    Cascade,   //! one after the other
    Crossed,   //! one after the other, one out of two turns the other way
    Falling,   //! one after the other, all backwards
    Fan,       //! from one side to the other of the same movement
    Scatter    //! without any order
};

struct ShowMovement
{
    const char *name;
    EFX::Algorithm algorithm;
    Spread spread;
    int width;     //! degrees
    int height;    //! degrees
    int elevation; //! degrees over the horizontal, under it for hung fixtures
    double time;   //! seconds
    int xFrequency = 0;
    int yFrequency = 0;
};

/* Movements commonly found on the lighting consoles */
static const ShowMovement showMovements[] =
{
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Small circle in front"), EFX::Circle, Together, 50, 40, 30, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Circles, one after the other"), EFX::Circle, Cascade, 80, 50, 35, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Lying eight"), EFX::Ballyhoo, Together, 120, 40, 30, 6 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Left and right, together"), EFX::PanSweep, Together, 170, 0, 20, 6 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Scissors: left and right, crossed"), EFX::PanSweep, Alternate, 120, 0, 20, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Left and right, going up and down"), EFX::AudienceSweep, Together, 170, 50, 35, 10 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Up and down, together"), EFX::TiltSweep, Together, 0, 70, 40, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Up and down, alternated"), EFX::TiltSweep, Alternate, 0, 70, 40, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Wave: up and down, one after the other"), EFX::TiltSweep, Cascade, 0, 60, 35, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Fly-out: slow rise, quick return"), EFX::FlyOut, Together, 0, 80, 45, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Can-can: kicks from side to side"), EFX::CanCan, Alternate, 100, 50, 35, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Ballyhoo: beams crossing everywhere"), EFX::Ballyhoo, Crossed, 160, 60, 40, 6 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Fan that opens and closes"), EFX::PanSweep, Fan, 140, 0, 20, 6 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Wave from side to side"), EFX::PanSweep, Cascade, 150, 0, 15, 5 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Skim the audience, in a mess"), EFX::AudienceSweep, Scatter, 150, 20, 5, 10 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Rain on the audience, one after the other"), EFX::FlyOut, Falling, 0, 60, 15, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Swarm: each one on its own"), EFX::Lissajous, Scatter, 140, 60, 25, 14, 3, 4 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Frenzy: fast and messy"), EFX::Lissajous, Scatter, 110, 60, 20, 12, 5, 7 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Whirl: crossed spirals"), EFX::Spiral, Crossed, 110, 60, 30, 8 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Crossed stars"), EFX::Star, Crossed, 120, 60, 30, 6 },
    { QT_TRANSLATE_NOOP("EFXZoneDialog", "Sudden jumps, in a mess"), EFX::SquareTrue, Scatter, 110, 40, 20, 4 }
};

static int spreadOffset(Spread spread, int index, int count)
{
    switch (spread)
    {
        case Alternate: return index % 2 * 180;
        case Cascade:
        case Crossed:
        case Falling: return 360 * index / count;
        case Fan: return count < 2 ? 0 : 180 * index / (count - 1);
        case Scatter: return (index * 137 + index * index * 41) % 360;
        default: return 0;
    }
}

/****************************************************************************
 * Drawing
 ****************************************************************************/

/** The movement as the audience sees it, and the fixtures seen from above */
class FrontView final : public QWidget
{
public:
    FrontView(QWidget *parent)
        : QWidget(parent)
        , hung(false)
        , cables(false)
        , width(0)
        , m_step(0)
    {
        setMinimumSize(380, 380);
        QTimer *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this]() { m_step += 5; update(); });
        timer->start(40);
    }

    /** Beams of the fixtures: x is the angle to the right, y the angle up */
    QVector<QPolygonF> beams;
    bool hung;
    bool cables;
    int width;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const QColor text = palette().color(QPalette::Text);
        QColor line = text;
        line.setAlpha(110);
        const QColor beam(0xf5, 0x9e, 0x0b);

        /* What the audience sees */
        const int bottom = 130;
        const QRectF front = QRectF(rect()).adjusted(1, 1, -1, -bottom);
        painter.setPen(line);
        painter.setBrush(palette().color(QPalette::Base));
        painter.drawRect(front);
        const qreal high = hung ? 50 : 90;
        auto position = [&](const QPointF &angles)
        {
            return QPointF(front.center().x() + angles.x() * front.width() / 220,
                           front.top() + (high - angles.y()) * front.height() / 140);
        };
        painter.setPen(QPen(line, 1, Qt::DashLine));
        painter.drawLine(position(QPointF(-110, 0)), position(QPointF(110, 0)));
        painter.drawLine(QPointF(front.center().x(), front.top()), QPointF(front.center().x(), front.bottom()));
        painter.setPen(text);
        const QRectF words = front.adjusted(6, 4, -6, -4);
        painter.drawText(words, Qt::AlignTop | Qt::AlignLeft, EFXZoneDialog::tr("Seen by the audience"));
        painter.drawText(words, Qt::AlignTop | Qt::AlignHCenter, EFXPatternDialog::positionName(QPointF(0, -1)));
        painter.drawText(words, Qt::AlignBottom | Qt::AlignHCenter, EFXPatternDialog::positionName(QPointF(0, 1)));
        painter.drawText(words, Qt::AlignVCenter | Qt::AlignLeft, EFXPatternDialog::positionName(QPointF(-1, 0)));
        painter.drawText(words, Qt::AlignVCenter | Qt::AlignRight, EFXPatternDialog::positionName(QPointF(1, 0)));
        painter.drawText(QRectF(words.left(), position(QPointF()).y(), words.width(), 18),
                         Qt::AlignRight | Qt::AlignTop, EFXZoneDialog::tr("horizontal"));

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(beam, 3));
        foreach (const QPolygonF &path, beams)
        {
            QPolygonF line;
            foreach (const QPointF &point, path)
                line << position(point);
            painter.drawPolygon(line);
        }
        QFont font = painter.font();
        font.setBold(true);
        painter.setFont(font);
        for (int i = beams.count() - 1; i >= 0; i--)
        {
            const QPointF point = position(beams.at(i).at(m_step % beams.at(i).count()));
            painter.setPen(Qt::black);
            painter.setBrush(Qt::white);
            painter.drawEllipse(point, 10, 10);
            painter.drawText(QRectF(point.x() - 10, point.y() - 10, 20, 20), Qt::AlignCenter, QString::number(i + 1));
        }
        font.setBold(false);
        painter.setFont(font);

        /* Seen from above, with the audience at the bottom */
        const QPointF head(rect().center().x(), height() - bottom + 48);
        const QRectF circle(head.x() - 46, head.y() - 46, 92, 92);
        painter.setPen(line);
        painter.setBrush(palette().color(QPalette::Base));
        painter.drawEllipse(circle);
        QColor zone = beam;
        zone.setAlpha(150);
        painter.setPen(QPen(beam.darker(), 1));
        painter.setBrush(zone);
        const int angle = qMax(2, width);
        painter.drawPie(circle, (270 - angle / 2) * 16, angle * 16);
        painter.setPen(text);
        painter.setBrush(palette().color(QPalette::Button));
        painter.drawRect(QRectF(head.x() - 12, head.y() - 12, 24, 24));
        const QString display = EFXZoneDialog::tr("display"), plugs = EFXZoneDialog::tr("cables");
        painter.drawText(QRectF(head.x() + 50, circle.top(), 150, 18), Qt::AlignLeft, cables ? display : plugs);
        painter.drawText(QRectF(head.x() + 50, circle.bottom() - 18, 150, 18), Qt::AlignLeft, cables ? plugs : display);
        painter.drawText(QRectF(0, circle.top(), head.x() - 50, 18), Qt::AlignRight, EFXZoneDialog::tr("Seen from above"));
        painter.drawText(QRectF(0, circle.bottom() + 6, rect().width(), 20), Qt::AlignCenter, EFXZoneDialog::tr("AUDIENCE"));
    }

private:
    int m_step;
};

/****************************************************************************
 * Dialog
 ****************************************************************************/

EFXZoneDialog::EFXZoneDialog(EFX *efx, Doc *doc, QWidget *parent)
    : QDialog(parent)
    , m_efx(efx)
    , m_doc(doc)
    , m_original(doc)
    , m_light(doc)
    , m_moving(false)
    , m_panRange(DEFAULT_PAN)
    , m_tiltRange(DEFAULT_TILT)
{
    setWindowTitle(tr("Movement facing the audience"));
    m_original.copyFrom(efx);

    /* shortcut: degrees of the first head that tells them, compute them per fixture if an EFX mixes other models */
    bool movingFixtures = false;
    foreach (const EFXFixture *ef, efx->fixtures())
    {
        const Fixture *fxi = doc->fixture(ef->head().fxi);
        if (fxi == NULL || ef->mode() != EFXFixture::PanTilt)
            continue;
        movingFixtures = true;
        if (fxi->fixtureMode() == NULL)
            continue;
        const QLCPhysical physical = fxi->fixtureMode()->physical();
        /* A laser or a scanner has no back */
        if (physical.focusPanMax() < 180 || physical.focusTiltMax() < 180)
            continue;
        m_panRange = physical.focusPanMax();
        m_tiltRange = physical.focusTiltMax();
        break;
    }

    m_list = new QListWidget(this);
    m_list->setAccessibleName(tr("Movements"));
    for (const ShowMovement &movement : showMovements)
        m_list->addItem(tr(movement.name));
    m_list->setMinimumWidth(m_list->sizeHintForColumn(0) + 12);
    m_view = new FrontView(this);

    /* The fixtures */
    QGroupBox *fixtures = new QGroupBox(tr("My fixtures"), this);
    QFormLayout *fixturesForm = new QFormLayout(fixtures);
    m_pose = new QComboBox(fixtures);
    m_pose->addItems(QStringList() << tr("Standing on the floor") << tr("Hung upside down"));
    m_side = new QComboBox(fixtures);
    m_side->addItems(QStringList() << tr("The display") << tr("The cables"));
    m_swapped = new QCheckBox(tr("Left and right are swapped"), fixtures);
    QPushButton *place = new QPushButton(tr("Place them the same way in the 3D view"), fixtures);
    place->setAutoDefault(false);
    fixturesForm->addRow(tr("They are"), m_pose);
    fixturesForm->addRow(tr("On the audience side"), m_side);
    fixturesForm->addRow(m_swapped);
    fixturesForm->addRow(place);

    /* The size */
    QGroupBox *size = new QGroupBox(tr("Size and speed"), this);
    QFormLayout *sizeForm = new QFormLayout(size);
    auto degrees = [size](int from, int to)
    {
        QSpinBox *spin = new QSpinBox(size);
        spin->setRange(from, to);
        spin->setSingleStep(5);
        spin->setSuffix("°");
        return spin;
    };
    m_width = degrees(0, 190);
    m_height = degrees(0, 120);
    m_aim = degrees(-MAX_ELEVATION, MAX_ELEVATION);
    m_aim->setToolTip(tr("0 is horizontal"));
    m_time = new QDoubleSpinBox(size);
    m_time->setRange(0.5, 600);
    m_time->setDecimals(1);
    m_time->setSuffix(" s");
    m_time->setEnabled(efx->tempoType() == Function::Time);
    sizeForm->addRow(tr("Left to right"), m_width);
    sizeForm->addRow(tr("Top to bottom"), m_height);
    sizeForm->addRow(tr("Aim higher or lower"), m_aim);
    sizeForm->addRow(tr("Time of a turn"), m_time);

    /* The test */
    QGroupBox *test = new QGroupBox(tr("Test"), this);
    QVBoxLayout *testLayout = new QVBoxLayout(test);
    m_light3D = new QCheckBox(tr("White beam in the 3D view"), test);
    m_light3D->setChecked(true);
    m_lightReal = new QCheckBox(tr("White beam on the real fixtures"), test);
    m_live = new QCheckBox(tr("Move the fixtures"), test);
    foreach (QCheckBox *box, QList<QCheckBox*>() << m_light3D << m_lightReal << m_live)
    {
        box->setEnabled(movingFixtures && doc->mode() == Doc::Design);
        testLayout->addWidget(box);
        connect(box, SIGNAL(toggled(bool)), this, SLOT(slotLiveChanged()));
    }
    QGridLayout *cross = new QGridLayout;
    m_positions = new QButtonGroup(this);
    const QPoint positions[] = { QPoint(0, 0), QPoint(0, -1), QPoint(-1, 0), QPoint(1, 0), QPoint(0, 1) };
    for (int i = 0; i < 6; i++)
    {
        QPushButton *button = new QPushButton(i == 0 ? tr("Movement") : EFXPatternDialog::positionName(positions[i - 1]), test);
        button->setCheckable(true);
        button->setAutoDefault(false);
        button->setMinimumHeight(32);
        button->setEnabled(false);
        connect(m_live, SIGNAL(toggled(bool)), button, SLOT(setEnabled(bool)));
        m_positions->addButton(button, i);
        if (i == 0)
            testLayout->addWidget(button);
        else
            cross->addWidget(button, positions[i - 1].y() + 1, positions[i - 1].x() + 1);
    }
    m_positions->button(0)->setChecked(true);
    testLayout->addLayout(cross);
    QLabel *help = new QLabel(tr("Left and right are those of a person in the audience."), test);
    help->setWordWrap(true);
    testLayout->addWidget(help);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QVBoxLayout *right = new QVBoxLayout;
    right->addWidget(fixtures);
    right->addWidget(size);
    right->addWidget(test);
    right->addStretch();
    QHBoxLayout *content = new QHBoxLayout;
    content->addWidget(m_list);
    content->addWidget(m_view, 1);
    content->addLayout(right);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(content, 1);
    layout->addWidget(buttons);

    m_time->setValue(efx->duration() / 1000.0);
    if (readZone() == false)
    {
        QSettings settings;
        m_pose->setCurrentIndex(settings.value(SETTINGS_HUNG).toBool() ? 1 : 0);
        m_side->setCurrentIndex(settings.value(SETTINGS_CABLES).toBool() ? 1 : 0);
        /* A pattern drawn by the user is kept, and brought in front of the fixtures */
        if (efx->algorithm() == EFX::Custom && efx->customPoints().isEmpty() == false)
        {
            m_width->setValue(90);
            m_height->setValue(50);
            m_aim->setValue(m_pose->currentIndex() == 1 ? -35 : 35);
            slotApply();
        }
        else
            slotMovementSelected(0);
    }
    else
        slotApply();
    for (int i = 0; i < m_list->count() && m_list->currentRow() < 0; i++)
    {
        const ShowMovement &movement = showMovements[i];
        const EFXFixture *second = efx->fixtures().value(1);
        if (movement.algorithm == efx->algorithm() && qAbs(movement.width - m_width->value()) <= 3
            && qAbs(movement.height - m_height->value()) <= 3
            && (movement.xFrequency == 0 || movement.xFrequency == efx->xFrequency())
            && (second == NULL || second->startOffset() == spreadOffset(movement.spread, 1, efx->fixtures().count())))
            m_list->setCurrentRow(i);
    }

    connect(m_list, SIGNAL(currentRowChanged(int)), this, SLOT(slotMovementSelected(int)));
    connect(m_list, &QListWidget::itemClicked, this, [this]()
    {
        /* A click on the current movement leaves the fixed positions */
        m_positions->button(0)->setChecked(true);
        slotLiveChanged();
    });
    connect(m_pose, SIGNAL(currentIndexChanged(int)), this, SLOT(slotPoseChanged()));
    connect(m_side, SIGNAL(currentIndexChanged(int)), this, SLOT(slotApply()));
    connect(m_swapped, SIGNAL(toggled(bool)), this, SLOT(slotApply()));
    connect(m_width, SIGNAL(valueChanged(int)), this, SLOT(slotApply()));
    connect(m_height, SIGNAL(valueChanged(int)), this, SLOT(slotApply()));
    connect(m_aim, SIGNAL(valueChanged(int)), this, SLOT(slotApply()));
    connect(m_time, SIGNAL(valueChanged(double)), this, SLOT(slotApply()));
    connect(m_positions, SIGNAL(idClicked(int)), this, SLOT(slotLiveChanged()));
    connect(place, SIGNAL(clicked()), this, SLOT(slotPlaceIn3D()));
    connect(buttons, SIGNAL(accepted()), this, SLOT(accept()));
    connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));

    /* The beams of the 3D view are visible as soon as the window opens */
    if (m_light3D->isEnabled())
        slotLiveChanged();
}

EFXZoneDialog::~EFXZoneDialog()
{
    stopLive();
}

int EFXZoneDialog::frontPan(bool cables, bool *lower) const
{
    /* At 0 of pan and tilt a moving head looks on the side of its display. Beyond the
     * middle of the tilt it looks on the other side. Choose the pan that is the
     * farthest from the ends, to be free to turn left and right */
    int best = 0, bestDistance = m_panRange;
    for (int half = 0; half < 2; half++)
    {
        for (int pan = cables == (half == 0) ? 180 : 0; pan <= m_panRange; pan += 360)
        {
            const int distance = qAbs(2 * pan - m_panRange);
            if (distance < bestDistance)
            {
                best = pan;
                bestDistance = distance;
                *lower = half == 0;
            }
        }
    }
    return best;
}

bool EFXZoneDialog::readZone()
{
    if (m_efx->isRelative())
        return false;

    for (int pose = 0; pose < 4; pose++)
    {
        const bool hung = pose & 1, cables = pose & 2;
        bool lower = true;
        const int pan = frontPan(cables, &lower);
        /* Angle between the beam and the vertical axis of the fixture */
        const int tilt = qRound(m_efx->yOffset() * m_tiltRange / 255.0);
        const int angle = lower ? m_tiltRange / 2 - tilt : tilt - m_tiltRange / 2;
        if (m_efx->xOffset() != qRound(pan * 255.0 / m_panRange) || angle <= 0
            || m_efx->isTiltInverted() != (hung != lower))
            continue;
        m_pose->setCurrentIndex(hung ? 1 : 0);
        m_side->setCurrentIndex(cables ? 1 : 0);
        m_swapped->setChecked(m_efx->isPanInverted() == hung);
        m_width->setValue(qRound(m_efx->width() * 2 * m_panRange / 255.0));
        m_height->setValue(qRound(m_efx->height() * 2 * m_tiltRange / 255.0));
        m_aim->setValue(hung ? angle - 90 : 90 - angle);
        return true;
    }
    return false;
}

void EFXZoneDialog::slotMovementSelected(int row)
{
    if (row < 0)
        return;

    const ShowMovement &movement = showMovements[row];
    if (m_moving)
        m_efx->stopAndWait();

    const QList<EFXFixture*> fixtures = m_efx->fixtures();
    for (int i = 0; i < fixtures.count(); i++)
    {
        const bool backward = movement.spread == Falling || (movement.spread == Crossed && i % 2 == 1)
                              || (movement.spread == Scatter && i % 3 == 1);
        fixtures.at(i)->setStartOffset(spreadOffset(movement.spread, i, fixtures.count()));
        fixtures.at(i)->setDirection(backward ? Function::Backward : Function::Forward);
    }
    if (movement.xFrequency > 0)
    {
        m_efx->setXFrequency(movement.xFrequency);
        m_efx->setYFrequency(movement.yFrequency);
        m_efx->setXPhase(90);
        m_efx->setYPhase(0);
    }
    m_efx->setPropagationMode(EFX::Parallel);
    m_efx->setRunOrder(Function::Loop);
    m_efx->setDirection(Function::Forward);
    m_efx->setAlgorithm(movement.algorithm);

    {
        const QSignalBlocker width(m_width), height(m_height), aim(m_aim), time(m_time), list(m_list);
        m_list->setCurrentRow(row);
        m_width->setValue(movement.width);
        m_height->setValue(movement.height);
        m_aim->setValue(m_pose->currentIndex() == 1 ? -movement.elevation : movement.elevation);
        m_time->setValue(movement.time);
        m_positions->button(0)->setChecked(true);
    }
    slotApply();
    slotLiveChanged();
}

void EFXZoneDialog::slotPoseChanged()
{
    /* Hung fixtures aim down, the others up */
    const QSignalBlocker blocker(m_aim);
    m_aim->setValue(m_pose->currentIndex() == 1 ? -qAbs(m_aim->value()) : qAbs(m_aim->value()));
    slotApply();
}

void EFXZoneDialog::slotApply()
{
    const bool hung = m_pose->currentIndex() == 1;
    bool lower = true;
    const int pan = frontPan(m_side->currentIndex() == 1, &lower);

    /* Everything must stay between the axis of the fixture and the end of the tilt */
    const int lowest = 90 - m_tiltRange / 2;
    const int height = qMin(m_height->value(), MAX_ELEVATION - lowest);
    const int width = qMin(m_width->value(), 2 * qMin(pan, m_panRange - pan));
    const int elevation = qBound(lowest + height / 2, hung ? -m_aim->value() : m_aim->value(),
                                 MAX_ELEVATION - (height + 1) / 2);
    const int angle = 90 - elevation;
    {
        const QSignalBlocker blockers[] = { QSignalBlocker(m_width), QSignalBlocker(m_height), QSignalBlocker(m_aim) };
        Q_UNUSED(blockers)
        m_width->setValue(width);
        m_height->setValue(height);
        m_aim->setValue(hung ? -elevation : elevation);
    }

    m_efx->setIsRelative(false);
    m_efx->setRotation(0);
    m_efx->setStartOffset(0);
    m_efx->setWidth(qRound(width * 127.5 / m_panRange));
    m_efx->setHeight(qRound(height * 127.5 / m_tiltRange));
    m_efx->setXOffset(qRound(pan * 255.0 / m_panRange));
    m_efx->setYOffset(qRound((m_tiltRange / 2.0 + (lower ? -angle : angle)) * 255.0 / m_tiltRange));
    /* On the floor, more pan turns to the left of the audience */
    m_efx->setInverted(hung == m_swapped->isChecked(), hung != lower);
    if (m_time->isEnabled() && qAbs(m_efx->duration() / 1000.0 - m_time->value()) >= 0.05)
        m_efx->setDuration(qRound(m_time->value() * 1000));

    /* Draw it again, in degrees */
    m_efx->previewFixtures(m_view->beams);
    if (m_view->beams.isEmpty())
    {
        m_view->beams.resize(1);
        m_efx->preview(m_view->beams[0]);
    }
    for (QPolygonF &path : m_view->beams)
        for (QPointF &point : path)
            point = QPointF((point.x() - m_efx->xOffset()) * m_panRange / 255.0,
                            m_aim->value() - (point.y() - m_efx->yOffset()) * m_tiltRange / 255.0);
    m_view->hung = hung;
    m_view->cables = m_side->currentIndex() == 1;
    m_view->width = width;

    if (m_live->isChecked() && m_positions->checkedId() > 0)
        slotLiveChanged();
}

void EFXZoneDialog::slotLiveChanged()
{
    const bool real = m_lightReal->isChecked(), view3D = m_light3D->isChecked();
    const int position = m_live->isChecked() ? m_positions->checkedId() : -1;
    if (position != 0 && m_moving)
    {
        m_efx->stopAndWait();
        m_moving = false;
    }

    if (position > 0)
    {
        const QPointF points[] = { QPointF(0, 0), QPointF(0, -1), QPointF(-1, 0), QPointF(1, 0), QPointF(0, 1) };
        m_light.show(m_efx, real, view3D, &points[position - 1]);
        return;
    }
    m_light.show(m_efx, real, view3D);
    if (position == 0 && m_efx->isRunning() == false)
    {
        m_efx->start(m_doc->masterTimer(), FunctionParent::master());
        m_moving = true;
    }
}

void EFXZoneDialog::stopLive()
{
    if (m_moving)
        m_efx->stopAndWait();
    m_moving = false;
    m_light.release();
}

void EFXZoneDialog::slotPlaceIn3D()
{
    const bool hung = m_pose->currentIndex() == 1, cables = m_side->currentIndex() == 1;
    /* In the 3D view a fixture is hung, with its cables on the audience side */
    const QVector3D rotation = hung ? QVector3D(0, cables ? 0 : 180, 0) : QVector3D(cables ? 0 : 180, 0, cables ? 180 : 0);
    MonitorProperties *props = m_doc->monitorProperties();
    foreach (const EFXFixture *ef, m_efx->fixtures())
    {
        const quint32 id = ef->head().fxi;
        const Fixture *fxi = m_doc->fixture(id);
        if (fxi != NULL && fxi->type() != QLCFixtureDef::Scanner && ef->mode() == EFXFixture::PanTilt
            && props->containsFixture(id))
            props->setFixtureRotation(id, 0, 0, rotation);
    }
    m_doc->setModified();
    Monitor::refresh3DView();
}

void EFXZoneDialog::accept()
{
    stopLive();
    QSettings settings;
    settings.setValue(SETTINGS_HUNG, m_pose->currentIndex() == 1);
    settings.setValue(SETTINGS_CABLES, m_side->currentIndex() == 1);
    QDialog::accept();
}

void EFXZoneDialog::reject()
{
    stopLive();
    m_efx->copyFrom(&m_original);
    QDialog::reject();
}

/****************************************************************************
 * Light
 ****************************************************************************/

FixtureLight::FixtureLight(Doc *doc)
    : m_doc(doc)
    , m_source(doc)
    , m_real(false)
{
}

FixtureLight::~FixtureLight()
{
    release();
}

void FixtureLight::set(const Fixture *fxi, quint32 channel, uchar value)
{
    const QPair<quint32, quint32> key(fxi->id(), channel);
    if (m_previous.contains(key) == false)
        m_previous[key] = const_cast<Fixture*>(fxi)->channelValueAt(channel);
    m_source.set(fxi->id(), channel, value);
}

static bool isClosed(const QLCCapability *capability)
{
    static const QRegularExpression closed("clos|ferm|black.?out|noir|éteint", QRegularExpression::CaseInsensitiveOption);
    return capability->preset() == QLCCapability::ShutterClose || capability->name().contains(closed);
}

uchar FixtureLight::brightest(const QLCChannel *channel)
{
    static const QRegularExpression program("strob|auto|sound|music|musique|\\bson\\b|macro|program|puls|flash",
                                            QRegularExpression::CaseInsensitiveOption);
    int value = -1;
    foreach (const QLCCapability *capability, channel->capabilities())
    {
        if (capability->preset() == QLCCapability::ShutterOpen)
            return capability->middle();
        if (capability->name().contains(program) == false && isClosed(capability) == false
            && (capability->preset() == QLCCapability::Custom || channel->capabilities().count() == 1))
            value = qMax(value, int(capability->max()));
    }
    return value < 0 ? UCHAR_MAX : value;
}

void FixtureLight::show(const EFX *efx, bool real, bool view3D, const QPointF *point)
{
    if (m_real && real == false)
        release();
    m_real = real;
    m_source.unsetAll();
    m_source.setOutputEnabled(true);

    static const QRegularExpression open("open|ouvert|light on", QRegularExpression::CaseInsensitiveOption);
    const QPointF dmx = point == NULL ? QPointF() : efx->customPointToDmx(*point);
    QSet<quint32> lit;
    foreach (const EFXFixture *ef, efx->fixtures())
    {
        const Fixture *fxi = m_doc->fixture(ef->head().fxi);
        if (fxi == NULL || ef->mode() != EFXFixture::PanTilt)
            continue;
        lit << fxi->id();

        if (point != NULL)
        {
            auto move = [&](int type, int byte, qreal value)
            {
                const quint32 channel = fxi->channelNumber(type, byte, ef->head().head);
                if (channel != QLCChannel::invalid())
                    m_source.set(fxi->id(), channel, uchar(value));
            };
            move(QLCChannel::Pan, QLCChannel::MSB, dmx.x());
            move(QLCChannel::Pan, QLCChannel::LSB, (dmx.x() - std::floor(dmx.x())) * UCHAR_MAX);
            move(QLCChannel::Tilt, QLCChannel::MSB, dmx.y());
            move(QLCChannel::Tilt, QLCChannel::LSB, (dmx.y() - std::floor(dmx.y())) * UCHAR_MAX);
        }

        for (quint32 i = 0; real && i < fxi->channels(); i++)
        {
            const QLCChannel *channel = fxi->channel(i);
            if (channel == NULL || channel->controlByte() != QLCChannel::MSB)
                continue;
            const QLCChannel::PrimaryColour colour = channel->colour();
            if (channel->group() == QLCChannel::Intensity
                && (colour == QLCChannel::NoColour || colour == QLCChannel::Red || colour == QLCChannel::Green
                    || colour == QLCChannel::Blue || colour == QLCChannel::White))
                set(fxi, i, brightest(channel));
            else if (channel->group() == QLCChannel::Shutter)
            {
                /* At 0 most of them let the light out: don't touch these ones */
                const QLCCapability *zero = channel->searchCapability(0);
                if (zero == NULL || isClosed(zero) == false)
                    continue;
                foreach (const QLCCapability *capability, channel->capabilities())
                {
                    if (capability->preset() == QLCCapability::ShutterOpen
                        || (capability->name().contains(open) && isClosed(capability) == false))
                    {
                        set(fxi, i, capability->middle());
                        break;
                    }
                }
            }
        }
    }
    Monitor::setTestLight(view3D ? lit : QSet<quint32>());
}

bool FixtureLight::restored()
{
    bool done = true;
    const QList<Universe*> universes = m_doc->inputOutputMap()->claimUniverses();
    foreach (const SceneValue &value, m_source.channels())
    {
        const Fixture *fxi = m_doc->fixture(value.fxi);
        if (fxi != NULL && int(fxi->universe()) < universes.count()
            && universes.at(fxi->universe())->preGMValue(fxi->address() + value.channel) != value.value)
            done = false;
    }
    /* Their ticks wait for this thread, which is busy here */
    foreach (Universe *universe, universes)
        universe->tick();
    m_doc->inputOutputMap()->releaseUniverses(false);
    return done;
}

void FixtureLight::release()
{
    m_source.unsetAll();
    if (m_previous.isEmpty() == false)
    {
        /* A shutter keeps its last value: give the previous one back, and let the
         * master timer send it */
        for (auto it = m_previous.constBegin(); it != m_previous.constEnd(); ++it)
        {
            const Fixture *fxi = m_doc->fixture(it.key().first);
            const QLCChannel *channel = fxi == NULL ? NULL : fxi->channel(it.key().second);
            if (channel != NULL && channel->group() != QLCChannel::Intensity)
                m_source.set(it.key().first, it.key().second, it.value());
        }
        /* No longer than a third of a second, if something else holds a channel */
        for (int i = 0; i < 16 && restored() == false; i++)
            QThread::msleep(MasterTimer::tick());
        m_source.unsetAll();
        m_previous.clear();
    }
    m_real = false;
    Monitor::setTestLight(QSet<quint32>());
}
