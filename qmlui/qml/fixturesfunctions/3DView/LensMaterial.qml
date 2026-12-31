/*
  Q Light Controller Plus
  LensMaterial.qml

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

import QtQuick
import Qt3D.Render

/* Glass that takes the color of the light of its fixture */
Material
{
    id: lensMaterial

    /* Item with lightIntensity and lightColor */
    property var fxItem: null
    property Effect sceneEffect: null
    readonly property real light: fxItem ? fxItem.lightIntensity : 0

    effect: sceneEffect
    parameters: [
        Parameter
        {
            name: "diffuse"
            value:
            {
                var c = lensMaterial.fxItem ? lensMaterial.fxItem.glassColor || lensMaterial.fxItem.lightColor : Qt.rgba(0, 0, 0, 1)
                return Qt.rgba(Math.max(c.r * light, 0.1), Math.max(c.g * light, 0.12), Math.max(c.b * light, 0.15), 1)
            }
        },
        Parameter { name: "specular"; value: Qt.rgba(0.6, 0.6, 0.6, 1) },
        Parameter { name: "shininess"; value: 80.0 },
        Parameter { name: "bloom"; value: lensMaterial.light > 0 ? 1 : 0 }
    ]
}
