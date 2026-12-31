/*
  Q Light Controller Plus
  fixtureshape.h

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

#ifndef FIXTURESHAPE_H
#define FIXTURESHAPE_H

#include <QCoreApplication>
#include <QList>

#include "qlcfixturedef.h"

/** @addtogroup engine Engine
 * @{
 */

/** Look of a fixture in the 3D view, chosen in the Fixture Editor.
 *  It is only a detail of the type, that still tells how the fixture works */
struct FixtureShape
{
    /** What is saved in the definition, and the name of the mesh in resources/meshes/fixtures */
    const char *id;
    QLCFixtureDef::FixtureType type;
    /** Name to be translated in the QLCFixtureEditor context */
    const char *name;
    /** The light leaves the head at headLength / 2 under its origin. 0: no light */
    double headLength;
    /** Size of the lens. 0 as depth: the lens is round */
    double lensWidth;
    double lensDepth;
    /** Beam angle, when the definition doesn't tell it */
    int degrees;
    /** The mesh has the size of a real fixture, for the definitions without dimensions */
    bool realSize;
    /** Several beams can be shown when the channels allow it */
    bool severalBeams;
    /** Number of thin rays of a club effect. 0: a plain beam, -1: the drawings of a laser */
    int rays;
    /** Lenses that light and move on their own in the mesh, with the size of one lens above. 0: a single light */
    int lenses = 0;
    /** Places in a row where the thin rays leave the mesh, each one with its own group of rays, and the gap in meters */
    int outlets = 1;
    double outletGap = 0;

    static const QList<FixtureShape> &all()
    {
        /* The sizes are the ones of resources/meshes/fixtures/generate.py */
        static const QList<FixtureShape> shapes = {
            { "moving_head", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Moving head: spot"), 0.62, 0.21, 0, 15, false, false, 0 },
            { "moving_head_beam", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Moving head: beam"), 0.67, 0.26, 0, 4, false, false, 0 },
            { "moving_head_wash", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Moving head: wash"), 0.262, 0.42, 0, 30, false, false, 0 },
            { "moving_head_hybrid", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Moving head: hybrid (beam, spot, wash)"), 0.728, 0.3, 0, 12, false, false, 0 },
            { "moving_head_eye", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Moving head: big lenses (bee eye)"), 0.24, 0.45, 0, 20, false, false, 0 },
            { "moving_bar", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Moving bar"), 0.11, 0.088, 0, 6, true, true, 0, 8 },
            { "spider", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Spider (two bars)"), 0.07, 0.05, 0, 6, true, true, 0, 8 },
            { "twin_beam", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Double bar with eight beams (8BEAM)"), 0.11, 0.082, 0, 6, true, true, 0, 8 },
            { "beam_arm", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Five heads on a turning arm (Motion Beam)"), 0.104, 0.072, 0, 6, true, true, 0, 5 },
            { "moving_panel", QLCFixtureDef::MovingHead, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Moving LED panel"), 0.246, 0.44, 0.44, 10, false, true, 0 },
            { "par", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "LED PAR"), 0.352, 0.256, 0, 25, false, false, 0 },
            { "par_flat", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Flat LED PAR"), 0.08, 0.18, 0, 25, true, false, 0 },
            { "par_can", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "PAR can (PAR 56, PAR 64)"), 0.4, 0.19, 0, 20, true, false, 0 },
            { "par_doors", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "COB PAR with barn doors"), 0.17, 0.17, 0, 50, true, false, 0 },
            { "party_bar", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Set of spots on a bar (party bar)"), 0.252, 0.16, 0, 30, true, true, 0, 4 },
            { "party_derby", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Party bar with spots and derbys"), 0.252, 0.9, 0.1, 50, true, true, 32, 0, 2, 0.8 },
            { "wall_spot", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Wall spot"), 0.22, 0.068, 0, 30, true, false, 0 },
            { "uplight", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Battery uplight"), 0.15, 0.15, 0.15, 25, true, false, 0 },
            { "wall_washer", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "LED wash bar"), 0.086, 0.93, 0.04, 40, true, true, 0 },
            { "led_tube", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "LED tube"), 0.048, 0.96, 0.04, 80, true, false, 0 },
            { "uv_bar", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "UV bar (black light)"), 0.098, 0.92, 0.03, 70, true, false, 0 },
            { "flood", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Flood light"), 0.09, 0.32, 0.22, 60, true, false, 0 },
            { "pinspot", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Pinspot"), 0.12, 0.1, 0, 6, true, false, 0 },
            { "fresnel", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Fresnel (theatre)"), 0.286, 0.166, 0, 40, true, false, 0 },
            { "profile_spot", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Profile spot (theatre)"), 0.66, 0.13, 0, 25, true, false, 0 },
            { "follow_spot", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Follow spot"), 0.754, 0.17, 0, 10, true, false, 0 },
            { "blinder", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Blinder"), 0.124, 0.36, 0.36, 60, true, false, 0 },
            { "led_panel", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "LED panel (matrix blinder)"), 0.104, 0.45, 0.45, 40, true, true, 0 },
            { "sunstrip", QLCFixtureDef::ColorChanger, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Strip of lamps (sunstrip)"), 0.104, 0.94, 0.06, 30, true, true, 0 },
            { "derby", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Derby, club effect"), 0.104, 0.16, 0, 50, true, false, 20 },
            { "moonflower", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Moonflower with four lenses"), 0.216, 0.22, 0.05, 90, true, false, 224, 0, 4, 0.1226 },
            { "multi_beam", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Rotating multi-beam"), 0.23, 0.066, 0.066, 65, true, false, 57 },
            { "led_ball", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "LED ball"), 0.268, 0.05, 0, 90, true, false, 45 },
            { "roller", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Mirror barrel (roller)"), 0.214, 0.36, 0.03, 70, true, false, 24 },
            { "mirror_ball", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Mirror ball"), 0, 0, 0, 0, true, false, 0 },
            { "co2_gun", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "LED or CO2 gun"), 0.734, 0.14, 0, 15, true, false, 0 },
            { "co2_jet", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "CO2 jet"), 0, 0, 0, 0, true, false, 0 },
            { "spark", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Spark machine"), 0, 0, 0, 0, true, false, 0 },
            { "flame", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Flame machine"), 0, 0, 0, 0, true, false, 0 },
            { "confetti", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Confetti cannon"), 0, 0, 0, 0, true, false, 0 },
            { "bubble", QLCFixtureDef::Effect, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Bubble machine"), 0, 0, 0, 0, true, false, 0 },
            { "fog_jet", QLCFixtureDef::Smoke, QT_TRANSLATE_NOOP("QLCFixtureEditor", "Vertical smoke jet with LEDs"), 0.214, 0.2, 0, 20, true, false, 0 },
            { "laser", QLCFixtureDef::Laser, nullptr, 0.188, 0.02, 0.02, 40, true, false, -1 },
            { "fan", QLCFixtureDef::Fan, nullptr, 0, 0, 0, 0, true, false, 0 },
            { "other", QLCFixtureDef::Other, nullptr, 0, 0, 0, 0, true, false, 0 },
        };
        return shapes;
    }

    /** The shape with the given id, or NULL */
    static const FixtureShape *find(const QString &id)
    {
        for (const FixtureShape &shape : all())
        {
            if (id == QLatin1String(shape.id))
                return &shape;
        }
        return nullptr;
    }
};

/** @} */

#endif
