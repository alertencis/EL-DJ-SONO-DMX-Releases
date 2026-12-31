/*
  EL DJ Sono DMX
  rays.frag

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

FS_IN_ATTRIB vec3 fsPos;
FS_IN_ATTRIB vec2 fsSide;
FS_IN_ATTRIB float fsDistance;
FS_IN_ATTRIB vec3 fsColor;

DECLARE_FRAG_COLOR

uniform mat4 viewProjectionMatrix;
uniform sampler2D depthTex;

uniform float lightIntensity;

void main()
{
    vec4 u = viewProjectionMatrix * vec4(fsPos, 1.0);
    vec3 screen = (u.xyz / u.w) * 0.5 + vec3(0.5);
    if (screen.z > SAMPLE_TEX2D(depthTex, screen.xy).r)
        discard;

    float across = fsSide.x / fsSide.y;
    float light = (1.0 - across * across) / (1.0 + 0.09 * fsDistance + 0.01 * fsDistance * fsDistance);
    // the sheets are seen through their whole surface: weaker than a ray
    light *= fsSide.x == 0.0 && fsSide.y == 1.0 ? 0.22 : 0.6;
    MGL_FRAG_COLOR = vec4(light * lightIntensity * fsColor, 0.0);
}
