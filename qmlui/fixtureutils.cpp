/*
  Q Light Controller Plus
  fixtureutils.cpp

  Copyright (c) Massimo Callegari

  Modified for EL DJ Sono DMX, 2026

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
#include <QDebug>
#include <QMap>

#include "monitorproperties.h"
#include "qlcfixturemode.h"
#include "qlccapability.h"
#include "fixtureutils.h"
#include "qlcmacros.h"
#include "fixture.h"
#include "doc.h"

#define FIXTURE_ID_BITS     16
#define FIXTURE_HEAD_BITS   8
#define FIXTURE_LINKED_BITS 8
#define MAX_FIXTURE_NUMBER  (1 << FIXTURE_ID_BITS)
#define MAX_HEADS_NUMBER    (1 << FIXTURE_HEAD_BITS)
#define MAX_LINKED_NUMBER   (1 << FIXTURE_LINKED_BITS)

#define MIN_STROBE_FREQ_HZ  0.5
#define MAX_STROBE_FREQ_HZ  10.0
#define MIN_PULSE_FREQ_HZ   0.25
#define MAX_PULSE_FREQ_HZ   5

#define MIN_POSITION_SPEED  4000 // ms
#define MAX_POSITION_SPEED  20000 // ms

#define MIN_GOBO_SPEED      500 // ms
#define MAX_GOBO_SPEED      5000 // ms

FixtureUtils::FixtureUtils()
{

}

quint32 FixtureUtils::fixtureItemID(quint32 fid, quint16 headIndex, quint16 linkedIndex)
{
    Q_ASSERT(fid < MAX_FIXTURE_NUMBER);
    Q_ASSERT(headIndex < MAX_HEADS_NUMBER);
    Q_ASSERT(linkedIndex < MAX_LINKED_NUMBER);

    return (fid << (FIXTURE_HEAD_BITS + FIXTURE_LINKED_BITS)) |
            ((quint32)headIndex << FIXTURE_LINKED_BITS) |
            (quint32)linkedIndex;
}

quint32 FixtureUtils::itemFixtureID(quint32 itemID)
{
    return (itemID >> (FIXTURE_HEAD_BITS + FIXTURE_LINKED_BITS));
}

quint16 FixtureUtils::itemHeadIndex(quint32 itemID)
{
    return ((itemID >> FIXTURE_LINKED_BITS) & ((1 << FIXTURE_HEAD_BITS) - 1));
}

quint16 FixtureUtils::itemLinkedIndex(quint32 itemID)
{
    return (itemID & ((1 << FIXTURE_LINKED_BITS) - 1));
}

QPointF FixtureUtils::item2DPosition(const MonitorProperties *monProps, int pointOfView,
                                     QVector3D pos)
{
    QPointF point(0, 0);
    float gridUnits = monProps->gridUnits() == MonitorProperties::Meters ? 1000.0 : 304.8;

    switch(pointOfView)
    {
        case MonitorProperties::TopView:
            point.setX(pos.x());
            point.setY(pos.z());
        break;
        case MonitorProperties::Undefined:
        case MonitorProperties::FrontView:
            point.setX(pos.x());
            point.setY((monProps->gridSize().y() * gridUnits) - pos.y());
        break;
        case MonitorProperties::RightSideView:
            point.setX((monProps->gridSize().x() * gridUnits) - pos.z());
            point.setY((monProps->gridSize().y() * gridUnits) - pos.y());
        break;
        case MonitorProperties::LeftSideView:
            point.setX(pos.z());
            point.setY((monProps->gridSize().y() * gridUnits) - pos.y());
        break;
    }

    return point;
}


float FixtureUtils::item2DRotation(int pointOfView, QVector3D rot)
{
    switch(pointOfView)
    {
        case MonitorProperties::TopView:
            return rot.y();
        break;
        case MonitorProperties::RightSideView:
        case MonitorProperties::LeftSideView:
            return rot.x();
        break;
        default:
            return rot.z();
        break;
    }

    return 0;
}

QSizeF FixtureUtils::item2DDimension(const QLCFixtureMode *fxMode, int pointOfView)
{
    QSizeF size(300, 300);

    if (fxMode == nullptr)
        return size;

    QLCPhysical phy = fxMode->physical();
    if (phy.width() == 0)
        phy.setWidth(300);
    if (phy.height() == 0)
        phy.setHeight(300);
    if (phy.depth() == 0)
        phy.setDepth(300);

    switch(pointOfView)
    {
        case MonitorProperties::TopView:
            size.setWidth(phy.width());
            size.setHeight(phy.depth());
        break;
        case MonitorProperties::Undefined:
        case MonitorProperties::FrontView:
            size.setWidth(phy.width());
            size.setHeight(phy.height());
        break;
        case MonitorProperties::RightSideView:
        case MonitorProperties::LeftSideView:
            size.setWidth(phy.depth());
            size.setHeight(phy.height());
        break;
    }

    return size;
}

void FixtureUtils::alignItem(QVector3D refPos, QVector3D &origPos, int pointOfView, int alignment)
{
    switch(pointOfView)
    {
        case MonitorProperties::TopView:
        {
            switch(alignment)
            {
                case Qt::AlignTop: origPos.setZ(refPos.z()); break;
                case Qt::AlignLeft: origPos.setX(refPos.x()); break;
            }
        }
        break;
        case MonitorProperties::Undefined:
        case MonitorProperties::FrontView:
        {
            switch(alignment)
            {
                case Qt::AlignTop: origPos.setY(refPos.y()); break;
                case Qt::AlignLeft: origPos.setX(refPos.x()); break;
            }
        }
        break;
        case MonitorProperties::RightSideView:
        case MonitorProperties::LeftSideView:
        {
            switch(alignment)
            {
                case Qt::AlignTop: origPos.setY(refPos.y()); break;
                case Qt::AlignLeft: origPos.setZ(refPos.z()); break;
            }
        }
        break;
    }
}

QVector3D FixtureUtils::item3DPosition(const MonitorProperties *monProps, QPointF point, float thirdVal)
{
    QVector3D pos(point.x(), point.y(), thirdVal);

    switch(monProps->pointOfView())
    {
        case MonitorProperties::TopView:
            pos = QVector3D(point.x(), thirdVal, point.y());
        break;
        case MonitorProperties::RightSideView:
            pos = QVector3D(thirdVal, point.y(), monProps->gridSize().z() - point.x());
        break;
        case MonitorProperties::LeftSideView:
            pos = QVector3D(thirdVal, point.y(), point.x());
        break;
        default:
        break;
    }

    return pos;
}

QPointF FixtureUtils::available2DPosition(Doc *doc, int pointOfView, QRectF fxRect)
{
    MonitorProperties *monProps = doc->monitorProperties();
    if (monProps == nullptr)
        return QPointF(0, 0);

    qreal xPos = fxRect.x(), yPos = fxRect.y();
    qreal maxYOffset = 0;

    float gridUnits = monProps->gridUnits() == MonitorProperties::Meters ? 1000.0 : 304.8;
    QSize gridSize;

    switch (pointOfView)
    {
        case MonitorProperties::TopView:
            gridSize = QSize(monProps->gridSize().x(), monProps->gridSize().z());
        break;
        case MonitorProperties::RightSideView:
        case MonitorProperties::LeftSideView:
            gridSize = QSize(monProps->gridSize().z(), monProps->gridSize().y());
        break;
        default:
            gridSize = QSize(monProps->gridSize().x(), monProps->gridSize().y());
        break;
    }

    QRectF gridArea(0, 0, (float)gridSize.width() * gridUnits, (float)gridSize.height() * gridUnits);

    qreal origWidth = fxRect.width();
    qreal origHeight = fxRect.height();

    for (Fixture *fixture : doc->fixtures())
    {
        if (monProps->containsFixture(fixture->id()) == false)
            continue;

        QLCFixtureMode *fxMode = fixture->fixtureMode();

        for (quint32 subID : monProps->fixtureIDList(fixture->id()))
        {
            quint16 headIndex = monProps->fixtureHeadIndex(subID);
            quint16 linkedIndex = monProps->fixtureLinkedIndex(subID);
            QPointF fxPoint = item2DPosition(monProps, pointOfView,
                                             monProps->fixturePosition(fixture->id(), headIndex, linkedIndex));
            QSizeF fxSize = item2DDimension(fixture->type() == QLCFixtureDef::Dimmer ? nullptr : fxMode, pointOfView);
            qreal itemXPos = fxPoint.x();
            qreal itemYPos = fxPoint.y();
            qreal itemWidth = fxSize.width();
            qreal itemHeight = fxSize.height();

            // store the next Y row in case we need to lower down
            if (itemYPos + itemHeight > maxYOffset)
                maxYOffset = itemYPos + itemHeight;

            QRectF itemRect(itemXPos, itemYPos, itemWidth, itemHeight);

            //qDebug() << "item rect:" << itemRect << "fxRect:" << fxRect;

            if (fxRect.intersects(itemRect) == true)
            {
                xPos = itemXPos + itemWidth + 50; //add an extra 50mm spacing
                if (xPos + fxRect.width() > gridArea.width())
                {
                    xPos = 0;
                    yPos = maxYOffset + 50;
                    maxYOffset = 0;
                }
                fxRect.setX(xPos);
                fxRect.setY(yPos);
                // restore width and height as setX and setY mess them
                fxRect.setWidth(origWidth);
                fxRect.setHeight(origHeight);
            }
        }
    }

    return QPointF(xPos, yPos);
}

QColor FixtureUtils::blendColors(QColor a, QColor b, float mix)
{
    // linear blending - https://en.wikipedia.org/wiki/Alpha_compositing#Alpha_blending
    qreal mr = b.redF() * mix + a.redF() * (1 - mix);
    qreal mg = b.greenF() * mix + a.greenF() * (1 - mix);
    qreal mb = b.blueF() * mix + a.blueF() * (1 - mix);

/*
    // non linear blending
    qreal mr = qSqrt((1 - mix) * qPow(a.redF(), 2) + mix * qPow(b.redF(), 2));
    qreal mg = qSqrt((1 - mix) * qPow(a.greenF(), 2) + mix * qPow(b.greenF(), 2));
    qreal mb = qSqrt((1 - mix) * qPow(a.blueF(), 2) + mix * qPow(b.blueF(), 2));
*/
    return QColor(mr * 255.0, mg * 255.0, mb * 255.0);
}

