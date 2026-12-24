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

#include <QDialogButtonBox>
#include <QSignalBlocker>
#include <QPushButton>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QCheckBox>
#include <QPainter>
#include <QSpinBox>
#include <QLabel>
#include <cmath>

#include "efxpatterndialog.h"
#include "genericdmxsource.h"
#include "qlcfixturemode.h"
#include "efxzonedialog.h"
#include "qlccapability.h"
#include "qlcphysical.h"
#include "qlcchannel.h"
#include "fixture.h"
#include "efx.h"
#include "doc.h"

/* Most moving heads, when the definition doesn't tell */
#define DEFAULT_PAN  540
#define DEFAULT_TILT 270

#define DMX_CENTER 127

/** The zone seen from above (pan) and from the side (tilt) */
static QPixmap drawZone(int pan, int tilt, const QPalette &palette, qreal ratio)
{
    const int side = 170;
    QPixmap pixmap(QSize(side * 2 + 20, side + 24) * ratio);
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    const QString titles[2] = { EFXZoneDialog::tr("Seen from above"), EFXZoneDialog::tr("Up and down") };
    const int angles[2] = { qMin(pan, 360), qMin(tilt, 360) };
    for (int i = 0; i < 2; i++)
    {
        const QRectF square(i * (side + 20), 0, side, side);
        const QRectF circle = square.adjusted(20, 4, -20, -36);
        painter.setPen(QPen(palette.color(QPalette::Mid), 1));
        painter.setBrush(palette.color(QPalette::Base));
        painter.drawEllipse(circle);

        /* The audience is at the bottom of the first drawing, on the right of the second */
        const int front = i == 0 ? 270 : 0;
        QColor beam(0xf5, 0x9e, 0x0b, 150);
        painter.setPen(QPen(beam.darker(), 1));
        painter.setBrush(beam);
        painter.drawPie(circle, (front - angles[i] / 2) * 16, angles[i] * 16);
        painter.setPen(palette.color(QPalette::Text));
        painter.setBrush(palette.color(QPalette::Text));
        painter.drawEllipse(circle.center(), 5, 5);
        if (i == 0)
            painter.drawText(QRectF(square.left(), circle.bottom() + 2, side, 16), Qt::AlignCenter,
                             EFXZoneDialog::tr("AUDIENCE"));
        painter.drawText(QRectF(square.left(), side, side, 20), Qt::AlignCenter,
                         QString("%1 : %2°").arg(titles[i]).arg(i == 0 ? pan : tilt));
    }
    return pixmap;
}

