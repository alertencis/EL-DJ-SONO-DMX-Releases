/*
  EL DJ Sono DMX
  MachineEntity.qml

  Added for EL DJ Sono DMX, 2026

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

import QtQuick
import Qt3D.Core
import Qt3D.Render

/* What a machine throws: smoke, CO2, sparks, flames, confetti, bubbles, wind */
Entity
{
    id: machineEntity
    objectName: "effect" // left alone by MainView3D::inspectEntity

    property Entity fxItem: null
    property Layer sceneLayer: null

    /* One of the keys below. Empty: this fixture throws nothing */
    property string kind: ""
    property vector3d nozzle
    property vector3d direction: Qt.vector3d(0, 1, 0)
    /* 0.0 - 1.0 */
    property real output: 0

    /* life: seconds, speed: m/s, drag: braking by the air, lift: m/s2, size: meters at the start and at the end,
       look: 0 cloud, 1 streak, 2 paper, 3 bubble, opaque: 0 adds light, 1 hides what is behind */
    readonly property var kinds: ({
        "smoke":    { count: 260, life: 6.0, speed: 2.0, drag: 0.7, lift: 0.10, spread: 0.22, size: Qt.vector2d(0.10, 0.75), look: 0, opaque: 1, alpha: 0.040, start: "#c4c8d0", end: "#a8acb4" },
        "haze":     { count: 200, life: 8.0, speed: 0.9, drag: 0.4, lift: 0.05, spread: 0.45, size: Qt.vector2d(0.15, 1.10), look: 0, opaque: 1, alpha: 0.015, start: "#c4c8d0", end: "#a8acb4" },
        "jet":      { count: 260, life: 1.5, speed: 11.0, drag: 1.7, lift: 0.0, spread: 0.07, size: Qt.vector2d(0.06, 0.60), look: 0, opaque: 1, alpha: 0.075, start: "#f4f8ff", end: "#d8e0ea" },
        "spark":    { count: 600, life: 0.95, speed: 6.5, drag: 0.4, lift: -7.0, spread: 0.13, size: Qt.vector2d(0.012, 0.006), look: 1, opaque: 0, alpha: 2.2, start: "#fff0c0", end: "#ff7a18" },
        "flame":    { count: 200, life: 0.65, speed: 5.5, drag: 1.2, lift: 2.0, spread: 0.06, size: Qt.vector2d(0.10, 0.30), look: 0, opaque: 0, alpha: 0.17, start: "#ffb850", end: "#ff2800" },
        "confetti": { count: 420, life: 7.0, speed: 13.0, drag: 2.0, lift: -0.30, spread: 0.32, size: Qt.vector2d(0.032, 0.032), look: 2, opaque: 1, alpha: 1.0, start: "#ffffff", end: "#ffffff" },
        "bubble":   { count: 90, life: 7.0, speed: 1.3, drag: 0.7, lift: 0.06, spread: 0.45, size: Qt.vector2d(0.030, 0.045), look: 3, opaque: 0, alpha: 0.9, start: "#a8d8ff", end: "#ffb8f0" },
        "wind":     { count: 60, life: 0.9, speed: 5.0, drag: 0.5, lift: 0.0, spread: 0.10, size: Qt.vector2d(0.008, 0.012), look: 1, opaque: 0, alpha: 0.12, start: "#dce6ff", end: "#dce6ff" }
    })
    readonly property var look: kinds[kind] || kinds["smoke"]

    /* A whole number of JavaScript would reach the shader as an integer: these ones are always decimal */
    readonly property real life: look.life
    readonly property real speed: look.speed
    readonly property real drag: look.drag
    readonly property real lift: look.lift
    readonly property real spread: look.spread
    readonly property real drawing: look.look
    readonly property real opaque: look.opaque
    readonly property real alpha: look.alpha

    enabled: kind !== "" && (output > 0 || tailAnim.running)

    /* Share of their life that the first and the last particles have reached: a cloud grows
       from the nozzle and goes away from it */
    property real front: 0
    property real tail: 0
    property bool throwing: output > 0
    /* Kept while the last particles go away */
    property real force: 0
    property real clock: 0

    onOutputChanged: if (output > 0) force = output
    onThrowingChanged:
    {
        if (throwing)
        {
            tailAnim.stop()
            tail = 0
            frontAnim.restart()
        }
        else
        {
            tailAnim.restart()
        }
    }

    NumberAnimation { id: frontAnim; target: machineEntity; property: "front"; from: 0; to: 1; duration: look.life * 1000 }
    NumberAnimation { id: tailAnim; target: machineEntity; property: "tail"; from: 0; to: 1; duration: look.life * 1000 }
    /* The clock starts again before the shader lacks precision */
    NumberAnimation on clock { running: machineEntity.enabled; from: 0; to: 840; duration: 840000; loops: Animation.Infinite }

    onKindChanged:
    {
        var points = []
        for (var i = 0; kind !== "" && i < look.count; i++)
            points.push(-1, -1, i, 1, -1, i, 1, 1, i, -1, -1, i, 1, 1, i, -1, 1, i)
        mesh.points = points
    }

    PointsMesh { id: mesh }

    EffectsMaterial
    {
        id: material
        shader: "particles"
        parameters: [
            Parameter { name: "clock"; value: machineEntity.clock },
            Parameter { name: "nozzle"; value: machineEntity.nozzle },
            Parameter { name: "direction"; value: machineEntity.direction },
            Parameter { name: "ages"; value: Qt.vector2d(machineEntity.tail, machineEntity.front) },
            Parameter { name: "force"; value: machineEntity.force },
            Parameter { name: "life"; value: machineEntity.life },
            Parameter { name: "speed"; value: machineEntity.speed },
            Parameter { name: "drag"; value: machineEntity.drag },
            Parameter { name: "lift"; value: machineEntity.lift },
            Parameter { name: "spread"; value: machineEntity.spread },
            Parameter { name: "size"; value: look.size },
            Parameter { name: "look"; value: machineEntity.drawing },
            Parameter { name: "opaque"; value: machineEntity.opaque },
            Parameter { name: "alpha"; value: machineEntity.alpha },
            Parameter { name: "startColor"; value: Qt.color(look.start) },
            Parameter { name: "endColor"; value: Qt.color(look.end) },
            Parameter { name: "ambient"; value: View3D.ambientIntensity },
            /* The LEDs around the nozzle color the smoke */
            Parameter
            {
                name: "tint"
                value: fxItem ? Qt.vector3d(fxItem.lightColor.r, fxItem.lightColor.g, fxItem.lightColor.b).times(fxItem.lightIntensity)
                              : Qt.vector3d(0, 0, 0)
            }
        ]
    }

    components: [ mesh, material, machineEntity.sceneLayer ]
}