QColor FixtureUtils::headColor(Fixture *fixture, int headIndex)
{
    if (fixture == nullptr)
        return QColor();

    QColor finalColor = Qt::black;
    bool colorFound = false;

    QVector <quint32> rgbCh = fixture->rgbChannels(headIndex);
    if (rgbCh.size() == 3)
    {
        finalColor.setRgb(fixture->channelValueAt(rgbCh.at(0)),
                          fixture->channelValueAt(rgbCh.at(1)),
                          fixture->channelValueAt(rgbCh.at(2)));
        colorFound = true;
    }

    QVector <quint32> cmyCh = fixture->cmyChannels(headIndex);
    if (cmyCh.size() == 3)
    {
        finalColor.setCmyk(fixture->channelValueAt(cmyCh.at(0)),
                           fixture->channelValueAt(cmyCh.at(1)),
                           fixture->channelValueAt(cmyCh.at(2)), 0);
        colorFound = true;
    }

    quint32 white = fixture->channelNumber(QLCChannel::White, QLCChannel::MSB, headIndex);
    quint32 amber = fixture->channelNumber(QLCChannel::Amber, QLCChannel::MSB, headIndex);
    quint32 UV = fixture->channelNumber(QLCChannel::UV, QLCChannel::MSB, headIndex);
    quint32 lime = fixture->channelNumber(QLCChannel::Lime, QLCChannel::MSB, headIndex);
    quint32 indigo = fixture->channelNumber(QLCChannel::Indigo, QLCChannel::MSB, headIndex);

    if (white != QLCChannel::invalid() && fixture->channelValueAt(white))
        finalColor = blendColors(finalColor, Qt::white, (float)fixture->channelValueAt(white) / 255.0);

    if (amber != QLCChannel::invalid() && fixture->channelValueAt(amber))
        finalColor = blendColors(finalColor, QColor(0xFFFF7E00), (float)fixture->channelValueAt(amber) / 255.0);

    if (UV != QLCChannel::invalid() && fixture->channelValueAt(UV))
        finalColor = blendColors(finalColor, QColor(0xFF9400D3), (float)fixture->channelValueAt(UV) / 255.0);

    if (lime != QLCChannel::invalid() && fixture->channelValueAt(lime))
        finalColor = blendColors(finalColor, QColor(0xFFADFF2F), (float)fixture->channelValueAt(lime) / 255.0);

    if (indigo != QLCChannel::invalid() && fixture->channelValueAt(indigo))
        finalColor = blendColors(finalColor, QColor(0xFF4B0082), (float)fixture->channelValueAt(indigo) / 255.0);

    if (white != QLCChannel::invalid() || amber != QLCChannel::invalid() || UV != QLCChannel::invalid() ||
        lime != QLCChannel::invalid() || indigo != QLCChannel::invalid())
        colorFound = true;

    //qDebug() << "fixture" << fixture->name() << "head" << headIndex << "hasdimmer" << hasDimmer;

    if (colorFound == false)
        return Qt::white;

    return finalColor;
}