EFXZoneDialog::EFXZoneDialog(EFX *efx, Doc *doc, QWidget *parent)
    : QDialog(parent)
    , m_efx(efx)
    , m_panRange(DEFAULT_PAN)
    , m_tiltRange(DEFAULT_TILT)
    , m_original { efx->width(), efx->height(), efx->xOffset(), efx->yOffset(),
                   efx->isPanInverted(), efx->isTiltInverted() }
{
    setWindowTitle(tr("Zone facing the audience"));

    /* shortcut: degrees of the first head, compute them per fixture if an EFX mixes models */
    QString model;
    foreach (const EFXFixture *ef, efx->fixtures())
    {
        const Fixture *fxi = doc->fixture(ef->head().fxi);
        if (fxi == NULL || ef->mode() != EFXFixture::PanTilt)
            continue;
        model = fxi->name();
        if (fxi->fixtureMode() != NULL)
        {
            const QLCPhysical physical = fxi->fixtureMode()->physical();
            if (physical.focusPanMax() > 0)
                m_panRange = physical.focusPanMax();
            if (physical.focusTiltMax() > 0)
                m_tiltRange = physical.focusTiltMax();
        }
        break;
    }

    auto degrees = [this](int from, int to, const QString &tip)
    {
        QSpinBox *spin = new QSpinBox(this);
        spin->setRange(from, to);
        spin->setSuffix("°");
        spin->setToolTip(tip);
        connect(spin, SIGNAL(valueChanged(int)), this, SLOT(slotChanged()));
        return spin;
    };
    m_width = degrees(0, m_panRange, tr("Total angle from left to right"));
    m_height = degrees(0, m_tiltRange, tr("Total angle from top to bottom"));
    m_pan = degrees(-m_panRange / 2, m_panRange / 2, tr("Turns the center of the zone to the left or to the right"));
    m_tilt = degrees(-m_tiltRange / 2, m_tiltRange / 2, tr("Moves the center of the zone up or down. 0 is the middle of the tilt"));

    QPushButton *facing = new QPushButton(tr("Set the zone facing the audience (190° x 90°)"), this);
    facing->setMinimumHeight(36);
    m_drawing = new QLabel(this);
    m_drawing->setAlignment(Qt::AlignCenter);
    m_drawing->setAccessibleName(tr("Drawing of the zone"));

    QGroupBox *zone = new QGroupBox(tr("1. Size of the zone"), this);
    QVBoxLayout *zoneLayout = new QVBoxLayout(zone);
    QFormLayout *zoneForm = new QFormLayout;
    zoneForm->addRow(tr("Left to right"), m_width);
    zoneForm->addRow(tr("Top to bottom"), m_height);
    zoneLayout->addWidget(facing);
    zoneLayout->addLayout(zoneForm);
    zoneLayout->addWidget(m_drawing);

    m_live = new QCheckBox(tr("Show live on the fixtures (turns them on and moves them)"), this);
    m_live->setEnabled(model.isEmpty() == false && doc->mode() == Doc::Design);
    QPushButton *turn = new QPushButton(tr("They aim backwards: turn them around"), this);

    QGroupBox *aim = new QGroupBox(tr("2. Aim at the audience"), this);
    QVBoxLayout *aimLayout = new QVBoxLayout(aim);
    QLabel *aimHelp = new QLabel(tr("Tick the live mode, press Center, then change these angles until the "
                                    "fixtures look at the middle of the audience."), aim);
    aimHelp->setWordWrap(true);
    QFormLayout *aimForm = new QFormLayout;
    aimForm->addRow(tr("Center, left or right"), m_pan);
    aimForm->addRow(tr("Center, up or down"), m_tilt);
    aimLayout->addWidget(aimHelp);
    aimLayout->addWidget(m_live);
    aimLayout->addLayout(aimForm);
    aimLayout->addWidget(turn);

    QGroupBox *check = new QGroupBox(tr("3. Check the directions"), this);
    QVBoxLayout *checkLayout = new QVBoxLayout(check);
    QLabel *checkHelp = new QLabel(tr("Left and right are those of a person on the stage who faces the audience. "
                                      "If a button sends the fixtures the wrong way, tick the box."), check);
    checkHelp->setWordWrap(true);
    QGridLayout *cross = new QGridLayout;
    foreach (const QPoint &position, QList<QPoint>() << QPoint(0, -1) << QPoint(-1, 0) << QPoint(0, 0)
                                                     << QPoint(1, 0) << QPoint(0, 1))
    {
        QPushButton *button = new QPushButton(EFXPatternDialog::positionName(position), check);
        button->setMinimumHeight(36);
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, [this, position]()
        {
            m_point = position;
            emit liveChanged(m_live->isChecked(), m_point);
        });
        cross->addWidget(button, position.y() + 1, position.x() + 1);
    }
    m_panInverted = new QCheckBox(tr("Invert left and right"), check);
    m_tiltInverted = new QCheckBox(tr("Invert up and down"), check);
    checkLayout->addWidget(checkHelp);
    checkLayout->addLayout(cross);
    checkLayout->addWidget(m_panInverted);
    checkLayout->addWidget(m_tiltInverted);
    checkLayout->addStretch();

    QLabel *source = new QLabel(model.isEmpty()
        ? tr("No moving head in this EFX: the angles are those of a usual one (%1° x %2°).").arg(m_panRange).arg(m_tiltRange)
        : tr("Angles computed for %1 (%2° x %3°).").arg(model).arg(m_panRange).arg(m_tiltRange), this);
    source->setWordWrap(true);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    QVBoxLayout *right = new QVBoxLayout;
    right->addWidget(aim);
    right->addWidget(check, 1);
    QHBoxLayout *content = new QHBoxLayout;
    content->addWidget(zone);
    content->addLayout(right, 1);
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(content, 1);
    layout->addWidget(source);
    layout->addWidget(buttons);
    facing->setAutoDefault(false);
    turn->setAutoDefault(false);

    refresh();

    connect(facing, SIGNAL(clicked()), this, SLOT(slotFacingAudience()));
    connect(turn, SIGNAL(clicked()), this, SLOT(slotTurnAround()));
    connect(m_panInverted, SIGNAL(toggled(bool)), this, SLOT(slotChanged()));
    connect(m_tiltInverted, SIGNAL(toggled(bool)), this, SLOT(slotChanged()));
    connect(m_live, SIGNAL(toggled(bool)), this, SLOT(slotChanged()));
    connect(buttons, SIGNAL(accepted()), this, SLOT(accept()));
    connect(buttons, SIGNAL(rejected()), this, SLOT(reject()));
}

int EFXZoneDialog::toDmx(int degrees, int range)
{
    return qRound(degrees * 255.0 / range);
}

int EFXZoneDialog::toDegrees(int dmx, int range)
{
    return qRound(dmx * range / 255.0);
}

