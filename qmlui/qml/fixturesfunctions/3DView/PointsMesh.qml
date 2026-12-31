/*
  EL DJ Sono DMX
  PointsMesh.qml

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

import Qt3D.Core
import Qt3D.Render

/* Triangles made of a list of x, y, z that only the shader understands */
GeometryRenderer
{
    property var points: []

    primitiveType: GeometryRenderer.Triangles
    vertexCount: points.length / 3

    geometry: Geometry
    {
        Attribute
        {
            attributeType: Attribute.VertexAttribute
            vertexBaseType: Attribute.Float
            vertexSize: 3
            count: points.length / 3
            name: defaultPositionAttributeName
            buffer: Buffer { data: new Float32Array(points) }
        }
    }
}