QColor FixtureUtils::applyColorFilter(QColor source, QColor filter)
{
    //qDebug() << "SOURCE" << source << "FILTER" << filter;
    return QColor(source.redF() * filter.redF() * 255.0,
                  source.greenF() * filter.greenF() * 255.0,
                  source.blueF() * filter.blueF() * 255.0);
}

/** Colors named in a text, in order. The longest names come first */
static QList<QColor> namedColors(QString text)
{
    static const QList<QPair<QRegularExpression, QColor>> names = {
        {QRegularExpression("bleu\\W+(ciel|cyel|clair)|cyan|turquoise|(light|sky|pale)\\W+blue"), QColor(0, 210, 255)},
        {QRegularExpression("bleu\\w*|blue"), QColor(0, 0, 255)},
        {QRegularExpression("violet\\w*|purple|indigo|lavender|\\buv\\b"), QColor(138, 43, 226)},
        {QRegularExpression("magenta"), QColor(255, 0, 255)},
        {QRegularExpression("\\brose\\b|\\bpink"), QColor(255, 80, 180)},
        {QRegularExpression("\\brouge\\w*|\\bred\\b"), QColor(255, 0, 0)},
        {QRegularExpression("\\bverte?s?\\b|green|\\blime"), QColor(0, 255, 0)},
        {QRegularExpression("jaune\\w*|yellow"), QColor(255, 255, 0)},
        {QRegularExpression("orange\\w*|amber|\\bambre"), QColor(255, 140, 0)},
        {QRegularExpression("blanc\\w*|white"), QColor(255, 255, 255)}
    };

    QMap<int, QColor> found;
    for (const QPair<QRegularExpression, QColor> &name : names)
    {
        QRegularExpressionMatchIterator it = name.first.globalMatch(text);
        while (it.hasNext())
        {
            const QRegularExpressionMatch match = it.next();
            found.insert(match.capturedStart(), name.second);
            /* "light blue" must not be found again as "blue" */
            text.replace(match.capturedStart(), match.capturedLength(), QString(match.capturedLength(), '_'));
        }
    }
    return found.values();
}

