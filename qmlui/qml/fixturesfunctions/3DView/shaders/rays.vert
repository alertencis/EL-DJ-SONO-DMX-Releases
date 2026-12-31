/*
  EL DJ Sono DMX
  rays.vert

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

VS_IN_ATTRIB vec3 vertexPosition;

VS_OUT_ATTRIB vec3 fsPos;
VS_OUT_ATTRIB vec2 fsSide;
VS_OUT_ATTRIB float fsDistance;
VS_OUT_ATTRIB vec3 fsColor;

uniform mat4 viewProjectionMatrix;
uniform vec3 eyePosition;

uniform mat4 headMatrix;
uniform float headLength;
uniform float coneTopRadius;
uniform float coneBottomRadius;
uniform float coneDistCutoff;
uniform float rotation;
// a row of groups of rays, each one from its own lens
uniform int outlets;
uniform float outletGap;
uniform vec3 lightColor;
// lit rings of each lens, negative: no rings
uniform vec4 flower;
// what the light sees: the walls, the floor and the objects stop the rays
uniform sampler2D shadowTex;
uniform mat4 shadowMatrix;
uniform int useShadows;

float radius(float far)
{
    return mix(coneTopRadius, coneBottomRadius, far);
}

// which lens, counted from the middle of the row
float outlet()
{
    float last = 0.5 * float(outlets - 1);
    return outlets > 1 ? floor(vertexPosition.y * float(outlets) / 1.84 + last + 0.5) - last : 0.0;
}

// same orientation as the picture that spotlight_shading.frag draws on the floor
vec3 place(float far)
{
    float c = cos(rotation), s = sin(rotation);
    float lens = outlet();
    vec2 middle = vec2(0.0, lens * 1.84 / float(outlets));
    vec2 p = vertexPosition.xy - middle;
    p = vec2(c * p.x - s * p.y, s * p.x + c * p.y);
    // the row is a little curved, like the front of the fixture
    if (outlets > 1 && far == 0.0)
        return (headMatrix * vec4(-lens * outletGap - p.y * 0.4 * outletGap, -0.5 * headLength + outletGap * (outlets > 2 ? 0.11 + 0.2 * lens * lens : 0.0),
                                  -p.x * 0.4 * outletGap, 1.0)).xyz;
    vec2 q = -(p + middle) * radius(far);
    return (headMatrix * vec4(q.y, -0.5 * headLength - far * coneDistCutoff, q.x, 1.0)).xyz;
}

// shortcut: the end of a sheet is straight between its two sides, cut the long lines of a drawing if it shows on an edge
float reach()
{
    if (useShadows == 0)
        return 1.0;
    vec4 u = shadowMatrix * vec4(place(1.0), 1.0);
    float seen = SAMPLE_TEX2D_LOD(shadowTex, u.xy / u.w, 0.0).r;
    // back from the depth of the projection, that starts at "near", to a distance
    float near = coneDistCutoff / (coneBottomRadius / coneTopRadius - 1.0);
    float end = near + coneDistCutoff;
    float from = near * end / (end - seen * coneDistCutoff);
    return clamp((from - near) / coneDistCutoff, 0.0, 1.0);
}

// color of a point of a flower, from its distance to the middle of its lens: see FixtureUtils::flowers()
vec3 flowerColor(int lens, float distance)
{
    float ring = distance < 0.05 ? 0.0 : distance < 0.095 ? 1.0 : distance < 0.137 ? 2.0 : distance < 0.179 ? 3.0 : 4.0;
    if (mod(floor(flower[lens] / exp2(ring)), 2.0) < 0.5)
        return vec3(0.0);
    // a colored light only shows its own LEDs
    if (ring == 1.0)
        return vec3(min(lightColor.r, min(lightColor.g, lightColor.b)));
    return lightColor * (ring == 2.0 ? vec3(0.05, 0.12, 1.0) : ring == 3.0 ? vec3(0.0, 1.0, 0.2) : vec3(1.0, 0.03, 0.03));
}

void main()
{
    // 0: start of a sheet of light, 1: its end, 2 and 3: both sides of the start of a ray, 4 and 5: of its end
    float kind = vertexPosition.z;
    float far = kind == 1.0 || kind > 3.5 ? reach() : 0.0;

    fsPos = place(far);
    fsSide = vec2(0.0, 1.0);
    if (kind > 1.5)
    {
        vec3 start = place(0.0);
        float width = 0.004 + 0.016 * radius(far);
        float side = kind == 2.0 || kind == 4.0 ? -1.0 : 1.0;
        fsPos += normalize(cross(place(1.0) - start, eyePosition - start)) * side * width;
        fsSide = vec2(side * width, width);
    }
    fsColor = lightColor;
    // many rays next to each other: weaker, their colors must stay
    if (flower.x >= 0.0)
        fsColor = 0.35 * flowerColor(int(outlet() + 1.5), length(vertexPosition.xy - vec2(0.0, outlet() * 0.46)));
    fsDistance = far * coneDistCutoff;
    gl_Position = viewProjectionMatrix * vec4(fsPos, 1.0);
}
