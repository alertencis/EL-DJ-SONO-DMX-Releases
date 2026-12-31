/*
  Q Light Controller Plus
  BeamBar3DItem.qml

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

import QtQuick as QQ2

import Qt3D.Core
import Qt3D.Render
import Qt3D.Extras

import org.qlcplus.classes 1.0
import "Math3DView.js" as Math3D
import "."

/* Bar with several beams: each one has its own color and its own tilt.
   The shape comes from a mesh, or it is drawn here when no mesh has the same lenses */
Entity
{
    id: fixtureEntity
    objectName: "fixture3DItem"

    property int itemID: fixtureManager.invalidFixture()
    property alias itemSource: eSceneLoader.source
    readonly property bool hasMesh: itemSource.toString() !== ""
    property bool isSelected: false
    property int headsNumber: 0
    /* The whole fixture has a single color */
    property bool oneColor: false
    property size headsLayout: Qt.size(1, 1)
    property vector3d phySize: Qt.vector3d(1, 0.3, 0.2)

    onItemIDChanged:
    {
        isSelected = contextManager.isFixtureSelected(itemID)
        if (!hasMesh)
            headsRepeater.model = headsNumber
    }

    /* From the mesh: center of the lens on the axis of its bar, distance to this axis, transform of the bar */
    property var lenses: []
    property real lensRadius: 0

    function setupMesh(armTransform, barTransforms, lensList, radius)
    {
        lensRadius = radius
        lenses = lensList
        headsNumber = lensList.length
        headsRepeater.model = headsNumber
        if (armTransform)
            armTransform.rotationY = Qt.binding(function() { return panRotation })
        for (var i = 0; i < barTransforms.length; i++)
            bindBar(barTransforms[i], getHead(lenses.findIndex(function(l) { return l.bar === i })))
    }

    function bindBar(transform, head)
    {
        transform.rotationX = Qt.binding(function() { return head.tiltRotation })
    }

    function getLensMaterial(headIndex)
    {
        return getHead(headIndex).lensMaterial
    }

    /* **************** Position properties **************** */
    property bool hasPan: false
    property real panMaxDegrees: 360
    property real tiltMaxDegrees: 180
    property bool invertedPan: false
    property bool invertedTilt: false
    property real panRotation: 0

    /* **************** Focus properties **************** */
    property real focusMinDegrees: 6
    property real focusMaxDegrees: 6
    property real distCutoff: 40.0
    property real cutoffAngle: (focusMinDegrees / 2.0) * (Math.PI / 180.0)

    /* **************** Rendering quality properties **************** */
    property bool useScattering: View3D.renderQuality !== MainView3D.LowQuality
    property bool useShadows: useScattering
    property int raymarchSteps:
    {
        switch(View3D.renderQuality)
        {
            case MainView3D.MediumQuality: return 20
            case MainView3D.HighQuality: return 40
            case MainView3D.UltraQuality: return 80
        }
        return 0
    }

    /* **************** Shape **************** */
    property real cellWidth: phySize.x / headsLayout.width
    property real cellDepth: phySize.z / headsLayout.height
    property real headRadius: hasMesh ? lensRadius * transform.scale3D.x : Math.min(cellWidth, cellDepth) * 0.42
    property real headLength: Math.min(phySize.y * 0.6, headRadius * 3.2)
    property real headY: -phySize.y * 0.12

    /* ********************* Light properties ********************* */
    property real shutterValue: sAnimator.shutterValue
    /* Center and rotation of the whole fixture */
    property vector3d rootPos: Qt.vector3d(0, 0, 0)
    property matrix4x4 rootMatrix
    property Texture2D goboTexture: Texture2D { }

    function getHead(headIndex)
    {
        return headsRepeater.objectAt(headIndex)
    }

    function setHeadLightProps(headIndex, pos, matrix)
    {
        rootPos = pos
        rootMatrix = matrix
    }

    function setHeadIntensity(headIndex, intensity)
    {
        for (var i = oneColor ? 0 : headIndex; i <= (oneColor ? headsNumber - 1 : headIndex); i++)
            getHead(i).dimmerValue = intensity
    }

    function setHeadRGBColor(headIndex, color)
    {
        for (var i = oneColor ? 0 : headIndex; i <= (oneColor ? headsNumber - 1 : headIndex); i++)
            getHead(i).lightColor = color
    }

    /* value: 0 - 255 */
    function setHeadTilt(headIndex, value)
    {
        var degrees = tiltMaxDegrees / 2 - tiltMaxDegrees * value / 255
        getHead(headIndex).tiltTo(invertedTilt ? -degrees : degrees)
    }

    /* value: 0 - 255 */
    function setPan(value)
    {
        var degrees = panMaxDegrees * value / 255
        panAnim.stop()
        panAnim.from = panRotation
        panAnim.to = invertedPan ? panMaxDegrees - degrees : degrees
        panAnim.start()
    }

    function setPositionSpeed(panDuration, tiltDuration)
    {
    }

    function setShutter(type, low, high)
    {
        sAnimator.setShutter(type, low, high)
    }

    function setZoom(value, degrees)
    {
        var angle = degrees ? value : focusMinDegrees + (focusMaxDegrees - focusMinDegrees) * value / 255
        cutoffAngle = (angle / 2.0) * (Math.PI / 180.0)
    }

    function setupScattering(sceneEntity)
    {
        if (sceneEntity.coneMesh.length !== distCutoff)
            sceneEntity.coneMesh.length = distCutoff

        for (var i = 0; i < headsNumber; i++)
            getHead(i).setupScattering(sceneEntity)
    }

    function cleanupScattering()
    {
        for (var i = 0; i < headsNumber; i++)
        {
            if (getHead(i))
                getHead(i).cleanupScattering()
        }
    }

    ShutterAnimator { id: sAnimator }

    QQ2.NumberAnimation on panRotation
    {
        id: panAnim
        running: false
        duration: 300
    }

    /* Main transform of the whole fixture item */
    property Transform transform: Transform { }

    property Layer sceneLayer
    property Effect sceneEffect

    property Material bodyMaterial:
        Material
        {
            effect: sceneEffect

            parameters: [
                Parameter { name: "diffuse"; value: Qt.rgba(0.2, 0.2, 0.22, 1) },
                Parameter { name: "specular"; value: Qt.rgba(0.4, 0.4, 0.4, 1) },
                Parameter { name: "shininess"; value: 40.0 },
                Parameter { name: "bloom"; value: 0 }
            ]
        }

    /* The center of the fixture, that the scene looks for */
    Entity
    {
        objectName: "headEntity"
        components: [ Transform { } ]
    }

    /* Fixed base */
    Entity
    {
        enabled: !fixtureEntity.hasMesh
        CuboidMesh
        {
            id: baseMesh
            xExtent: fixtureEntity.hasPan ? Math.min(phySize.x, phySize.z * 1.6) : phySize.x
            yExtent: phySize.y * 0.22
            zExtent: phySize.z
        }
        Transform { id: baseTransform; translation: Qt.vector3d(0, phySize.y * 0.39, 0) }
        components: [ baseMesh, baseTransform, fixtureEntity.bodyMaterial, fixtureEntity.sceneLayer ]
    }

    /* Everything that turns with the pan */
    Entity
    {
        id: panEntity
        enabled: !fixtureEntity.hasMesh
        Transform { id: panTransform; rotationY: fixtureEntity.panRotation }
        components: [ panTransform ]

        Entity
        {
            CuboidMesh
            {
                id: barMesh
                xExtent: phySize.x
                yExtent: phySize.y * 0.1
                zExtent: phySize.z * 0.9
            }
            Transform { id: barTransform; translation: Qt.vector3d(0, phySize.y * 0.23, 0) }
            components: [ barMesh, barTransform, fixtureEntity.bodyMaterial, fixtureEntity.sceneLayer ]
        }

        /* Plates between the heads */
        NodeInstantiator
        {
            model: fixtureEntity.headsLayout.width + 1
            delegate: Entity
            {
                CuboidMesh
                {
                    id: plateMesh
                    xExtent: fixtureEntity.cellWidth * 0.08
                    yExtent: phySize.y * 0.45
                    zExtent: phySize.z * 0.5
                }
                Transform
                {
                    id: plateTransform
                    translation: Qt.vector3d((index - fixtureEntity.headsLayout.width / 2) * fixtureEntity.cellWidth * 0.98, 0, 0)
                }
                components: [ plateMesh, plateTransform, fixtureEntity.bodyMaterial, fixtureEntity.sceneLayer ]
            }
        }
    }

    NodeInstantiator
    {
        id: headsRepeater

        onObjectAdded: (index) =>
        {
            if (index === fixtureEntity.headsNumber - 1 && !fixtureEntity.hasMesh)
                View3D.initializeFixture(itemID, fixtureEntity, null)
        }

        delegate: Entity
        {
            id: headEntity

            property real dimmerValue: 0
            property real lightIntensity: dimmerValue * fixtureEntity.shutterValue
            property color lightColor: Qt.rgba(0, 0, 0, 1)

            /* From the center of the bar, before any rotation */
            property vector3d offset:
                hasMesh ? lenses[index].center.times(fixtureEntity.transform.scale3D.x) :
                Qt.vector3d((index % headsLayout.width - (headsLayout.width - 1) / 2) * cellWidth, headY,
                            (Math.floor(index / headsLayout.width) - (headsLayout.height - 1) / 2) * cellDepth)
            property Material lensMaterial: LensMaterial { fxItem: headEntity }

            /* ****** Same names as in Fixture3DItem, for the effects ***** */
            property real panRotation: fixtureEntity.panRotation
            property real tiltRotation: 0
            property matrix4x4 lightMatrix: fixtureEntity.rootMatrix
            property vector3d lightPos: fixtureEntity.rootPos.plus(turned(offset, 0))
            property vector3d lightDir: turned(Qt.vector3d(0, -1, 0), tiltRotation)
            property int raymarchSteps: fixtureEntity.raymarchSteps
            property real cutoffAngle: fixtureEntity.cutoffAngle
            property real distCutoff: fixtureEntity.distCutoff
            property real headLength: hasMesh ? lenses[index].length * 2 * fixtureEntity.transform.scale3D.x : fixtureEntity.headLength
            property real coneTopRadius: fixtureEntity.headRadius * 0.8
            property real coneBottomRadius: distCutoff * Math.tan(cutoffAngle) + coneTopRadius
            property Texture2D goboTexture: fixtureEntity.goboTexture
            property real goboRotation: 0
            property matrix4x4 lightViewMatrix:
                Math3D.getLightViewMatrix(lightMatrix, panRotation, tiltRotation, lightPos)
            property matrix4x4 lightProjectionMatrix:
                Math3D.getLightProjectionMatrix(distCutoff, coneBottomRadius, coneTopRadius, headLength, cutoffAngle)
            property matrix4x4 lightViewProjectionMatrix: lightProjectionMatrix.times(lightViewMatrix)
            property matrix4x4 lightViewProjectionScaleAndOffsetMatrix:
                Math3D.getLightViewProjectionScaleOffsetMatrix(lightViewProjectionMatrix)

            readonly property Layer spotlightShadingLayer: Layer { }
            readonly property Layer outputDepthLayer: Layer { }
            readonly property Layer spotlightScatteringLayer: Layer { }

            property Texture2D depthTex:
                Texture2D
                {
                    width: 512
                    height: 512
                    format: Texture.D32F
                    generateMipMaps: false
                    magnificationFilter: Texture.Nearest
                    minificationFilter: Texture.Nearest
                    wrapMode
                    {
                        x: WrapMode.ClampToEdge
                        y: WrapMode.ClampToEdge
                    }
                }

            property RenderTarget shadowMap:
                RenderTarget
                {
                    attachments: [
                        RenderTargetOutput
                        {
                            attachmentPoint: RenderTargetOutput.Depth
                            texture: depthTex
                        }
                    ] // attachments
                }

            function turned(v, tilt)
            {
                var m = Qt.matrix4x4().times(lightMatrix)
                m.rotate(panRotation, Qt.vector3d(0, 1, 0))
                m.rotate(tilt, Qt.vector3d(1, 0, 0))
                return m.times(Qt.vector4d(v.x, v.y, v.z, 0)).toVector3d()
            }

            function tiltTo(degrees)
            {
                tiltAnim.stop()
                tiltAnim.from = tiltRotation
                tiltAnim.to = degrees
                tiltAnim.start()
            }

            function setupScattering(sceneEntity)
            {
                var cones = [shadingCone, scatteringCone, outDepthCone]
                shadingCone.coneEffect = sceneEntity.spotlightShadingEffect
                scatteringCone.coneEffect = sceneEntity.spotlightScatteringEffect
                outDepthCone.coneEffect = sceneEntity.outputFrontDepthEffect
                for (var i = 0; i < cones.length; i++)
                {
                    cones[i].parent = sceneEntity
                    cones[i].spotlightConeMesh = sceneEntity.coneMesh
                }
            }

            function cleanupScattering()
            {
                if (shadingCone)
                    shadingCone.destroy()
                if (scatteringCone)
                    scatteringCone.destroy()
                if (outDepthCone)
                    outDepthCone.destroy()
            }

            QQ2.NumberAnimation on tiltRotation
            {
                id: tiltAnim
                running: false
                duration: 300
            }

            SpotlightConeEntity { id: shadingCone; coneLayer: spotlightShadingLayer; fxEntity: headEntity }
            SpotlightConeEntity { id: scatteringCone; coneLayer: spotlightScatteringLayer; fxEntity: headEntity }
            SpotlightConeEntity { id: outDepthCone; coneLayer: outputDepthLayer; fxEntity: headEntity }

            LensEntity
            {
                fxItem: fixtureEntity.hasMesh ? null : headEntity
                sceneLayer: fixtureEntity.sceneLayer
                sceneEffect: fixtureEntity.sceneEffect
                lensRadius: fixtureEntity.headRadius * 0.86
                lensY: -fixtureEntity.headLength / 2
            }

            CylinderMesh
            {
                id: headMesh
                radius: fixtureEntity.headRadius
                length: fixtureEntity.headLength * 0.99
                rings: 2
                slices: 32
            }

            Transform
            {
                id: headTransform
                matrix:
                {
                    var m = Qt.matrix4x4()
                    m.rotate(headEntity.panRotation, Qt.vector3d(0, 1, 0))
                    m.translate(headEntity.offset)
                    m.rotate(headEntity.tiltRotation, Qt.vector3d(1, 0, 0))
                    return m
                }
            }

            components: fixtureEntity.hasMesh ? [] : [ headMesh, headTransform, fixtureEntity.bodyMaterial, fixtureEntity.sceneLayer ]
        }
    }

    SceneLoader
    {
        id: eSceneLoader

        onStatusChanged: (status) =>
        {
            if (status === SceneLoader.Ready)
                View3D.initializeFixture(itemID, fixtureEntity, eSceneLoader)
        }
    }

    components: [ eSceneLoader, transform ]
}