QColor FixtureUtils::capabilityColor(const QLCCapability *cap)
{
    if (cap == nullptr)
        return QColor();

    QColor icon;
    if (cap->presetType() == QLCCapability::SingleColor || cap->presetType() == QLCCapability::DoubleColor)
        icon = cap->resource(0).value<QColor>();

    static const QRegularExpression moving("auto|rotat|rainbow|arc.en.ciel|chang|cycl|slow|fast|lent|rapid|altern");
    static const QRegularExpression oneWord("^\\w+$");
    const QString text = cap->name().toLower();
    if (text.contains(moving))
        return icon;

    const QList<QColor> colors = namedColors(text);
    if (colors.isEmpty())
        return icon;
    if (icon.isValid() == false)
        return colors.first();
    /* "Red + Blue" can be a mix */
    if (colors.count() > 1)
        return icon;

    const QColor named = colors.first();
    if (named.saturation() == 0)
        return icon.saturation() > 150 ? named : icon;
    if (icon.saturation() < 40)
        return named;
    /* An icon may show a more precise shade. Warm colors are close to each other */
    const int distance = qAbs(named.hue() - icon.hue());
    const int limit = named.hue() <= 60 || text.contains(oneWord) ? 25 : 65;
    return qMin(distance, 360 - distance) <= limit ? icon : named;
}

