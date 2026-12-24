/*
  Q Light Controller Plus
  efxeditor_test.cpp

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
#include <QCheckBox>
#include <QComboBox>
#include <QMatrix4x4>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QListWidget>

#define private public
#include "efxeditor.h"
#include "efxzonedialog.h"
#undef private

#include "efxeditor_test.h"
#include "efxpatterndialog.h"
#include "genericdmxsource.h"
#include "qlcfixturemode.h"
#include "qlcfixturedef.h"
#include "qlccapability.h"
#include "qlcchannel.h"
#include "fixture.h"
#include "speeddialwidget.h"
#include "efx.h"
#include "doc.h"

void EFXEditor_Test::init()
{
    m_doc = new Doc(this);
    m_efx = new EFX(m_doc);
    m_efx->setFadeInSpeed(1000);
    m_efx->setFadeOutSpeed(2000);
    m_efx->setDuration(6234);
    QVERIFY(m_doc->addFunction(m_efx));
}

void EFXEditor_Test::cleanup()
{
    delete m_doc;
}

void EFXEditor_Test::openingKeepsSpeeds()
{
    EFXEditor editor(NULL, m_efx, m_doc);
    QCOMPARE(editor.m_fadeInSpin->value(), 1.0);
    QCOMPARE(editor.m_cycleSpin->value(), 5.23);
    QCOMPARE(editor.m_fadeOutSpin->value(), 2.0);

    // the value rounded for display must not be written back
    QCOMPARE(m_efx->duration(), uint(6234));
}

void EFXEditor_Test::spinsChangeSpeeds()
{
    EFXEditor editor(NULL, m_efx, m_doc);
    editor.m_cycleSpin->setValue(3.5);
    QCOMPARE(m_efx->loopDuration(), uint(3500));
    QCOMPARE(m_efx->duration(), uint(4500));

    editor.m_fadeOutSpin->setValue(0.7);
    QCOMPARE(m_efx->fadeOutSpeed(), uint(700));
    QCOMPARE(m_efx->loopDuration(), uint(3500));
}

void EFXEditor_Test::fadeInKeepsCycle()
{
    EFXEditor editor(NULL, m_efx, m_doc);
    // longer than the whole initial duration
    editor.m_fadeInSpin->setValue(10);
    QCOMPARE(m_efx->fadeInSpeed(), uint(10000));
    QCOMPARE(m_efx->loopDuration(), uint(5234));
}

void EFXEditor_Test::dialsAndSpinsInSync()
{
    EFXEditor editor(NULL, m_efx, m_doc);
    editor.m_speedDial->setChecked(true);
    QVERIFY(editor.m_speedDials != NULL);
    QCOMPARE(editor.m_speedDials->duration(), 5234);

    editor.m_cycleSpin->setValue(8);
    QCOMPARE(editor.m_speedDials->duration(), 8000);

    editor.slotHoldChanged(4000);
    QCOMPARE(editor.m_cycleSpin->value(), 4.0);
    QCOMPARE(m_efx->loopDuration(), uint(4000));
}

void EFXEditor_Test::infiniteCycle()
{
    m_efx->setDuration(Function::infiniteSpeed());
    EFXEditor editor(NULL, m_efx, m_doc);
    QVERIFY(editor.m_cycleSpin->isEnabled() == false);
    editor.m_fadeInSpin->setValue(3);
    QCOMPARE(m_efx->duration(), Function::infiniteSpeed());

    editor.slotHoldChanged(2000);
    QVERIFY(editor.m_cycleSpin->isEnabled());
    QCOMPARE(m_efx->loopDuration(), uint(2000));
}

void EFXEditor_Test::patterns()
{
    EFXEditor editor(NULL, m_efx, m_doc);
    QCOMPARE(editor.m_algorithmCombo->count(), EFX::algorithmList().size());
    for (int i = 0; i < editor.m_algorithmCombo->count(); i++)
        QCOMPARE(editor.m_algorithmCombo->itemText(i), EFX::algorithmList().at(i));

    // a custom pattern never drawn gets some default points
    QVERIFY(m_efx->customPoints().isEmpty());
    editor.slotAlgorithmSelected(EFX::Custom);
    QCOMPARE(m_efx->algorithm(), EFX::Custom);
    QCOMPARE(m_efx->customPoints().size(), 4);
}

void EFXEditor_Test::drawPattern()
{
    EFXPatternDialog dialog((QPolygonF()));
    dialog.resize(500, 600);
    dialog.show();
    EFXPatternArea *area = dialog.findChild<EFXPatternArea *>();
    QPushButton *ok = dialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
    QVERIFY(ok->isEnabled() == false);

    const QPoint c = area->rect().center();
    QTest::mouseClick(area, Qt::LeftButton, Qt::NoModifier, c + QPoint(-100, 0));
    QVERIFY(ok->isEnabled() == false);
    QTest::mouseClick(area, Qt::LeftButton, Qt::NoModifier, c + QPoint(100, 0));
    QVERIFY(ok->isEnabled());
    QTest::mouseClick(area, Qt::LeftButton, Qt::NoModifier, c + QPoint(0, 100));
    QCOMPARE(dialog.points().size(), 3);

    // a click on the first line inserts a point between 1 and 2
    QTest::mouseClick(area, Qt::LeftButton, Qt::NoModifier, c);
    QCOMPARE(dialog.points().size(), 4);
    QVERIFY(qAbs(dialog.points().at(1).x()) < 0.02);

    // drag it far outside of the area
    QTest::mousePress(area, Qt::LeftButton, Qt::NoModifier, c);
    QTest::mouseMove(area, c + QPoint(0, -2000));
    QTest::mouseRelease(area, Qt::LeftButton, Qt::NoModifier, c + QPoint(0, -2000));
    QCOMPARE(dialog.points().size(), 4);
    QCOMPARE(dialog.points().at(1).y(), -1.0);

    QTest::keyClick(area, Qt::Key_Down);
    QVERIFY(dialog.points().at(1).y() > -1.0);

    QTest::mouseClick(area, Qt::RightButton, Qt::NoModifier, c + QPoint(0, 100));
    QCOMPARE(dialog.points().size(), 3);
    QTest::keyClick(area, Qt::Key_Delete);
    QCOMPARE(dialog.points().size(), 3); // nothing selected anymore
}

void EFXEditor_Test::positions()
{
    QCOMPARE(EFXPatternDialog::positionName(QPointF(-1, -1)), QString("Up left"));
    QCOMPARE(EFXPatternDialog::positionName(QPointF(0.2, 0.9)), QString("Down"));

    EFXPatternDialog dialog((QPolygonF()));
    auto press = [&dialog](const QString &text)
    {
        foreach (QPushButton *button, dialog.findChildren<QPushButton *>())
            if (button->text() == text)
                button->click();
    };
    press("Left");
    press("Left"); // already there
    press("Up right");
    QCOMPARE(dialog.points(), QPolygonF({ QPointF(-1, 0), QPointF(1, -1) }));
    QListWidget *steps = dialog.findChild<QListWidget *>();
    QCOMPARE(steps->count(), 2);
    QCOMPARE(steps->item(1)->text(), QString("2. Up right"));

    /* The list selects the point in the drawing */
    steps->setCurrentRow(0);
    QCOMPARE(dialog.findChild<EFXPatternArea *>()->selected(), 0);
}

