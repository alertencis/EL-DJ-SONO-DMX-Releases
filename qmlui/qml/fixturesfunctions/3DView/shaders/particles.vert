/*
  EL DJ Sono DMX
  particles.vert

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

VS_OUT_ATTRIB vec4 fsClip;
VS_OUT_ATTRIB vec2 fsCorner;
VS_OUT_ATTRIB vec4 fsColor;

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;

uniform vec3 nozzle;
uniform vec3 direction;
uniform vec2 ages;
uniform float clock;
uniform float force;
uniform float life;
uniform float speed;
uniform float drag;
uniform float lift;
uniform float spread;
uniform vec2 size;
uniform float look;
uniform float alpha;
uniform float opaque;
uniform float ambient;
uniform vec4 startColor;
uniform vec4 endColor;
uniform vec3 tint;

float random(float seed)
{
    return fract(sin(seed * 12.9898) * 43758.5453);
}

vec3 place(vec3 start, vec3 velocity, float t)
{
    vec3 p = start + velocity * (1.0 - exp(-drag * t)) / drag + vec3(0.0, 0.5 * lift * t * t, 0.0);
    // nothing goes through the floor
    return vec3(p.x, max(p.y, 0.02), p.z);
}

void main()
{
    float id = vertexPosition.z;
    float turns = clock / life + random(id + 0.5);
    float age = fract(turns);
    float seed = id + 0.37 * mod(floor(turns), 97.0);
    float t = age * life;

    vec3 start = (modelMatrix * vec4(nozzle, 1.0)).xyz;
    vec3 axis = normalize((modelMatrix * vec4(direction, 0.0)).xyz);
    vec3 u = normalize(cross(axis, abs(axis.y) < 0.9 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0)));
    vec3 v = cross(axis, u);
    float angle = 6.2832 * random(seed + 1.1);
    float away = spread * sqrt(random(seed + 2.3));
    vec3 velocity = (axis + (u * cos(angle) + v * sin(angle)) * away) * speed * mix(0.45, 1.0, force) * mix(0.7, 1.05, random(seed + 3.7));

    vec3 p = place(start, velocity, t);
    float wave = look == 1.0 ? 0.0 : 0.12 * age;
    p += wave * vec3(sin(t * 1.7 + seed), 0.5 * sin(t * 1.3 + seed * 2.0), cos(t * 1.5 + seed * 3.0));

    vec3 center = (viewMatrix * vec4(p, 1.0)).xyz;
    vec2 corner = vertexPosition.xy;
    float half_size = mix(size.x, size.y, look == 0.0 ? sqrt(age) : age) * mix(0.7, 1.3, random(seed + 4.9));

    vec2 offset = corner * half_size;
    if (look == 1.0)
    {
        vec2 along = center.xy - (viewMatrix * vec4(place(start, velocity, max(t - 0.02, 0.0)), 1.0)).xy;
        vec2 way = length(along) > 0.0001 ? normalize(along) : vec2(0.0, 1.0);
        offset = vec2(-way.y, way.x) * corner.x * half_size + way * corner.y * (half_size + 0.5 * length(along));
    }
    else if (look == 2.0)
    {
        float turn = seed + t * mix(1.0, 4.0, random(seed + 6.1));
        offset *= vec2(1.0, 0.25 + 0.6 * abs(cos(t * mix(2.0, 6.0, random(seed + 5.5)))));
        offset = vec2(cos(turn) * offset.x - sin(turn) * offset.y, sin(turn) * offset.x + cos(turn) * offset.y);
    }
    center.xy += offset;

    vec3 color = mix(startColor.rgb, endColor.rgb, age);
    if (look == 2.0)
        color = 0.55 + 0.45 * cos(6.2832 * (random(seed + 7.7) + vec3(0.0, 0.33, 0.67)));
    if (look == 0.0 && opaque > 0.5)
        color = color * mix(0.25, 1.0, ambient) + tint * (1.0 - age);
    fsColor = vec4(color, alpha * (look == 2.0 ? min(1.0, 12.0 * (1.0 - age)) : min(1.0, age * 12.0) * pow(1.0 - age, 0.8)));
    fsCorner = corner;
    fsClip = projectionMatrix * vec4(center, 1.0);

    // too young, too old, or not needed by a weak machine
    if (age > ages.y || age < ages.x || random(id + 8.8) > mix(0.3, 1.0, force))
        fsClip = vec4(0.0, 0.0, 2.0, 1.0);
    gl_Position = fsClip;
}