/** "Motor 1" and "Motor 2" give the same text */
static QString withoutNumbers(const QString &name)
{
    static const QRegularExpression numbers("\\(.*\\)|\\d+|\\s+");
    return QString(name).remove(numbers).toLower();
}

static QStringList rangeNames(const QLCChannel *ch)
{
    QStringList names;
    foreach (const QLCCapability *cap, ch->capabilities())
        names << cap->name();
    return names;
}

FixtureBeams FixtureUtils::beams(Fixture *fixture)
{
    /* shortcut: every beam is drawn with its own light, beyond this number the picture is not smooth */
    const int maxBeams = 12;

    FixtureBeams result;
    result.pan = QLCChannel::invalid();
    if (fixture == nullptr || fixture->fixtureMode() == nullptr)
        return result;

    static const QRegularExpression notPosition("rotat|infini|endless|continu|speed|vitesse");
    static const QRegularExpression notBeam("ring|anneau|halo|aura|wheel|roue");
    QVector<quint32> pans;
    QVector<FixtureBeam> lights, wheels;
    const QLCChannel *firstWheel = nullptr;
    FixtureBeam current = { QVector<quint32>(), QLCChannel::invalid(), -1 };

    /* Colors that start again, or several channels with the same colors: there are several beams */
    for (quint32 i = 0; i < fixture->channels(); i++)
    {
        const QLCChannel *ch = fixture->channel(i);
        if (ch == nullptr || ch->controlByte() != QLCChannel::MSB)
            continue;

        const QString name = ch->name().toLower();
        if (ch->group() == QLCChannel::Tilt && name.contains(notPosition) == false)
            result.tilts << i;
        else if (ch->group() == QLCChannel::Pan && name.contains(notPosition) == false)
            pans << i;
        else if (ch->group() == QLCChannel::Intensity && ch->colour() != QLCChannel::NoColour)
        {
            foreach (quint32 other, current.lights)
            {
                if (fixture->channel(other)->colour() == ch->colour())
                {
                    lights << current;
                    current.lights.clear();
                    break;
                }
            }
            current.lights << i;
        }
        else if (ch->capabilities().count() > 3 && name.contains(notBeam) == false &&
                 (firstWheel == nullptr ? ch->group() == QLCChannel::Colour
                                        : rangeNames(ch) == rangeNames(firstWheel)))
        {
            if (firstWheel == nullptr)
                firstWheel = ch;
            wheels << FixtureBeam{ QVector<quint32>(), i, -1 };
        }
    }
    lights << current;

    /* Two motors with the same name tilt two bars, even if one is declared as a pan */
    if (pans.count() == 1 && result.tilts.count() == 1 &&
        withoutNumbers(fixture->channel(pans[0])->name()) == withoutNumbers(fixture->channel(result.tilts[0])->name()))
    {
        result.tilts << pans.takeFirst();
        std::sort(result.tilts.begin(), result.tilts.end());
    }
    if (pans.isEmpty() == false)
        result.pan = pans.first();

    result.beams = wheels.count() > 1 ? wheels : lights;
    foreach (const FixtureBeam &beam, result.beams)
    {
        if (beam.lights.count() != result.beams.first().lights.count())
            result.beams.clear();
    }

    /* A single moving head can have several zones of LEDs: it's still one beam */
    const bool head = fixture->type() == QLCFixtureDef::MovingHead || fixture->type() == QLCFixtureDef::Scanner;
    if (result.beams.count() < 2 || result.beams.count() > maxBeams || (head && result.tilts.count() < 2))
        result.beams.clear();

    for (int i = 0; i < result.beams.count() && result.tilts.isEmpty() == false; i++)
        result.beams[i].tilt = i * qMin(result.tilts.count(), result.beams.count()) / result.beams.count();

    return result;
}

