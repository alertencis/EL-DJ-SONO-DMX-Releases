/*
  Q Light Controller Plus
  colortool_test.h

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

#ifndef COLORTOOL_TEST_H
#define COLORTOOL_TEST_H

#include <QObject>

#include "qlcchannel.h"

class SceneEditor;
class Scene;
class Doc;

class ColorTool_Test final : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void loadFilters();
    void palettes();
    void rgbwauv();
    void cancelRestores();
    void cmy();
    void whiteOnly();
    void colorNames();
    void allColors();
    void matrixGroup();

private:
    /** Create a scene using a fixture with a dimmer and the given colours */
    void createScene(const QList<QLCChannel::PrimaryColour> &colours);

    /** Get the value of a channel in the scene, -1 when it is not enabled */
    int value(quint32 channel) const;

private:
    Doc *m_doc;
    Scene *m_scene;
    SceneEditor *m_editor;
};

#endif
