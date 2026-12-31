/*
  EL DJ Sono DMX
  particles.frag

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

FS_IN_ATTRIB vec4 fsClip;
FS_IN_ATTRIB vec2 fsCorner;
FS_IN_ATTRIB vec4 fsColor;

DECLARE_FRAG_COLOR

uniform sampler2D depthTex;
uniform float look;
uniform float opaque;

void main()
{
    vec3 screen = (fsClip.xyz / fsClip.w) * 0.5 + vec3(0.5);
    if (screen.z > SAMPLE_TEX2D(depthTex, screen.xy).r)
        discard;

    float r = length(fsCorner);
    float a = fsColor.a;
    if (look == 0.0)
        a *= pow(max(0.0, 1.0 - r * r), 1.5);
    else if (look == 1.0)
        a *= max(0.0, 1.0 - abs(fsCorner.x)) * max(0.0, 1.0 - abs(fsCorner.y));
    else if (look == 3.0)
        a *= r > 1.0 ? 0.0 : 0.08 + pow(r, 8.0) + (distance(fsCorner, vec2(-0.35, 0.4)) < 0.16 ? 0.9 : 0.0);
    MGL_FRAG_COLOR = vec4(fsColor.rgb * a, a * opaque);
}
