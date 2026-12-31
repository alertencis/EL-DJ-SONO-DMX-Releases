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
#include <QtMath>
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
    FixtureBeam current = { QVector<quint32>(), QLCChannel::invalid() };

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
            wheels << FixtureBeam{ QVector<quint32>(), i };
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

    return result;
}

QString FixtureUtils::shapeOfModel(const QString &model)
{
    static const QList<QPair<QRegularExpression, QString>> models = {
        { QRegularExpression("\\b8[ -]?beam"), "twin_beam" },
        { QRegularExpression("spider"), "spider" },
        { QRegularExpression("motion[ -]?beam"), "beam_arm" },
        { QRegularExpression("\\bwings\\b|moon[ -]?flower"), "moonflower" },
        { QRegularExpression("party[ -]?bar.*derby"), "party_derby" },
        { QRegularExpression("party[ -]?bar"), "party_bar" },
        { QRegularExpression("led[ -]?gun 9541"), "multi_beam" }
    };
    const QString name = model.toLower();
    for (const QPair<QRegularExpression, QString> &known : models)
    {
        if (name.contains(known.first))
            return known.second;
    }
    return QString();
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

/** Ranges that stop the light or a machine */
static bool isOff(const QLCCapability *cap)
{
    static const QRegularExpression off("black.?out|laser off|^(off|no|none|stop|closed?|vide|empty)\\b|^(arr\\St|aucun|ferm)|"
                                        "\\bno (function|output|effect)|(pas de|sans) (fonction|effet)|^\\S?teint|\\bsafe\\b");
    return cap != nullptr && cap->name().toLower().contains(off);
}

/** Position of $value in a range: 0.0 - 1.0 */
static qreal inRange(const QLCCapability *cap, uchar value)
{
    return cap == nullptr || cap->max() == cap->min() ? 1.0 : qreal(value - cap->min()) / (cap->max() - cap->min());
}

static QPointF onCircle(qreal degrees, qreal radius = 0.95)
{
    return QPointF(qCos(qDegreesToRadians(degrees)), qSin(qDegreesToRadians(degrees))) * radius;
}

QVector<QPolygonF> FixtureUtils::rays(int count, int outlets)
{
    QVector<QPolygonF> result;
    if (outlets > 1)
    {
        /* Same row as in rays.vert and spotlight_shading.frag */
        const qreal gap = 1.84 / outlets;
        const int side = qRound(qSqrt(count / outlets));
        for (int i = 0; i < outlets * side * side; i++)
        {
            const QPointF inSquare(i % side - (side - 1) / 2.0, i / side % side - (side - 1) / 2.0);
            result << QPolygonF(QVector<QPointF>{ inSquare * (0.44 * gap / (side - 1)) +
                                                  QPointF(0, (i / (side * side) - (outlets - 1) / 2.0) * gap) });
        }
        return result;
    }
    for (int i = 0; i < count; i++) // the angle of the sunflowers spreads them evenly
        result << QPolygonF(QVector<QPointF>{ onCircle(i * 137.508, 0.95 * qSqrt((i + 0.5) / count)) });
    return result;
}

QVector<QPolygonF> FixtureUtils::flowers()
{
    /* 56 LEDs in each lens of a real one. The radius of the rings is also in the shaders */
    static const QList<QPair<int, qreal>> rings = {{4, 0.026}, {9, 0.074}, {12, 0.116}, {15, 0.158}, {16, 0.2}};
    QVector<QPolygonF> result;
    for (int lens = 0; lens < 4; lens++)
        for (const QPair<int, qreal> &ring : rings)
            for (int i = 0; i < ring.first; i++)
                result << QPolygonF(QVector<QPointF>{ onCircle(360.0 * i / ring.first, ring.second) +
                                                      QPointF(0, (lens - 1.5) * 0.46) });
    return result;
}

/* One bit for each ring, from the middle: red, white, blue, green, red */
static int flowerPattern(int number, const QColor &color)
{
    if (number <= 0)
        return 0;
    if (color.isValid())
    {
        const bool r = color.red() > 127, g = color.green() > 127, b = color.blue() > 127;
        return r && g && b ? 2 : (r ? 17 : 0) | (g ? 8 : 0) | (b ? 4 : 0);
    }
    /* shortcut: the manuals only number the patterns, fill this list in their order once somebody has noted them */
    static const int patterns[] = {31, 25, 21, 12, 19, 10, 6, 29, 27, 23, 14, 1, 3, 7, 15, 16, 24, 28, 30, 18};
    return patterns[(number + 15) % 20]; // the fifth one shows everything
}

/* Sequence $number at $step: to the outside, to the inside, to the right, to the left, turning colors */
static int flowerStep(int number, int lens, int step)
{
    if (number <= 0)
        return 0;
    switch ((number - 1) % 5)
    {
        case 0: return (2 << (step % 5)) - 1;
        case 1: return 31 & ~((1 << (step % 5)) - 1);
        case 2: return step % 4 == lens ? 31 : 0;
        case 3: return step % 4 == 3 - lens ? 31 : 0;
        default: return 1 << ((step + lens) % 5);
    }
}

FlowerLook FixtureUtils::flowerLook(Fixture *fixture)
{
    static const QRegularExpression pattern("motif|pattern|cha.nement|sequence", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression moves("cha.nement|sequence|auto|chase", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression speed("speed|vitesse", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression mode("mode", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression alone("autonom|standalone|sound", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression digits("(\\d+)\\D*$");
    FlowerLook look;
    QVector<int> numbers;
    QVector<QColor> colors;
    bool moving = false, automatic = false;

    for (quint32 i = 0; i < fixture->channels(); i++)
    {
        const QLCChannel *ch = fixture->channel(i);
        const uchar value = fixture->channelValueAt(int(i));
        const QLCCapability *cap = ch->searchCapability(value);
        if (cap == nullptr)
            continue;
        if (ch->group() == QLCChannel::Maintenance && ch->name().contains(mode))
        {
            automatic = cap->name().contains(alone);
            moving = automatic || cap->name().contains(moves);
        }
        else if (ch->group() == QLCChannel::Shutter && ch->name().contains(speed))
        {
            look.interval = 400 - value * 340 / 255;
            look.noStrobe = true;
        }
        else if (ch->group() != QLCChannel::Shutter && ch->group() != QLCChannel::Intensity &&
                 ch->capabilities().count() > 1 && ch->capabilities().at(1)->name().contains(pattern))
        {
            const QRegularExpressionMatch match = digits.match(cap->name());
            numbers << (match.hasMatch() ? match.captured(1).toInt() : 0);
            colors << capabilityColor(cap);
        }
    }

    look.known = automatic || numbers.isEmpty() == false;
    look.noStrobe = look.noStrobe && moving;
    if (look.known == false)
        return look;

    /* All the sequences are back to their start after 20 steps */
    look.frames.clear();
    for (int step = 0; step < (automatic ? 100 : moving ? 20 : 1); step++)
    {
        for (int lens = 0; lens < 4; lens++)
        {
            const int circuit = numbers.isEmpty() ? 0 : lens * qMin(4, int(numbers.count())) / 4;
            look.frames << (automatic ? flowerStep(step / 20 + 1, lens, step) :
                            moving ? flowerStep(numbers.at(circuit), lens, step) :
                                     flowerPattern(numbers.at(circuit), colors.at(circuit)));
        }
    }
    return look;
}

QVector<QPolygonF> FixtureUtils::laserDrawing(const QString &name, int number)
{
    /* In the order of the numbers. The first name found wins, so the most precise ones come first */
    enum Shape { Circle, Triangle, Square, Cross, Star, Wave, Line, Dots, Spiral, HalfCircles, Fan, ShapesCount };
    static const QList<QPair<QRegularExpression, int>> names = {
        {QRegularExpression("semi|half|demi|\\barc\\b|parenth"), HalfCircles},
        {QRegularExpression("circ|cerc|round|\\brond|ellip|tunnel"), Circle},
        {QRegularExpression("triang"), Triangle},
        {QRegularExpression("squar|carr|rectang"), Square},
        {QRegularExpression("spiral"), Spiral},
        {QRegularExpression("star|toile"), Star},
        {QRegularExpression("cross|croix|- x$|^x$"), Cross},
        {QRegularExpression("wave|sinus|\\bonde|vague|zig"), Wave},
        {QRegularExpression("\\bfan\\b|ventail"), Fan},
        {QRegularExpression("line|ligne|tiret"), Line},
        {QRegularExpression("point|dot|beam|faisceau"), Dots}
    };

    const QString text = name.toLower();
    int shape = qAbs(number) % ShapesCount;
    for (const QPair<QRegularExpression, int> &item : names)
    {
        if (text.contains(item.first))
        {
            shape = item.second;
            break;
        }
    }

    QPolygonF line;
    switch (shape)
    {
        case Circle:
            for (int i = 0; i <= 48; i++)
                line << onCircle(i * 7.5);
        break;
        case Triangle:
            for (int i = 0; i <= 3; i++)
                line << onCircle(i * 120 - 90);
        break;
        case Square:
            for (int i = 0; i <= 4; i++)
                line << onCircle(i * 90 + 45);
        break;
        case Star:
            for (int i = 0; i <= 10; i++)
                line << onCircle(i * 36 - 90, i % 2 ? 0.4 : 0.95);
        break;
        case Cross:
            return { QPolygonF({ onCircle(0), onCircle(180) }), QPolygonF({ onCircle(90), onCircle(270) }) };
        case Wave:
            for (int i = 0; i <= 48; i++)
                line << QPointF(i / 24.0 - 1.0, 0.3 * qSin(i * M_PI / 8)) * 0.95;
        break;
        case Line:
            line << onCircle(180) << onCircle(0);
        break;
        case Dots:
            return rays(16);
        case Spiral:
            for (int i = 0; i <= 72; i++)
                line << onCircle(i * 15, 0.95 * i / 72);
        break;
        case HalfCircles:
        {
            QPolygonF other;
            for (int i = 0; i <= 20; i++)
            {
                line << onCircle(i * 7 - 70);
                other << onCircle(i * 7 + 110);
            }
            return { line, other };
        }
        case Fan:
        {
            QVector<QPolygonF> beams;
            for (int i = 0; i < 11; i++)
                beams << QPolygonF(QVector<QPointF>{ QPointF(i / 5.0 - 1.0, 0) * 0.95 });
            return beams;
        }
    }
    return { line };
}

LaserLook FixtureUtils::laserLook(Fixture *fixture)
{
    static const QRegularExpression speed("speed|vitesse|strob|time|dur");
    static const QRegularExpression control("mode|control|function");
    static const QRegularExpression automatic("auto|sound|\\bson\\b|music|musique|show|random|al\\Satoire");
    static const QRegularExpression pattern("pattern|motif|gobo|drawing|dessin|figure|graphic");
    static const QRegularExpression notPattern("size|taille|group|line|rotat|color|colour|couleur");
    static const QRegularExpression zoom("zoom|size|taille");
    static const QRegularExpression percents("(\\d+)\\s*%?\\D+(\\d+)\\s*%");
    static const QRegularExpression moves("mov|mouv|position|^pan\\b|^tilt\\b");
    static const QRegularExpression axisX("\\bx\\b|horiz|^pan\\b"), axisY("\\by\\b|vert|^tilt\\b");
    static const QRegularExpression turns("^rotat|\\bz\\b.*(rol|rot)|\\bz.axis|pattern rotation");
    static const QRegularExpression turning("rotation|cw|clockwise|horaire|speed|lent|slow|fast");
    static const QRegularExpression fixed("position|point|index|fixed|manual|manuel|degree|\\xb0");
    static const QRegularExpression counter("counter|anti|ccw|reverse|invers");

    LaserLook look;
    look.drawing = laserDrawing(QString(), 0);
    bool alone = false;

    for (quint32 i = 0; i < fixture->channels() && alone == false; i++)
    {
        const QLCChannel *ch = fixture->channel(i);
        const uchar value = fixture->channelValueAt(int(i));
        const QLCCapability *cap = ch->searchCapability(value);
        const QString name = ch->name().toLower().trimmed();
        const QString text = cap != nullptr ? cap->name().toLower() : QString();
        /* Automatic movements usually fill the second half of a channel */
        const bool still = cap == nullptr || cap->min() == 0 || text.contains(fixed);

        if (name.contains(speed))
            continue;

        if (name.contains(turns))
        {
            if (still || text.contains(turning) == false)
                look.angle = 360 * inRange(cap, value);
            else
            {
                look.turn = 4000;
                look.clockwise = text.contains(counter) == false;
            }
        }
        else if (name.contains(zoom))
        {
            const QRegularExpressionMatch match = percents.match(text);
            look.zoom = inRange(cap, value);
            if (match.hasMatch())
                look.zoom = (match.captured(1).toInt() + look.zoom * (match.captured(2).toInt() - match.captured(1).toInt())) / 100;
            /* shortcut: the automatic zooms and movements stay still, to be animated if somebody misses them */
            else if (still == false)
                look.zoom = 1.0;
            look.zoom = qBound(0.05, look.zoom, 1.0);
        }
        else if (name.contains(moves))
        {
            const qreal position = still ? inRange(cap, value) * 2 - 1 : 0;
            if (name.contains(axisX))
                look.aim.setX(position);
            else if (name.contains(axisY))
                look.aim.setY(position);
        }
        else if (name.contains(pattern) && name.contains(notPattern) == false)
        {
            if (isOff(cap))
                look.drawing.clear();
            else
                look.drawing = laserDrawing(text, ch->capabilities().count() > 4 ? ch->capabilities().indexOf(
                                                const_cast<QLCCapability *>(cap)) : value / 8);
        }
        else if (ch->group() == QLCChannel::Colour || name.contains(control))
        {
            if (isOff(cap))
                look.on = false;
            const QList<QColor> colors = namedColors(text);
            const QColor color = capabilityColor(cap);
            if (color.isValid() || colors.isEmpty() == false)
                look.color = color.isValid() ? color : colors.first();
            /* The laser plays by itself: it ignores the other channels */
            if (name.contains(control) && text.contains(automatic))
            {
                look.turn = 6000;
                look.on = alone = true;
            }
        }
    }

    /* Real colored channels win over the names */
    if (alone == false && fixture->rgbChannels(0).count() == 3)
    {
        look.color = headColor(fixture, 0);
        look.on = look.on && look.color.value() > 0;
    }
    return look;
}

qreal FixtureUtils::machineOutput(Fixture *fixture, bool hasLight)
{
    static const QRegularExpression throws("fog|smoke|haze|faze|fum\\Se|brouillard|\\bjet|co2|cryo|output|pump|pompe|volume|spark|"
                                           "tincelle|flam|\\bfire|\\bfeu|confetti|bubble|bulle|density|densit|d\\Sbit");
    static const QRegularExpression other("blower|ventil|dur\\S?e|duration|time|temps|interval|speed|vitesse|color|colour|couleur|"
                                          "safety|s\\Scurit|enable|heat|chauff|height|hauteur|lock|\\barm");
    const bool isFan = fixture->type() == QLCFixtureDef::Fan;
    qreal output = 0;

    /* The channels named after the machine first, then anything that looks like a level */
    for (int pass = 0; pass < 2; pass++)
    {
        bool found = false;
        for (quint32 i = 0; i < fixture->channels(); i++)
        {
            const QLCChannel *ch = fixture->channel(i);
            const QString name = ch->name().toLower();
            const bool level = ch->colour() == QLCChannel::NoColour &&
                               (ch->group() == QLCChannel::Intensity || ch->group() == QLCChannel::Effect);
            if (isFan ? pass == 0 && level == false && ch->group() != QLCChannel::Speed
                      : name.contains(other) || (name.contains("fan") && name.contains("faze") == false) ||
                        (pass == 0 ? name.contains(throws) == false : level == false))
                continue;
            found = true;
            const uchar value = fixture->channelValueAt(int(i));
            if (value > 0 && isOff(ch->searchCapability(value)) == false)
                output = qMax(output, value / 255.0);
        }
        if (found || hasLight)
            break;
    }
    return output;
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