void EFXZoneDialog::refresh()
{
    const QSignalBlocker blockers[] = { QSignalBlocker(m_width), QSignalBlocker(m_height), QSignalBlocker(m_pan),
                                        QSignalBlocker(m_tilt), QSignalBlocker(m_panInverted),
                                        QSignalBlocker(m_tiltInverted) };
    Q_UNUSED(blockers)
    m_width->setValue(toDegrees(m_efx->width() * 2, m_panRange));
    m_height->setValue(toDegrees(m_efx->height() * 2, m_tiltRange));
    m_pan->setValue(toDegrees(m_efx->xOffset() - DMX_CENTER, m_panRange));
    m_tilt->setValue(toDegrees(m_efx->yOffset() - DMX_CENTER, m_tiltRange));
    m_panInverted->setChecked(m_efx->isPanInverted());
    m_tiltInverted->setChecked(m_efx->isTiltInverted());
    m_drawing->setPixmap(drawZone(m_width->value(), m_height->value(), palette(), devicePixelRatioF()));
}

void EFXZoneDialog::slotChanged()
{
    /* Only what the user changed: the degrees are rounded */
    if (sender() == m_width)
        m_efx->setWidth(qRound(toDmx(m_width->value(), m_panRange) / 2.0));
    else if (sender() == m_height)
        m_efx->setHeight(qRound(toDmx(m_height->value(), m_tiltRange) / 2.0));
    else if (sender() == m_pan)
        m_efx->setXOffset(DMX_CENTER + toDmx(m_pan->value(), m_panRange));
    else if (sender() == m_tilt)
        m_efx->setYOffset(DMX_CENTER + toDmx(m_tilt->value(), m_tiltRange));
    m_efx->setInverted(m_panInverted->isChecked(), m_tiltInverted->isChecked());

    m_drawing->setPixmap(drawZone(m_width->value(), m_height->value(), palette(), devicePixelRatioF()));
    emit liveChanged(m_live->isChecked(), m_point);
}

void EFXZoneDialog::slotFacingAudience()
{
    /* A head at 0° of tilt looks along its own axis: the audience is on the side */
    const int side = m_tilt->value() < 0 ? -1 : 1;
    m_width->setValue(qMin(190, m_panRange));
    m_height->setValue(qMin(90, m_tiltRange));
    m_tilt->setValue(side * 45);
}

void EFXZoneDialog::slotTurnAround()
{
    /* The other side of the axis of the head: up and down are swapped too */
    m_tiltInverted->toggle();
    m_tilt->setValue(-m_tilt->value());
}

void EFXZoneDialog::reject()
{
    m_efx->setWidth(m_original[0]);
    m_efx->setHeight(m_original[1]);
    m_efx->setXOffset(m_original[2]);
    m_efx->setYOffset(m_original[3]);
    m_efx->setInverted(m_original[4], m_original[5]);
    QDialog::reject();
}

void EFXZoneDialog::showPoint(const EFX *efx, const Doc *doc, GenericDMXSource *source, const QPointF &point)
{
    const QPointF dmx = efx->customPointToDmx(point);

    foreach (const EFXFixture *ef, efx->fixtures())
    {
        const Fixture *fxi = doc->fixture(ef->head().fxi);
        if (fxi == NULL || ef->mode() != EFXFixture::PanTilt)
            continue;

        const quint32 id = fxi->id();
        const int head = ef->head().head;
        auto set = [&](quint32 channel, uchar value)
        {
            if (channel != QLCChannel::invalid())
                source->set(id, channel, value);
        };
        auto move = [&](int type, qreal value)
        {
            set(fxi->channelNumber(type, QLCChannel::MSB, head), uchar(value));
            set(fxi->channelNumber(type, QLCChannel::LSB, head), uchar((value - std::floor(value)) * UCHAR_MAX));
        };
        move(QLCChannel::Pan, dmx.x());
        move(QLCChannel::Tilt, dmx.y());

        /* Light, to see where it goes */
        set(fxi->masterIntensityChannel(), UCHAR_MAX);
        set(fxi->channelNumber(QLCChannel::Intensity, QLCChannel::MSB, head), UCHAR_MAX);
        foreach (quint32 channel, fxi->rgbChannels(head))
            set(channel, UCHAR_MAX);
        for (quint32 i = 0; i < fxi->channels(); i++)
        {
            const QLCChannel *channel = fxi->channel(i);
            if (channel == NULL || channel->group() != QLCChannel::Shutter)
                continue;
            foreach (const QLCCapability *capability, channel->capabilities())
            {
                if (capability->preset() == QLCCapability::ShutterOpen)
                {
                    set(i, capability->middle());
                    break;
                }
            }
        }
    }
}
