/*
  Q Light Controller Plus
  colortool_test.cpp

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

#include <QtTest>
#include <QColorDialog>
#include <QListWidget>
#include <QTabWidget>
#include <QSpinBox>
#include <QTemporaryDir>

#define private public
#include "sceneeditor.h"
#include "colortooldialog.h"
#include "rgbmatrixeditor.h"
#undef private

#include "colortool_test.h"
#include "palettegenerator.h"
#include "qlccapability.h"
#include "fixturegroup.h"
#include "rgbmatrix.h"
#include "qlcfixturemode.h"
#include "qlcfixturedef.h"
#include "qlcpalette.h"
#include "fixture.h"
#include "scene.h"
#include "doc.h"

void ColorTool_Test::init()
{
    m_doc = new Doc(this);
    m_scene = NULL;
    m_editor = NULL;
}

void ColorTool_Test::cleanup()
{
    delete m_editor;
    delete m_doc;
}

void ColorTool_Test::createScene(const QList<QLCChannel::PrimaryColour> &colours)
{
    QLCFixtureDef *def = new QLCFixtureDef();
    def->setManufacturer("Test");
    def->setModel("Color");
    QLCFixtureMode *mode = new QLCFixtureMode(def);
    mode->setName("Mode");
    def->addMode(mode);

    QLCChannel *dimmer = new QLCChannel();
    dimmer->setName("Dimmer");
    dimmer->setGroup(QLCChannel::Intensity);
    def->addChannel(dimmer);
    mode->insertChannel(dimmer, 0);
    for (int i = 0; i < colours.count(); i++)
    {
        QLCChannel *ch = new QLCChannel();
        ch->setName(QString("Color %1").arg(i));
        ch->setGroup(QLCChannel::Intensity);
        ch->setColour(colours.at(i));
        def->addChannel(ch);
        mode->insertChannel(ch, i + 1);
    }

    Fixture *fxi = new Fixture(m_doc);
    fxi->setFixtureDefinition(def, mode);
    QVERIFY(m_doc->addFixture(fxi));

    m_scene = new Scene(m_doc);
    m_scene->setValue(fxi->id(), 0, 200);
    m_scene->setValue(fxi->id(), 1, 10);
    QVERIFY(m_doc->addFunction(m_scene));

    m_editor = new SceneEditor(NULL, m_scene, m_doc, true);
    m_editor->m_tab->setCurrentIndex(m_editor->m_fixtureFirstTabIndex);
}

int ColorTool_Test::value(quint32 channel) const
{
    const quint32 id = m_doc->fixtures().first()->id();
    return m_scene->checkValue(SceneValue(id, channel)) ? m_scene->value(id, channel) : -1;
}

void ColorTool_Test::loadFilters()
{
    QTemporaryDir dir;
    QFile file(dir.filePath("mine.qxcf"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("<?xml version='1.0' encoding='UTF-8'?><!DOCTYPE ColorFilters>"
               "<ColorFilters><Creator><Name>Somebody</Name></Creator><Name>Mine</Name>"
               "<Color RGB='#102030' Name='One'/><Color WAUV='#405060' Name='Two'/>"
               "<Color RGB='wrong' Name='Three'/><Color RGB='#FFFFFF'/></ColorFilters>");
    file.close();

    QString name;
    const QList<ColorToolDialog::Filter> list = ColorToolDialog::loadFilters(file.fileName(), name);
    QCOMPARE(name, QString("Mine"));
    QCOMPARE(list.count(), 2);
    QCOMPARE(list.at(0).rgb, QColor(0x10, 0x20, 0x30));
    QVERIFY(list.at(0).wauv.isValid() == false);
    QCOMPARE(list.at(1).wauv, QColor(0x40, 0x50, 0x60));

    QVERIFY(ColorToolDialog::loadFilters(dir.filePath("missing.qxcf"), name).isEmpty());
}

void ColorTool_Test::palettes()
{
    ColorToolDialog dialog(m_doc, ColorToolDialog::RGB | ColorToolDialog::White, QColor(1, 2, 3), QColor(4, 5, 6));
    QCOMPARE(dialog.rgb(), QColor(1, 2, 3));
    QCOMPARE(dialog.wauv(), QColor(4, 5, 6));

    dialog.addPalette("Mine");
    QCOMPARE(m_doc->palettes().count(), 1);
    QCOMPARE(m_doc->palettes().first()->rgbValue(), QColor(1, 2, 3));
    QCOMPARE(m_doc->palettes().first()->wauvValue(), QColor(4, 5, 6));
    QVERIFY(m_doc->isModified());

    // a new dialog lists it, and gives everything in a single notification
    ColorToolDialog other(m_doc, ColorToolDialog::RGB, QColor(), QColor());
    QCOMPARE(other.m_paletteList->count(), 1);
    QSignalSpy spy(&other, SIGNAL(colorChanged(QColor,QColor)));
    emit other.m_paletteList->itemClicked(other.m_paletteList->item(0));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(other.rgb(), QColor(1, 2, 3));
    QCOMPARE(other.wauv(), QColor(4, 5, 6));
}

void ColorTool_Test::rgbwauv()
{
    createScene({ QLCChannel::Red, QLCChannel::Green, QLCChannel::Blue,
                  QLCChannel::White, QLCChannel::Amber, QLCChannel::UV });
    QCOMPARE(m_editor->colorChannels().count(), 6);

    QTimer::singleShot(0, this, []()
    {
        ColorToolDialog *dialog = qobject_cast<ColorToolDialog*>(QApplication::activeModalWidget());
        QVERIFY(dialog != NULL);
        QCOMPARE(dialog->rgb(), QColor(10, 0, 0));
        dialog->setColor(QColor(100, 50, 25), QColor(0, 0, 7));
        dialog->accept();
    });
    m_editor->slotColorTool();

    QCOMPARE(value(0), 200);
    QCOMPARE(value(1), 100);
    QCOMPARE(value(2), 50);
    QCOMPARE(value(3), 25);
    QCOMPARE(value(4), -1); // not used: not added to the scene
    QCOMPARE(value(5), -1);
    QCOMPARE(value(6), 7);
}

void ColorTool_Test::cancelRestores()
{
    createScene({ QLCChannel::Red, QLCChannel::Green, QLCChannel::Blue, QLCChannel::White });

    QTimer::singleShot(0, this, [this]()
    {
        ColorToolDialog *dialog = qobject_cast<ColorToolDialog*>(QApplication::activeModalWidget());
        QVERIFY(dialog != NULL);
        dialog->setColor(QColor(100, 50, 25), QColor(9, 0, 0));
        QCOMPARE(value(4), 9); // applied live
        // ESC in the embedded color dialog closes everything
        dialog->m_picker->reject();
    });
    m_editor->slotColorTool();

    QCOMPARE(value(1), 10);
    QCOMPARE(value(2), -1);
    QCOMPARE(value(3), -1);
    QCOMPARE(value(4), -1);
}

void ColorTool_Test::cmy()
{
    createScene({ QLCChannel::Cyan, QLCChannel::Magenta, QLCChannel::Yellow });

    QTimer::singleShot(0, this, []()
    {
        ColorToolDialog *dialog = qobject_cast<ColorToolDialog*>(QApplication::activeModalWidget());
        QVERIFY(dialog != NULL);
        QCOMPARE(dialog->rgb(), QColor(245, 255, 255));
        dialog->setColor(QColor(100, 0, 255), QColor());
        dialog->accept();
    });
    m_editor->slotColorTool();

    QCOMPARE(value(1), 155);
    QCOMPARE(value(2), 255);
    QCOMPARE(value(3), 0);
}

void ColorTool_Test::whiteOnly()
{
    createScene({ QLCChannel::White });
    QCOMPARE(m_editor->colorChannels().count(), 1);

    ColorToolDialog dialog(m_doc, ColorToolDialog::White, QColor(), QColor());
    QVERIFY(dialog.m_picker->isHidden());
    QVERIFY(dialog.m_wauvSpins[0]->isHidden() == false);
    QVERIFY(dialog.m_wauvSpins[1]->isHidden());
}

void ColorTool_Test::colorNames()
{
    typedef PaletteGenerator P;
    QCOMPARE(P::colorFromText("Open (White) - No function"), P::White);
    QCOMPARE(P::colorFromText("RED"), P::Red);
    QCOMPARE(P::colorFromText("Couleur 1 (Vert)"), P::Green);
    QCOMPARE(P::colorFromText("bleu ciel "), P::Cyan);
    QCOMPARE(P::colorFromText(QString::fromUtf8("Bleu fonc\xC3\xA9")), P::Blue);
    QCOMPARE(P::colorFromText("vert claire"), P::Green);
    QCOMPARE(P::colorFromText("Blanc + Violet"), P::NoColor);
    QCOMPARE(P::colorFromText("Automatique Lent Couleur 2 (Bleu)"), P::NoColor);
    QCOMPARE(P::colorFromText("Couleur 5"), P::NoColor);
}

void ColorTool_Test::allColors()
{
    createScene({ QLCChannel::Red, QLCChannel::Green, QLCChannel::Blue, QLCChannel::White, QLCChannel::Amber });
    const quint32 led = m_doc->fixtures().first()->id();

    QLCFixtureDef *def = new QLCFixtureDef();
    def->setManufacturer("Test");
    def->setModel("Wheel");
    QLCFixtureMode *mode = new QLCFixtureMode(def);
    mode->setName("Mode");
    def->addMode(mode);
    QLCChannel *wheel = new QLCChannel();
    wheel->setName("Wheel");
    wheel->setGroup(QLCChannel::Colour);
    wheel->addCapability(new QLCCapability(0, 9, "Blanc"));
    wheel->addCapability(new QLCCapability(10, 19, "Rouge + Bleu"));
    wheel->addCapability(new QLCCapability(20, 29, "Rouge fonce"));
    wheel->addCapability(new QLCCapability(30, 39, "Rouge"));
    def->addChannel(wheel);
    mode->insertChannel(wheel, 0);
    Fixture *fxi = new Fixture(m_doc);
    fxi->setName("Wheel");
    fxi->setAddress(100);
    fxi->setFixtureDefinition(def, mode);
    QVERIFY(m_doc->addFixture(fxi));

    const int before = m_doc->functions().count();
    const QMap<QString, QStringList> missing = PaletteGenerator::createColorScenes(m_doc);
    QCOMPARE(m_doc->functions().count(), before + int(PaletteGenerator::ColorCount));
    QCOMPARE(missing.keys(), QStringList() << "Wheel");
    QCOMPARE(missing["Wheel"].count(), int(PaletteGenerator::ColorCount) - 2);

    QHash<QString, Scene*> scenes;
    foreach (Function *f, m_doc->functions())
        scenes[f->name()] = qobject_cast<Scene*>(f);

    Scene *red = scenes["Color Red"];
    QVERIFY(red != NULL);
    QCOMPARE(int(red->value(led, 1)), 255);
    QCOMPARE(int(red->value(led, 2)), 0);
    QCOMPARE(int(red->value(fxi->id(), 0)), 34);
    // the dimmer is not touched
    QVERIFY(red->checkValue(SceneValue(led, 0)) == false);

    Scene *white = scenes["Color White"];
    QCOMPARE(int(white->value(led, 1)), 0);
    QCOMPARE(int(white->value(led, 4)), 255);
    QCOMPARE(int(white->value(led, 5)), 0);

    // a second time: nothing is duplicated nor overwritten, new fixtures are added
    red->setValue(led, 1, 200);
    red->removeFixture(fxi->id());
    foreach (const SceneValue &value, red->values())
        if (value.fxi == fxi->id())
            red->unsetValue(value.fxi, value.channel);
    PaletteGenerator::createColorScenes(m_doc);
    QCOMPARE(m_doc->functions().count(), before + int(PaletteGenerator::ColorCount));
    QCOMPARE(int(red->value(led, 1)), 200);
    QCOMPARE(int(red->value(fxi->id(), 0)), 34);
}

void ColorTool_Test::matrixGroup()
{
    createScene({ QLCChannel::Red, QLCChannel::Green, QLCChannel::Blue });
    RGBMatrix *matrix = new RGBMatrix(m_doc);
    QVERIFY(m_doc->addFunction(matrix));
    RGBMatrixEditor editor(NULL, matrix, m_doc);

    // None and the entry to create a group
    QCOMPARE(editor.m_fixtureGroupCombo->count(), 2);
    editor.slotFixtureGroupActivated(1);

    QCOMPARE(m_doc->fixtureGroups().count(), 1);
    QCOMPARE(m_doc->fixtureGroups().first()->headList().count(), 1);
    QCOMPARE(matrix->fixtureGroup(), m_doc->fixtureGroups().first()->id());
    QCOMPARE(editor.m_fixtureGroupCombo->currentIndex(), 1);
}

QTEST_MAIN(ColorTool_Test)
