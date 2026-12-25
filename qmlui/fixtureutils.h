/*
  Q Light Controller Plus
  fixtureutils.h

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

#ifndef FIXTUREUTILS_H
#define FIXTUREUTILS_H

#include <QColor>
#include <QPointF>
#include <QVector3D>
#include <QVector>

class Doc;
class Fixture;
class QLCChannel;
class QLCCapability;
class QLCFixtureMode;
class MonitorProperties;

/** One beam of a fixture that has several of them: LED bar, spider... */
struct FixtureBeam
{
    /** Channels of the colored LEDs */
    QVector<quint32> lights;
    /** Channel with ranges of colors, or QLCChannel::invalid() */
    quint32 wheel;
    /** Index of the motor that tilts this beam, or -1 */
    int tilt;
};

struct FixtureBeams
{
    /** Empty when the fixture has only one beam */
    QVector<FixtureBeam> beams;
    QVector<quint32> tilts;
    quint32 pan;
};

class FixtureUtils final
{
public:
    FixtureUtils();

    /** Returns a unique item ID composed by the provided parameters */
    static quint32 fixtureItemID(quint32 fid, quint16 headIndex, quint16 linkedIndex);
    /** Returns a Fixture ID from the given itemID composite ID */
    static quint32 itemFixtureID(quint32 itemID);
    /** Returns the head index from the given itemID composite ID */
    static quint16 itemHeadIndex(quint32 itemID);
    /** Returns the linked index from the given itemID composite ID */
    static quint16 itemLinkedIndex(quint32 itemID);

    static QPointF item2DPosition(const MonitorProperties *monProps, int pointOfView, QVector3D pos);
    static float item2DRotation(int pointOfView, QVector3D rot);
    static QSizeF item2DDimension(const QLCFixtureMode *fxMode, int pointOfView);
    static void alignItem(QVector3D refPos, QVector3D &origPos, int pointOfView, int alignment);

    static QVector3D item3DPosition(const MonitorProperties *monProps, QPointF point, float thirdVal);

    /** Returns the first available space (in mm) for a rectangle
     * of the given width and height.
     * This method works with the monitor properties and the fixtures list */
    static QPointF available2DPosition(Doc *doc, int pointOfView, QRectF fxRect);

    /** Perform a linear blending of $b over $a with the given $mix amount */
    static QColor blendColors(QColor a, QColor b, float mix);

    /** Return the color of the head with $headIndex of $fixture.
     *  This considers: RGB / CMY / WAUVLI channels, dimmers and gel color */
    static QColor headColor(Fixture *fixture, int headIndex = 0);

    static QColor applyColorFilter(QColor source, QColor filter);

    /** Color of a range of a color channel. The text wins when the icon is missing or
     *  shows another color. Invalid if the range is not a color */
    static QColor capabilityColor(const QLCCapability *cap);

    /** Find the beams of $fixture, even if its definition doesn't declare them */
    static FixtureBeams beams(Fixture *fixture);

    /** Color of one of the beams, without the main dimmer */
    static QColor beamColor(Fixture *fixture, const FixtureBeams &beams, int index);

    /** Light level (0.0 - 1.0) given by a dimmer channel, that can also have ranges of strobe */
    static qreal dimmerLevel(const QLCChannel *ch, uchar value);

    /** QLCCapability::Preset of a range that acts on the shutter, from its preset or from its text.
     *  QLCCapability::Custom if it doesn't */
    static int shutterPreset(const QLCChannel *ch, const QLCCapability *cap);

    /** True if at least one range of $ch acts on the shutter */
    static bool hasShutter(const QLCChannel *ch);

    /** Calculate the pan/tilt speed depending on the $ch preset */
    static void positionTimings(const QLCChannel *ch, uchar value, int &panDuration, int &tiltDuration);

    /** Calculate the gobo wheel speed depending on $cap preset */
    static bool goboTiming(const QLCCapability *cap, uchar value, int &speed);

    /** Calculate the rise/fall periods for a shutter channel $ch, considering presets */
    static int shutterTimings(const QLCChannel *ch, uchar value, int &highTime, int &lowTime);
};

#endif // FIXTUREUTILS_H