void EFXEditor_Test::liveFixtures()
{
    QLCFixtureDef *def = new QLCFixtureDef();
    def->setManufacturer("Test");
    def->setModel("Head");
    def->setType(QLCFixtureDef::MovingHead);
    QLCFixtureMode *mode = new QLCFixtureMode(def);
    const QLCChannel::Preset presets[] = { QLCChannel::PositionPan, QLCChannel::PositionTilt, QLCChannel::IntensityMasterDimmer };
    for (int i = 0; i < 3; i++)
    {
        QLCChannel *channel = new QLCChannel();
        channel->setName(QString::number(i));
        channel->setPreset(presets[i]);
        def->addChannel(channel);
        mode->insertChannel(channel, i);
    }
    QLCFixtureHead head;
    for (int i = 0; i < 3; i++)
        head.addChannel(i);
    mode->insertHead(-1, head);
    mode->cacheHeads();
    def->addMode(mode);
    Fixture *fxi = new Fixture(m_doc);
    fxi->setFixtureDefinition(def, mode);
    m_doc->addFixture(fxi);
    EFXFixture *ef = new EFXFixture(m_efx);
    ef->setHead(GroupHead(fxi->id(), 0));
    m_efx->addFixture(ef);
    m_efx->setWidth(100);

    FixtureLight light(m_doc);
    GenericDMXSource &source = light.m_source;
    auto show = [&](const QPointF &point)
    {
        light.show(m_efx, true, false, &point);
        QMap<quint32, int> values;
        foreach (const SceneValue &value, source.channels())
            values[value.channel] = value.value;
        return values;
    };
    /* Right: 127 + 100. Center of the tilt, and light */
    QCOMPARE(show(QPointF(1, 0)).value(0), 227);
    QCOMPARE(show(QPointF(1, 0)).value(1), 127);
    QCOMPARE(show(QPointF(1, 0)).value(2), 255);

    /* Values set right after a release are kept */
    source.setOutputEnabled(true);
    source.unsetAll();
    show(QPointF(1, 0));
    source.writeDMX(m_doc->masterTimer(), m_doc->inputOutputMap()->universes());
    QCOMPARE(source.channels().size(), 3);

    /* Fixtures hung the other way: only the output changes */
    m_efx->setInverted(true, false);
    QCOMPARE(show(QPointF(1, 0)).value(0), 27);
    m_efx->setXOffset(20);
    QCOMPARE(show(QPointF(1, 0)).value(0), 0);
    m_efx->setInverted(false, false);
    m_efx->setXOffset(127);

    EFXFixture *second = new EFXFixture(m_efx);
    second->setHead(GroupHead(fxi->id(), 1));
    m_efx->addFixture(second);

    /* Direction of the beam in the 3D view: the fixture is hung there, with its cables on the audience side.
     *  x is the right of the audience, y is up, z comes to the audience */
    auto beam = [](const QPointF &dmx, bool hung, bool cables)
    {
        QMatrix4x4 matrix;
        if (hung)
            matrix.rotate(cables ? 0 : 180, 0, 1, 0);
        else
            matrix.rotate(180, cables ? QVector3D(0, 0, 1) : QVector3D(1, 0, 0));
        matrix.rotate(dmx.x() * 540 / 255, 0, 1, 0);
        matrix.rotate(135 - dmx.y() * 270 / 255, 1, 0, 0);
        return matrix.mapVector(QVector3D(0, -1, 0));
    };

    /* Whatever the movement and the way the fixtures stand, the beams stay in front of them */
    for (int pose = 0; pose < 4; pose++)
    {
        const bool hung = pose & 1, cables = pose & 2;
        EFXZoneDialog dialog(m_efx, m_doc);
        dialog.m_pose->setCurrentIndex(hung);
        dialog.m_side->setCurrentIndex(cables);
        QSet<QString> shapes;
        for (int row = 0; row < dialog.m_list->count(); row++)
        {
            dialog.m_list->setCurrentRow(row);
            dialog.slotMovementSelected(row);
            QVector<QPolygonF> paths;
            m_efx->previewFixtures(paths);
            QCOMPARE(paths.count(), 2);
            QString shape;
            for (int i = 0; i < 512; i += 4)
            {
                foreach (const QPolygonF &path, paths)
                {
                    float x = path.at(i).x(), y = path.at(i).y();
                    m_efx->toFixture(&x, &y);
                    const QVector3D direction = beam(QPointF(x, y), hung, cables);
                    QVERIFY2(direction.z() > -0.01, qPrintable(QString("%1 %2 %3").arg(pose).arg(row).arg(direction.z())));
                    shape += QString("%1,%2 ").arg(qRound(x)).arg(qRound(y));
                }
            }
            shapes << shape;
        }
        QCOMPARE(shapes.count(), dialog.m_list->count()); // all different

        /* The buttons go where they say */
        dialog.slotMovementSelected(0);
        const QVector3D left = beam(m_efx->customPointToDmx(QPointF(-1, 0)), hung, cables);
        const QVector3D right = beam(m_efx->customPointToDmx(QPointF(1, 0)), hung, cables);
        const QVector3D up = beam(m_efx->customPointToDmx(QPointF(0, -1)), hung, cables);
        const QVector3D down = beam(m_efx->customPointToDmx(QPointF(0, 1)), hung, cables);
        QVERIFY(left.x() < -0.3 && right.x() > 0.3);
        QVERIFY(up.y() - down.y() > 0.4);
        QVERIFY(hung ? up.y() < 0 : down.y() > 0);

        /* A second visit finds the same settings */
        const int offsets[] = { m_efx->xOffset(), m_efx->yOffset(), m_efx->width(), m_efx->height() };
        EFXZoneDialog again(m_efx, m_doc);
        QCOMPARE(again.m_pose->currentIndex(), int(hung));
        QCOMPARE(again.m_side->currentIndex(), int(cables));
        QCOMPARE(again.m_swapped->isChecked(), false);
        QCOMPARE(m_efx->xOffset(), offsets[0]);
        QCOMPARE(m_efx->yOffset(), offsets[1]);
        QCOMPARE(m_efx->width(), offsets[2]);
        QCOMPARE(m_efx->height(), offsets[3]);

        /* Cancel restores the EFX as it was */
        again.slotMovementSelected(4);
        QCOMPARE(m_efx->fixtures().at(1)->startOffset(), 180);
        again.reject();
        QCOMPARE(m_efx->algorithm(), EFX::Circle);
        QCOMPARE(m_efx->width(), offsets[2]);
        QCOMPARE(m_efx->fixtures().at(1)->startOffset(), 0);
    }

    /* The test of the editor turns the light of the real fixtures on only if asked, and off again */
    EFXEditor editor(NULL, m_efx, m_doc);
    editor.m_testButton->click();
    QCOMPARE(editor.m_light.m_source.channelsCount(), quint32(0));
    editor.m_testLightReal->setChecked(true);
    QCOMPARE(editor.m_light.m_source.channels().first().value, uchar(255));
    editor.m_testLightReal->setChecked(false);
    QCOMPARE(editor.m_light.m_source.channelsCount(), quint32(0));
    editor.m_testLightReal->setChecked(true);
    editor.m_testButton->click();
    QCOMPARE(editor.m_light.m_source.channelsCount(), quint32(0));
    delete def;
}