QColor FixtureUtils::beamColor(Fixture *fixture, const FixtureBeams &beams, int index)
{
    const FixtureBeam &beam = beams.beams.at(index);
    if (beam.wheel != QLCChannel::invalid())
    {
        const uchar value = fixture->channelValueAt(beam.wheel);
        const QLCCapability *cap = fixture->channel(beam.wheel)->searchCapability(value);
        QColor color = capabilityColor(cap);
        if (color.isValid())
            return color;
        /* The icons are often set on the first beam only */
        color = capabilityColor(fixture->channel(beams.beams.first().wheel)->searchCapability(value));
        if (color.isValid())
            return color;
        static const QRegularExpression off("^(none|off|black.*|noir|\\S*teint|aucun\\w*|no function|pas de fonction)$");
        return value == 0 || (cap != nullptr && cap->name().toLower().contains(off)) ? Qt::black : Qt::white;
    }

    int red = 0, green = 0, blue = 0;
    foreach (quint32 i, beam.lights)
    {
        const QColor led(QRgb(fixture->channel(i)->colour()));
        const int value = fixture->channelValueAt(i);
        red += led.red() * value / 255;
        green += led.green() * value / 255;
        blue += led.blue() * value / 255;
    }
    return QColor(qMin(red, 255), qMin(green, 255), qMin(blue, 255));
}

int FixtureUtils::shutterPreset(const QLCChannel *ch, const QLCCapability *cap)
{
    if (cap == nullptr)
        return QLCCapability::Custom;

    switch (cap->preset())
    {
        case QLCCapability::StrobeRandom:
        case QLCCapability::StrobeRandomSlowToFast:
            return QLCCapability::StrobeSlowToFast;
        case QLCCapability::StrobeRandomFastToSlow:
            return QLCCapability::StrobeFastToSlow;
        case QLCCapability::Custom:
            break;
        default:
            return cap->preset() >= QLCCapability::ShutterOpen && cap->preset() <= QLCCapability::RampDownFreqRange ?
                   int(cap->preset()) : int(QLCCapability::Custom);
    }
    if (ch->group() == QLCChannel::Colour || ch->group() == QLCChannel::Gobo)
        return QLCCapability::Custom;

    static const QRegularExpression none("(no|pas de|sans|without)\\W+(strob|flash|function|fonction)|^(no|non|off|aucun\\w*)$");
    static const QRegularExpression strobe("strob|flash");
    static const QRegularExpression speed("slow|fast|lent|rapid|speed|vitesse|hz|\\d\\D+\\d");
    static const QRegularExpression slower("(fast|rapide)\\W.*(slow|lent)");
    static const QRegularExpression closed("clos|ferm|\\bblack.?out$|^\\S?teint");
    static const QRegularExpression open("open|ouvert");

    const QString text = cap->name().toLower();
    const bool strobeChannel = ch->name().toLower().contains(strobe);
    const bool shutterChannel = strobeChannel || ch->group() == QLCChannel::Shutter;

    if (text.contains(none))
        return shutterChannel ? QLCCapability::ShutterOpen : QLCCapability::Custom;
    if (shutterChannel && text.contains(open))
        return QLCCapability::ShutterOpen;
    if (shutterChannel && text.contains(closed))
        return QLCCapability::ShutterClose;
    if (ch->group() == QLCChannel::Shutter && text.contains("puls"))
        return QLCCapability::PulseSlowToFast;
    if (text.contains(strobe) ||
        (strobeChannel && ch->group() != QLCChannel::Intensity && text.contains(speed)))
        return text.contains(slower) ? QLCCapability::StrobeFastToSlow : QLCCapability::StrobeSlowToFast;

    return QLCCapability::Custom;
}

