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

    GenericDMXSource source(m_doc);
    auto show = [&](const QPointF &point)
    {
        EFXZoneDialog::showPoint(m_efx, m_doc, &source, point);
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

    /* 190 degrees out of the usual 540, and a tilt on the side of the audience */
    {
        EFXZoneDialog zone(m_efx, m_doc);
        zone.slotFacingAudience();
        QCOMPARE(m_efx->width(), 45);
        QCOMPARE(m_efx->height(), 43);
        QCOMPARE(m_efx->yOffset(), 127 + 43);
        zone.slotTurnAround();
        QCOMPARE(m_efx->yOffset(), 127 - 43);
        QVERIFY(m_efx->isTiltInverted());
        zone.reject();
        QCOMPARE(m_efx->width(), 100);
        QCOMPARE(m_efx->yOffset(), 127);
        QVERIFY(m_efx->isTiltInverted() == false);
    }

    /* One out of two does the opposite */
    EFXFixture *second = new EFXFixture(m_efx);
    second->setHead(GroupHead(fxi->id(), 1));
    m_efx->addFixture(second);
    EFXEditor editor(NULL, m_efx, m_doc);
    editor.m_isRelativeCheckbox->setChecked(true);
    editor.slotShowMovementSelected(3);
    QVERIFY(m_efx->isRelative() == false);
    QCOMPARE(m_efx->algorithm(), EFX::PanSweep);
    QCOMPARE(m_efx->fixtures().at(0)->startOffset(), 0);
    QCOMPARE(m_efx->fixtures().at(1)->startOffset(), 180);
    delete def;
}

QTEST_MAIN(EFXEditor_Test)
