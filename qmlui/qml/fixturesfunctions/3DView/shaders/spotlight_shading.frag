/*
  Q Light Controller Plus
  spotlight_shading.frag

  Copyright (c) Eric Arnebäck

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

FS_IN_ATTRIB vec3 fsPos;

DECLARE_FRAG_COLOR

uniform mat4 viewProjectionMatrix;
uniform mat4 inverseViewProjectionMatrix;

uniform sampler2D albedoTex;
uniform sampler2D normalTex;
uniform sampler2D depthTex;

uniform vec3 lightPos;
uniform vec3 lightDir;
uniform vec3 lightColor;
uniform float lightIntensity;
uniform int useShadows;

uniform vec4 goboRotation;
uniform int goboOutlets;
// lit rings of each lens, negative: no rings
uniform vec4 flower;

uniform float coneTopRadius;
uniform float coneBottomRadius;
uniform float coneDistCutoff;

uniform mat4 lightViewMatrix;
uniform mat4 lightViewProjectionMatrix;
uniform mat4 lightProjectionMatrix;

uniform sampler2D goboTex;
uniform sampler2D shadowTex;

uniform float headLength;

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

    vec3 albedo, normal, position;

    vec4 u =  viewProjectionMatrix * vec4(fsPos, 1.0);
    vec2 uv = (u.xy / u.w) * 0.5 + vec2(0.5);
    albedo = SAMPLE_TEX2D(albedoTex, uv).rgb;
    normal = SAMPLE_TEX2D(normalTex, uv).xyz;
    float z = SAMPLE_TEX2D(depthTex, uv).r;

    vec4 temp = inverseViewProjectionMatrix * vec4(u.x / u.w, u.y / u.w, -1.0 + 2.0 * z, 1.0);
    temp.xyz = temp.xyz / temp.w;
    position = temp.xyz;

    float shadowMask = 1.0;
    if (useShadows == 1) {
        vec4 p = lightProjectionMatrix * lightViewMatrix * vec4(position.xyz, 1.0);
        float curZ = (p.z / p.w) * 0.5 + 0.5;
        float refZ = SAMPLE_TEX2D(shadowTex, ((p.xy) / p.w) * 0.5 + vec2(0.5)).r;
        shadowMask = (curZ < refZ + 0.0003 ? 1.0 : 0.0);
    }

    vec4 q = lightViewMatrix * vec4(position.xyz, 1.0);
    float r = coneTopRadius + (coneBottomRadius - coneTopRadius) * ((abs(q.z) - 0.5 * headLength) / coneDistCutoff);
    vec2 spot = (-q.xy) * (1.0 / r);
    // each group of rays turns on itself: see FixtureUtils::rays()
    vec2 middle = vec2(0.0);
    if (goboOutlets > 1)
    {
        float gap = 1.84 / float(goboOutlets), last = 0.5 * float(goboOutlets - 1);
        middle.y = (clamp(floor(spot.y / gap + last + 0.5), 0.0, 2.0 * last) - last) * gap;
    }
    vec2 tc = (mat2x2(goboRotation.x, goboRotation.y, goboRotation.z, goboRotation.w) * (spot - middle) + middle) * 0.5 + 0.5;

    vec4 gSample = SAMPLE_TEX2D(goboTex, tc.xy);
    float goboMask = gSample.a * gSample.r;

    vec3 color = lightColor;
    if (flower.x >= 0.0)
        color = flowerColor(int(clamp(floor(spot.y / 0.46 + 2.0), 0.0, 3.0)), length(spot - middle));

    vec3 finalColor = shadowMask * goboMask * color * lightIntensity * max(0, dot(normal, -lightDir)) * albedo;

    MGL_FRAG_COLOR = vec4(finalColor, 1.0);
    //MGL_FRAG_COLOR = vec4(1.0, 0.0, 0.0, 1.0);
}
