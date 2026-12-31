/*
  EL DJ Sono DMX
  RaysEntity.qml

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

/* The thin rays of a laser or of a club effect, crisp where the usual cone of light would be blurred */
Entity
{
    id: raysEntity
    objectName: "effect" // left alone by MainView3D::inspectEntity

    property Entity fxItem: null
    property Layer sceneLayer: null
    /* x0, y0, x1, y1 of each line, in a disc of radius 1. A line without length is a ray */
    property var lines: []

    readonly property real rotation: fxItem ? fxItem.goboRotation + fxItem.goboOffset : 0
    readonly property real intensity: fxItem ? fxItem.lightIntensity * View3D.smokeAmount : 0

    enabled: lines.length > 0 && fxItem && fxItem.lightIntensity > 0 ? true : false

    /* The third number tells what the vertex is: see rays.vert */
    onLinesChanged:
    {
        var points = []
        for (var i = 0; i < lines.length; i += 4)
        {
            var x = lines[i], y = lines[i + 1]
            if (x === lines[i + 2] && y === lines[i + 3])
                points.push(x, y, 2, x, y, 3, x, y, 4, x, y, 4, x, y, 3, x, y, 5)
            else
                points.push(x, y, 0, x, y, 1, lines[i + 2], lines[i + 3], 1)
        }
        mesh.points = points
    }

    PointsMesh { id: mesh }

    EffectsMaterial
    {
        id: material
        shader: "rays"
        parameters: [
            Parameter
            {
                name: "headMatrix"
                value:
                {
                    var m = Qt.matrix4x4()
                    if (!raysEntity.fxItem)
                        return m
                    m.translate(raysEntity.fxItem.lightPos)
                    m = m.times(raysEntity.fxItem.lightMatrix)
                    m.rotate(raysEntity.fxItem.panRotation, Qt.vector3d(0, 1, 0))
                    m.rotate(raysEntity.fxItem.tiltRotation, Qt.vector3d(1, 0, 0))
                    return m
                }
            },
            Parameter { name: "headLength"; value: fxItem ? fxItem.headLength : 0 },
            Parameter { name: "coneTopRadius"; value: fxItem ? fxItem.coneTopRadius : 0 },
            Parameter { name: "coneBottomRadius"; value: fxItem ? fxItem.coneBottomRadius : 0 },
            Parameter { name: "coneDistCutoff"; value: fxItem ? fxItem.distCutoff : 0 },
            Parameter { name: "lightIntensity"; value: raysEntity.intensity },
            Parameter { name: "lightColor"; value: fxItem ? fxItem.lightColor : Qt.rgba(0, 0, 0, 0) },
            Parameter { name: "rotation"; value: raysEntity.rotation },
            Parameter { name: "flower"; value: fxItem ? fxItem.flower : Qt.vector4d(-1, -1, -1, -1) },
            Parameter { name: "outlets"; value: fxItem ? fxItem.outlets : 1 },
            Parameter { name: "outletGap"; value: fxItem && fxItem.transform ? fxItem.outletGap * fxItem.transform.scale3D.x : 0 },
            Parameter { name: "shadowTex"; value: fxItem ? fxItem.depthTex : null },
            Parameter { name: "shadowMatrix"; value: fxItem ? fxItem.lightViewProjectionScaleAndOffsetMatrix : Qt.matrix4x4() },
            Parameter { name: "useShadows"; value: fxItem && fxItem.useShadows ? 1 : 0 }
        ]
    }

    components: [ mesh, material, raysEntity.sceneLayer ]
}