bool FixtureUtils::hasShutter(const QLCChannel *ch)
{
    if (ch->preset() == QLCChannel::ShutterStrobeSlowFast || ch->preset() == QLCChannel::ShutterStrobeFastSlow)
        return true;
    foreach (const QLCCapability *cap, ch->capabilities())
    {
        if (shutterPreset(ch, cap) != QLCCapability::Custom)
            return true;
    }
    return false;
}

qreal FixtureUtils::dimmerLevel(const QLCChannel *ch, uchar value)
{
    const QLCCapability *cap = ch->searchCapability(value);
    if (cap == nullptr || hasShutter(ch) == false)
        return qreal(value) / 255.0;

    switch (shutterPreset(ch, cap))
    {
        case QLCCapability::Custom:
            return cap->min() == cap->max() ? 1.0 : qreal(value - cap->min()) / (cap->max() - cap->min());
        case QLCCapability::ShutterClose:
            return 0;
        default:
            return 1.0;
    }
}

void FixtureUtils::positionTimings(const QLCChannel *ch, uchar value, int &panDuration, int &tiltDuration)
{
    panDuration = -1;
    tiltDuration = -1;

    switch (ch->preset())
    {
        case QLCChannel::SpeedPanTiltFastSlow:
            panDuration = tiltDuration = SCALE(value, 0, 255, MIN_POSITION_SPEED, MAX_POSITION_SPEED);
        break;
        case QLCChannel::SpeedPanTiltSlowFast:
            panDuration = tiltDuration = SCALE(255 - value, 0, 255, MIN_POSITION_SPEED, MAX_POSITION_SPEED);
        break;
        case QLCChannel::SpeedPanFastSlow:
            panDuration = SCALE(value, 0, 255, MIN_POSITION_SPEED, MAX_POSITION_SPEED);
        break;
        case QLCChannel::SpeedPanSlowFast:
            panDuration = SCALE(255 - value, 0, 255, MIN_POSITION_SPEED, MAX_POSITION_SPEED);
        break;
        case QLCChannel::SpeedTiltFastSlow:
            tiltDuration = SCALE(value, 0, 255, MIN_POSITION_SPEED, MAX_POSITION_SPEED);
        break;
        case QLCChannel::SpeedTiltSlowFast:
            tiltDuration = SCALE(255 - value, 0, 255, MIN_POSITION_SPEED, MAX_POSITION_SPEED);
        break;
        default:
        break;
    }
}

bool FixtureUtils::goboTiming(const QLCCapability *cap, uchar value, int &speed)
{
    speed = MIN_GOBO_SPEED;
    bool clockwise = true;

    if (cap->preset() == QLCCapability::Custom)
    {
        speed = -1;
        return true;
    }

    if (cap->preset() != QLCCapability::RotationStop)
        value = SCALE(value, cap->min(), cap->max(), 1, 255);

    switch (cap->preset())
    {
        case QLCCapability::RotationClockwise:
            speed = MIN_GOBO_SPEED + ((MAX_GOBO_SPEED - MIN_GOBO_SPEED) / 2);
        break;
        case QLCCapability::RotationClockwiseFastToSlow:
            speed = SCALE(value, 0, 255, MIN_GOBO_SPEED, MAX_GOBO_SPEED);
        break;
        case QLCCapability::RotationClockwiseSlowToFast:
            speed = SCALE(255 - value, 0, 255, MIN_GOBO_SPEED, MAX_GOBO_SPEED);
        break;
        case QLCCapability::RotationStop:
            speed = 0;
        break;
        case QLCCapability::RotationCounterClockwise:
            speed = MIN_GOBO_SPEED + ((MAX_GOBO_SPEED - MIN_GOBO_SPEED) / 2);
            clockwise = false;
        break;
        case QLCCapability::RotationCounterClockwiseFastToSlow:
            speed = SCALE(value, 0, 255, MIN_GOBO_SPEED, MAX_GOBO_SPEED);
            clockwise = false;
        break;
        case QLCCapability::RotationCounterClockwiseSlowToFast:
            speed = SCALE(255 - value, 0, 255, MIN_GOBO_SPEED, MAX_GOBO_SPEED);
            clockwise = false;
        break;
        default:
            // not a handled/valid capability. Invalidate speed
            speed = -1;
        break;
    }

    return clockwise;
}

