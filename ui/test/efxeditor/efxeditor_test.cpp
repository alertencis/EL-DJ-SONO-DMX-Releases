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

#define private public
#include "efxeditor.h"
#undef private

#include "efxeditor_test.h"
#include "efxpatterndialog.h"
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

QTEST_MAIN(EFXEditor_Test)
