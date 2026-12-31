/*
  EL DJ Sono DMX
  EffectsFilter.qml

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

/* Draws the thin rays and the particles over the lit scene */
LayerFilter
{
    property alias frameTarget: targetSelector.target
    property GBuffer gBuffer

    RenderStateSet
    {
        /* The shaders give premultiplied colors: alpha 0 adds light, alpha 1 hides what is behind */
        renderStates: [
            BlendEquation { blendFunction: BlendEquation.Add },
            BlendEquationArguments
            {
                sourceRgb: BlendEquationArguments.One
                destinationRgb: BlendEquationArguments.OneMinusSourceAlpha
                sourceAlpha: BlendEquationArguments.Zero
                destinationAlpha: BlendEquationArguments.One
            },
            CullFace { mode: CullFace.NoCulling },
            DepthTest { depthFunction: DepthTest.Always },
            NoDepthMask { }
        ]

        RenderTargetSelector
        {
            id: targetSelector

            RenderPassFilter
            {
                matchAny: FilterKey { name: "pass"; value: "effects" }
                parameters: Parameter { name: "depthTex"; value: gBuffer ? gBuffer.depth : null }
            }
        }
    }
}
