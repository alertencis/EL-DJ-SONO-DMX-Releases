/*
  Q Light Controller Plus
  LensEntity.qml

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
import Qt3D.Extras

/* Disc that takes the color of the light, in front of a head */
Entity
{
    id: lensEntity

    /* Item with lightIntensity and lightColor */
    property Entity fxItem: null
    property Layer sceneLayer: null
    property Effect sceneEffect: null
    property real lensRadius: 0.1
    property real lensY: 0

    enabled: fxItem && fxItem.lightIntensity > 0 && lensRadius > 0 ? true : false

    CylinderMesh
    {
        id: lensMesh
        radius: lensEntity.lensRadius
        length: 0.004
        rings: 2
        slices: 32
    }

    Transform
    {
        id: lensTransform
        translation: Qt.vector3d(0, lensEntity.lensY, 0)
    }

    Material
    {
        id: lensMaterial
        effect: lensEntity.sceneEffect
        parameters: [
            Parameter
            {
                name: "diffuse"
                value:
                {
                    if (!lensEntity.fxItem)
                        return Qt.rgba(0, 0, 0, 1)
                    var c = lensEntity.fxItem.lightColor
                    var i = lensEntity.fxItem.lightIntensity
                    return Qt.rgba(c.r * i, c.g * i, c.b * i, 1)
                }
            },
            Parameter { name: "specular"; value: Qt.color("black") },
            Parameter { name: "shininess"; value: 1.0 },
            Parameter { name: "bloom"; value: 1 }
        ]
    }

    components: [ lensMesh, lensTransform, lensMaterial, lensEntity.sceneLayer ]
}