int FixtureUtils::shutterTimings(const QLCChannel *ch, uchar value, int &highTime, int &lowTime)
{
    int capPreset = QLCCapability::ShutterOpen;
    float freq = 1.0;

    switch (ch->preset())
    {
        case QLCChannel::ShutterStrobeSlowFast:
            if (value)
                capPreset = QLCCapability::StrobeSlowToFast;
        break;
        case QLCChannel::ShutterStrobeFastSlow:
            if (value)
            {
                capPreset = QLCCapability::StrobeFastToSlow;
                value = 255 - value;
            }
        break;
        default:
        {
            QLCCapability *cap = ch->searchCapability(value);
            if (cap == nullptr)
                break;

            capPreset = shutterPreset(ch, cap);
            /* A speed of strobe that starts from zero */
            if (value == 0 && capPreset != QLCCapability::ShutterClose)
                capPreset = QLCCapability::ShutterOpen;
            switch (capPreset)
            {
                case QLCCapability::ShutterOpen:
                case QLCCapability::ShutterClose:
                break;
                case QLCCapability::StrobeSlowToFast:
                case QLCCapability::PulseSlowToFast:
                case QLCCapability::RampUpSlowToFast:
                case QLCCapability::RampDownSlowToFast:
                    value = SCALE(value, cap->min(), cap->max(), 1, 255);
                break;
                case QLCCapability::StrobeFastToSlow:
                case QLCCapability::PulseFastToSlow:
                case QLCCapability::RampUpFastToSlow:
                case QLCCapability::RampDownFastToSlow:
                    value = 255 - SCALE(value, cap->min(), cap->max(), 1, 255);
                break;
                case QLCCapability::StrobeFrequency:
                case QLCCapability::PulseFrequency:
                case QLCCapability::RampUpFrequency:
                case QLCCapability::RampDownFrequency:
                    freq = cap->resource(0).toFloat();
                break;
                case QLCCapability::StrobeFreqRange:
                case QLCCapability::PulseFreqRange:
                case QLCCapability::RampUpFreqRange:
                case QLCCapability::RampDownFreqRange:
                    freq = SCALE(value, cap->min(), cap->max(),
                                 cap->resource(0).toFloat(), cap->resource(1).toFloat());
                break;
                default:
                    // invalidate any other preset, to avoid messing up the preview
                    capPreset = QLCCapability::Custom;
                break;
            }
        }
        break;
    }

    switch (capPreset)
    {
        case QLCCapability::StrobeSlowToFast:
        case QLCCapability::StrobeFastToSlow:
            freq = qMax(((float)value * MAX_STROBE_FREQ_HZ) / 255.0, MIN_STROBE_FREQ_HZ);
            highTime = qBound(50.0, 500.0 / freq, 200.0);
            lowTime = qMax((1000.0 / freq) - highTime, 0.0);
        break;
        case QLCCapability::RampUpSlowToFast:
        case QLCCapability::RampUpFastToSlow:
        case QLCCapability::RampDownSlowToFast:
        case QLCCapability::RampDownFastToSlow:
        case QLCCapability::PulseSlowToFast:
        case QLCCapability::PulseFastToSlow:
            freq = qMax(((float)value * MAX_PULSE_FREQ_HZ) / 255.0, MIN_PULSE_FREQ_HZ);
            highTime = qMax(50.0, 1000.0 / freq);
            lowTime = 0;
        break;
        default:
            highTime = qBound(50.0, 500.0 / freq, 200.0);
            lowTime = qMax((1000.0 / freq) - highTime, 0.0);
        break;
    }

    //qDebug() << "Frequency:" << freq << "Hz, high:" << highTime << ", low:" << lowTime;

    return capPreset;
}

