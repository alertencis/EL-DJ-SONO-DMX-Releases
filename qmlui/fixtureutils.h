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
#include <QPolygonF>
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
};

struct FixtureBeams
{
    /** Empty when the fixture has only one beam */
    QVector<FixtureBeam> beams;
    QVector<quint32> tilts;
    quint32 pan;
};

/** What a laser draws */
struct LaserLook
{
    bool on = true;
    QColor color = Qt::green;
    /** Lines in a disc of radius 1. A single point is a ray */
    QVector<QPolygonF> drawing;
    /** Size of the drawing, 0.0 - 1.0 */
    qreal zoom = 1.0;
    /** Where it points to, -1.0 - 1.0 */
    QPointF aim;
    /** Fixed rotation in degrees */
    qreal angle = 0;
    /** Duration of a turn in milliseconds, 0: it doesn't turn */
    int turn = 0;
    bool clockwise = true;
};

/** What a flower effect with four lenses shows: each lens has rings of points, from its middle
 *  red, white, blue, green and red */
struct FlowerLook
{
    /** False when no channel chooses the rings: they all light with the color of the fixture */
    bool known = false;
    /** The lit rings of the four lenses, one bit for each ring, for each step of the animation */
    QVector<int> frames = {31, 31, 31, 31};
    /** Milliseconds between two steps */
    int interval = 200;
    /** The channel of the strobe is the one of the speed for now */
    bool noStrobe = false;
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

    /** FixtureShape::id of the well known models, empty for the others */
    static QString shapeOfModel(const QString &model);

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

    /** Read the channels of a laser */
    static LaserLook laserLook(Fixture *fixture);

    /** The drawing of a laser from its name, or from its number when the name doesn't tell it */
    static QVector<QPolygonF> laserDrawing(const QString &name, int number);

    /** $count rays spread in a disc of radius 1, or in a small square for each one of the $outlets */
    static QVector<QPolygonF> rays(int count, int outlets = 1);

    /** The points of a flower effect with four lenses, in a disc of radius 1 */
    static QVector<QPolygonF> flowers();

    /** Read the channels of a flower effect with four lenses */
    static FlowerLook flowerLook(Fixture *fixture);

    /** How much a machine (smoke, CO2, sparks...) throws now: 0.0 - 1.0.
     *  $hasLight: its dimmer may be the one of its LEDs */
    static qreal machineOutput(Fixture *fixture, bool hasLight);

    /** Calculate the rise/fall periods for a shutter channel $ch, considering presets */
    static int shutterTimings(const QLCChannel *ch, uchar value, int &highTime, int &lowTime);
};

#endif // FIXTUREUTILS_H