void EFXEditor_Test::testLight()
{
    struct { QLCChannel::Group group; QList<QPair<int, const char*>> capabilities; int expected; } channels[] =
    {
        { QLCChannel::Pan, { { 255, "Pan" } }, -1 },
        /* A shutter that is a list of programs: open at 0 */
        { QLCChannel::Shutter, { { 69, "when pan tilt movin" }, { 79, "light on" }, { 255, "soud efects show" } }, -1 },
        { QLCChannel::Shutter, { { 9, "Shutter closed (blackout)" }, { 99, "Shutter open" }, { 255, "Strobe" } }, 54 },
        { QLCChannel::Shutter, { { 9, "Black-out" }, { 255, "Strobe" } }, -1 },
        { QLCChannel::Colour, { { 7, "1" }, { 14, "blanc" }, { 255, "auto" } }, -1 },
        { QLCChannel::Speed, { { 255, "Slow" } }, -1 },
        { QLCChannel::Gobo, { { 9, "Open" }, { 255, "auto" } }, -1 },
        { QLCChannel::Effect, { { 9, "Nothing" }, { 255, "auto" } }, -1 },
        { QLCChannel::Intensity, { { 255, "Dimmer" } }, 255 },
        { QLCChannel::Intensity, { { 7, "Closed" }, { 199, "Dimmer 0-100%" }, { 247, "Strobe" }, { 255, "Auto" } }, 199 }
    };

    QLCFixtureDef *def = new QLCFixtureDef();
    QLCFixtureMode *mode = new QLCFixtureMode(def);
    int count = 0;
    for (const auto &data : channels)
    {
        QLCChannel *channel = new QLCChannel();
        channel->setName(QString::number(count));
        channel->setGroup(data.group);
        int min = 0;
        for (const auto &range : data.capabilities)
        {
            channel->addCapability(new QLCCapability(min, range.first, range.second));
            min = range.first + 1;
        }
        def->addChannel(channel);
        mode->insertChannel(channel, count++);
    }
    def->addMode(mode);
    Fixture *fxi = new Fixture(m_doc);
    fxi->setFixtureDefinition(def, mode);
    m_doc->addFixture(fxi);
    EFX efx(m_doc);
    EFXFixture *ef = new EFXFixture(&efx);
    ef->setHead(GroupHead(fxi->id(), 0));
    efx.addFixture(ef);

    FixtureLight light(m_doc);
    light.show(&efx, false, true);
    QCOMPARE(light.m_source.channelsCount(), quint32(0));

    light.show(&efx, true, true);
    QMap<quint32, int> values;
    foreach (const SceneValue &value, light.m_source.channels())
        values[value.channel] = value.value;
    for (int i = 0; i < count; i++)
        QVERIFY2(values.value(i, -1) == channels[i].expected, qPrintable(QString("%1: %2").arg(i).arg(values.value(i, -1))));
    light.release();
    QCOMPARE(light.m_source.channelsCount(), quint32(0));
}

QTEST_MAIN(EFXEditor_Test)
