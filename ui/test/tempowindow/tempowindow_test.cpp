/*
  Q Light Controller Plus
  tempowindow_test.cpp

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

#include <QListWidget>
#include <QTreeWidget>
#include <QComboBox>
#include <QtTest>

#define private public
#include "tempowindow.h"
#include "chaserrunner.h"
#undef private

#include "tempowindow_test.h"
#include "inputoutputmap.h"
#include "mastertimer.h"
#include "collection.h"
#include "chaser.h"
#include "scene.h"
#include "fixture.h"
#include "efx.h"
#include "doc.h"

void TempoWindow_Test::init()
{
    m_doc = new Doc(this);
    m_doc->inputOutputMap()->setBeatGeneratorType(InputOutputMap::Internal);
    m_doc->inputOutputMap()->setBpmNumber(120);
}

void TempoWindow_Test::cleanup()
{
    delete m_doc;
}

void TempoWindow_Test::tappedBpm()
{
    QCOMPARE(TempoWindow::tappedBpm(QList<qint64>()), 0);
    QCOMPARE(TempoWindow::tappedBpm(QList<qint64>() << 500), 0);
    QCOMPARE(TempoWindow::tappedBpm(QList<qint64>() << 500 << 500), 120);
    QCOMPARE(TempoWindow::tappedBpm(QList<qint64>() << 460 << 478), 128);
    QCOMPARE(TempoWindow::tappedBpm(QList<qint64>() << 0 << 0), 0);
}

void TempoWindow_Test::tap()
{
    m_doc->inputOutputMap()->setBeatGeneratorType(InputOutputMap::Plugin);
    TempoWindow window(NULL, m_doc);
    for (int i = 0; i < 5; i++)
    {
        window.slotTap();
        QTest::qWait(300);
    }
    /* A tap takes the tempo by hand, whatever the source was */
    QCOMPARE(m_doc->inputOutputMap()->beatGeneratorType(), InputOutputMap::Internal);
    const int bpm = m_doc->inputOutputMap()->bpmNumber();
    QVERIFY2(bpm > 160 && bpm <= 201, qPrintable(QString::number(bpm)));
}

void TempoWindow_Test::beats()
{
    Chaser *chaser = new Chaser(m_doc);
    m_doc->addFunction(chaser);
    chaser->setDuration(0);
    QCOMPARE(TempoWindow::beats(chaser), uint(0));

    TempoWindow::setBeats(chaser, 4000);
    QCOMPARE(chaser->tempoType(), Function::Beats);
    QCOMPARE(TempoWindow::beats(chaser), uint(4000));

    /* Back to seconds, at the same speed */
    TempoWindow::setBeats(chaser, 0);
    QCOMPARE(chaser->tempoType(), Function::Time);
    QCOMPARE(chaser->duration(), uint(2000));
}

void TempoWindow_Test::efxFadeIn()
{
    EFX *efx = new EFX(m_doc);
    m_doc->addFunction(efx);
    efx->setFadeInSpeed(1000);
    efx->setDuration(5000);
    QCOMPARE(efx->loopDuration(), uint(4000));

    /* One turn = 8 beats, without the fade in */
    TempoWindow::setBeats(efx, 8000);
    QCOMPARE(TempoWindow::beats(efx), uint(8000));
    QCOMPARE(efx->loopDuration(), uint(4000));
    m_doc->inputOutputMap()->setBpmNumber(60);
    QCOMPARE(efx->loopDuration(), uint(8000));
}

void TempoWindow_Test::chaserFades()
{
    Scene *scene = new Scene(m_doc);
    m_doc->addFunction(scene);
    Chaser *chaser = new Chaser(m_doc);
    m_doc->addFunction(chaser);
    chaser->addStep(ChaserStep(scene->id()));
    chaser->setFadeInMode(Chaser::Common);
    chaser->setFadeInSpeed(1000);
    TempoWindow::setBeats(chaser, 4000);

    /* 1 second is now 2 beats, but the scene still wants ms */
    QCOMPARE(chaser->fadeInSpeed(), uint(2000));
    ChaserRunner runner(m_doc, chaser);
    QCOMPARE(runner.stepFadeIn(0), uint(1000));
    QCOMPARE(runner.stepFadeOut(0), Function::defaultSpeed());
}

void TempoWindow_Test::autoMode()
{
    Chaser *chaser = new Chaser(m_doc);
    chaser->setName(TempoWindow::tr("Auto mode"));
    m_doc->addFunction(chaser);
    for (int i = 0; i < 3; i++)
    {
        Scene *scene = new Scene(m_doc);
        m_doc->addFunction(scene);
        chaser->addStep(ChaserStep(scene->id()));
    }

    EFX *efx = new EFX(m_doc);
    m_doc->addFunction(efx);

    TempoWindow window(NULL, m_doc);
    window.show();
    /* The auto mode of the older projects */
    QListWidget *steps = window.m_layers[TempoWindow::Effects].steps;
    QCOMPARE(steps->count(), 3);
    /* The auto mode is not an effect of the list, and scenes have no speed */
    QCOMPARE(window.m_effects->topLevelItemCount(), 1);

    steps->setCurrentRow(1);
    window.removeSteps(TempoWindow::Effects);
    QCOMPARE(chaser->stepsCount(), 2);

    QComboBox *beats = window.m_layers[TempoWindow::Effects].beats;
    beats->setCurrentIndex(beats->findData(1000));
    window.updateOptions(TempoWindow::Effects);
    QCOMPARE(chaser->duration(), uint(1000));

    /* Empty scenes do nothing: only the movement is added, and once */
    QCOMPARE(window.fill(), QList<int>() << 0 << 1 << 0);
    QCOMPARE(window.fill(), QList<int>() << 0 << 0 << 0);
    Collection *mode = window.autoMode();
    QVERIFY(mode != NULL);
    QCOMPARE(mode->functions().count(), 2);
    QCOMPARE(window.m_effects->topLevelItemCount(), 1);

    /* Without any fixture an EFX stops at once */
    Fixture *fixture = new Fixture(m_doc);
    fixture->setChannels(2);
    m_doc->addFixture(fixture);
    EFXFixture *moving = new EFXFixture(efx);
    moving->setHead(GroupHead(fixture->id(), 0));
    moving->setMode(EFXFixture::Dimmer);
    efx->addFixture(moving);

    /* 240 BPM: one step every 250 ms, and the movement at the same time */
    m_doc->inputOutputMap()->setBpmNumber(240);
    QSignalSpy changes(chaser, SIGNAL(currentStepChanged(int)));
    m_doc->masterTimer()->start();
    window.slotStartStop();
    QTest::qWait(2100);
    QVERIFY(mode->isRunning() && chaser->isRunning() && efx->isRunning());

    /* A list emptied during the show stops alone */
    window.m_layers[TempoWindow::Movements].steps->setCurrentRow(0);
    window.removeSteps(TempoWindow::Movements);
    QTRY_VERIFY(efx->isRunning() == false);
    QTRY_VERIFY(mode->isRunning() && chaser->isRunning());

    window.slotStartStop();
    QTRY_VERIFY(mode->isRunning() == false && chaser->isRunning() == false);
    m_doc->masterTimer()->stop();
    QVERIFY2(changes.count() >= 7 && changes.count() <= 12, qPrintable(QString::number(changes.count())));
}

QTEST_MAIN(TempoWindow_Test)
