/*
  Q Light Controller Plus
  monitorfixtureitem_test.cpp

  Copyright (C) Jano Svitok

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

#include <QLabel>
#include <QtTest>
#include <QMessageBox>
#include <QPushButton>
#include <QToolBar>
#include <QComboBox>
#include <QSpinBox>
#include <QBuffer>
#include <QListWidget>
#include <QTreeWidget>
#include <QDoubleSpinBox>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#define protected public
#define private public
#include "monitorgraphicsview.h"
#include "monitorfixtureitem.h"
#include "monitor3dview.h"
#include "monitor.h"
#include "monitorproperties.h"
#undef protected
#undef private

#include "monitorfixtureitem_test.h"
#include "qlcfixturedefcache.h"
#include "qlccapability.h"
#include "qlcfixturedef.h"
#include "qlcfixturemode.h"
#include "fixtureshape.h"
#include "fixture.h"
#include "qlcfile.h"
#include "qlcmacros.h"
#include "doc.h"

#include "../../../qmlui/fixtureutils.h"
#include "../../../engine/test/common/resource_paths.h"

void MonitorFixtureItem_Test::initTestCase()
{
    m_doc = new Doc(this);

    QDir dir(INTERNAL_FIXTUREDIR);
    dir.setFilter(QDir::Files);
    dir.setNameFilters(QStringList() << QString("*%1").arg(KExtFixture));
    QVERIFY(m_doc->fixtureDefCache()->loadMap(dir) == true);
}

void MonitorFixtureItem_Test::cleanupTestCase()
{
    delete m_doc;
    m_doc = NULL;
}

void MonitorFixtureItem_Test::cleanup()
{
    m_doc->clearContents();
}

void MonitorFixtureItem_Test::computeAlpha()
{
    QFETCH(QString, manufacturer);
    QFETCH(QString, model);
    QFETCH(QString, mode);
    QFETCH(quint32, masterDimmer);
    QFETCH(quint32, head1Dimmer);
    QFETCH(quint32, head2Dimmer);

    Fixture* fxi = new Fixture(m_doc);
    fxi->setName("Test Fixture");

    QLCFixtureDef* def = m_doc->fixtureDefCache()->fixtureDef(manufacturer, model);
    QVERIFY(def != NULL);
    QVERIFY(def != NULL);
    QVERIFY(def->channels().size() > 0);
    QLCFixtureMode* m = def->mode(mode);
    QVERIFY(m != NULL);

    fxi->setFixtureDefinition(def, m);
    fxi->setUniverse(0);
    fxi->setAddress(0);
    m_doc->addFixture(fxi);

    MonitorFixtureItem* mfi = new MonitorFixtureItem(m_doc, fxi->id());
    const FixtureHead* h1 = mfi->m_heads.at(0);
    const FixtureHead* h2 = mfi->m_heads.at(1);

    QVERIFY(h1 != NULL);
    QVERIFY(h2 != NULL);

    if (masterDimmer != QLCChannel::invalid())
    {
        QCOMPARE(h1->m_masterDimmer, masterDimmer);
        QCOMPARE(h2->m_masterDimmer, masterDimmer);
    }
    else
    {
        QCOMPARE(h1->m_masterDimmer, QLCChannel::invalid());
        QCOMPARE(h2->m_masterDimmer, QLCChannel::invalid());
    }

    if (head1Dimmer != QLCChannel::invalid())
    {
        QCOMPARE(h1->m_dimmer, head1Dimmer);
    }
    else
    {
        QCOMPARE(h1->m_dimmer, QLCChannel::invalid());
    }

    if (head2Dimmer != QLCChannel::invalid())
    {
        QCOMPARE(h2->m_dimmer, head2Dimmer);
    }
    else
    {
        QCOMPARE(h2->m_dimmer, QLCChannel::invalid());
    }

    if (masterDimmer == QLCChannel::invalid() && head1Dimmer == QLCChannel::invalid())
    {
       {
           QByteArray values(fxi->channels(), (char)255);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)255u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)255u);
       }

       {
           QByteArray values(fxi->channels(), 127);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)255u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)255u);
       }

       {
           QByteArray values(fxi->channels(), 0);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)255u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)255u);
       }
    }
    else if (masterDimmer != QLCChannel::invalid() && head1Dimmer == QLCChannel::invalid())
    {
       {
           QByteArray values(fxi->channels(), (char)255);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)255u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)255u);
       }

       {
           QByteArray values(fxi->channels(), 127);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)127u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)127u);
       }

       {
           QByteArray values(fxi->channels(), 0);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)0u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)0u);
       }
    }
    else if (masterDimmer == QLCChannel::invalid() && head1Dimmer != QLCChannel::invalid())
    {
       {
           QByteArray values(fxi->channels(), (char)255);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)255u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)255u);
       }

       {
           QByteArray values(fxi->channels(), 127);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)127u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)127u);
       }

       {
           QByteArray values(fxi->channels(), 0);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)0u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)0u);
       }
    }
    else // masterDimmer != QLCChannel::invalid() && head1Dimmer != QLCChannel::invalid()
    {
       // change both master & head dimmer

       {
           QByteArray values(fxi->channels(), (char)255);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)255u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)255u);
       }

       {
           QByteArray values(fxi->channels(), 127);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)63u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)63u);
       }

       {
           QByteArray values(fxi->channels(), 0);
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)0u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)0u);
       }

       // change only master dimmer

       {
           QByteArray values(fxi->channels(), (char)255);
           values[masterDimmer] = 127;
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)127u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)127u);
       }

       {
           QByteArray values(fxi->channels(), (char)255);
           values[masterDimmer] = 0;
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)0u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)0u);
       }

       // change only head dimmer

       {
           QByteArray values(fxi->channels(), (char)255);
           values[head1Dimmer] = 100;
           values[head2Dimmer] = (char)200;
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)100u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)200u);
       }

       {
           QByteArray values(fxi->channels(), (char)255);
           values[head1Dimmer] = 0;
           values[head2Dimmer] = 0;
           QCOMPARE(mfi->computeAlpha(h1, values), (uchar)0u);
           QCOMPARE(mfi->computeAlpha(h2, values), (uchar)0u);
       }
    }
}

void MonitorFixtureItem_Test::computeAlpha_data()
{
    QTest::addColumn<QString>("manufacturer");
    QTest::addColumn<QString>("model");
    QTest::addColumn<QString>("mode");
    QTest::addColumn<quint32>("masterDimmer");
    QTest::addColumn<quint32>("head1Dimmer");
    QTest::addColumn<quint32>("head2Dimmer");

    QTest::newRow("5 heads with dimmer")
        << "Showtec"
        << "Sunstrip Active"
        << "5 Channels Mode"
        << QLCChannel::invalid()
        << 0u
        << 1u;

    QTest::newRow("4 heads with dimmer and RGB")
        << "American DJ"
        << "Quad Scan LED"
        << "28 Channels mode"
        << QLCChannel::invalid()
        << 5u
        << 12u;

    QTest::newRow("Master dimmer and 4 heads with dimmer")
        << "American DJ"
        << "Event Bar LED"
        << "25 Channel Mode"
        << 24u
        << 4u
        << 9u;

    QTest::newRow("Master dimmer and 3 heads with RGB")
        << "American DJ"
        << "Mega Bar LED"
        << "11 Channels"
        << 10u
        << QLCChannel::invalid()
        << QLCChannel::invalid();

    QTest::newRow("Master dimmer and 4 heads with dimmer and RGB")
        << "ADB"
        << "ALC4"
        << "Extended 21 Channels (CT Linear)"
        << 0u
        << 1u
        << 6u;

     QTest::newRow("4 RGB heads")
        << "American DJ"
        << "Dotz Bar 1.4"
        << "12 Channel"
        << QLCChannel::invalid()
        << QLCChannel::invalid()
        << QLCChannel::invalid();
}

void MonitorFixtureItem_Test::gobo()
{
    QLCFixtureDef* def = m_doc->fixtureDefCache()->fixtureDef("Chauvet", "Intimidator Barrel 300");
    QVERIFY(def != NULL);
    Fixture* fxi = new Fixture(m_doc);
    fxi->setFixtureDefinition(def, def->modes().first());
    m_doc->addFixture(fxi);

    MonitorFixtureItem item(m_doc, fxi->id());
    item.setSize(QSize(80, 80));
    FixtureHead *head = item.m_heads.at(0);
    QVERIFY(head->m_gobo != NULL);
    QVERIFY(head->m_goboChannels.isEmpty() == false);

    const quint32 ch = head->m_goboChannels.first();
    QLCCapability *cap = NULL;
    foreach (QLCCapability *c, fxi->channel(ch)->capabilities())
    {
        if (c->preset() == QLCCapability::GoboMacro && c->resource(0).toString().endsWith("open.svg") == false)
        {
            cap = c;
            break;
        }
    }
    QVERIFY(cap != NULL);
    cap->setResource(0, QDir(INTERNAL_FIXTUREDIR).filePath("../gobos/Others/gobo00002.png"));

    QByteArray values(fxi->channels(), 0);
    values[ch] = cap->middle();
    QCOMPARE(item.computeGobo(head, values), cap->resource(0).toString());

    fxi->setChannelValues(values);
    item.slotUpdateValues();
    QCOMPARE(head->m_gobo->brush().style(), Qt::TexturePattern);
    QCOMPARE(head->m_gobo->rect(), head->m_item->rect());

    // the gobo is visible only when there is some light
    item.setHeadColor(head, QColor(255, 0, 0, 0));
    QVERIFY(head->m_gobo->isVisible() == false);
    item.setHeadColor(head, QColor(255, 0, 0, 255));
    QVERIFY(head->m_gobo->isVisible());
}

void MonitorFixtureItem_Test::chooseView()
{
    MonitorProperties *props = m_doc->monitorProperties();
    props->reset();
    props->setGridSize(QVector3D(5, 3, 6));

    Fixture* fxi = new Fixture(m_doc);
    fxi->setChannels(1);
    m_doc->addFixture(fxi);
    const quint32 id = fxi->id();
    props->setFixturePosition(id, 0, 0, QVector3D(1000, 5000, 0));

    Monitor monitor(NULL, m_doc);
    monitor.resize(800, 600);
    QCOMPARE(monitor.m_viewCombo->currentIndex(), -1);
    const int front = monitor.m_viewCombo->findData(MonitorProperties::FrontView);
    const int top = monitor.m_viewCombo->findData(MonitorProperties::TopView);

    auto answer = [this](QMessageBox::StandardButton button)
    {
        QTimer::singleShot(0, this, [button]()
        {
            QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            QVERIFY(box != NULL);
            box->button(button)->click();
        });
    };

    // refused: nothing changes
    answer(QMessageBox::No);
    monitor.slotPointOfViewChanged(front);
    QCOMPARE(props->pointOfView(), MonitorProperties::Undefined);
    QCOMPARE(props->fixturePosition(id, 0, 0), QVector3D(1000, 5000, 0));

    // accepted: same layout, same grid
    answer(QMessageBox::Yes);
    monitor.slotPointOfViewChanged(front);
    QCOMPARE(props->pointOfView(), MonitorProperties::FrontView);
    QCOMPARE(props->gridSize2D(), QSize(5, 6));
    QCOMPARE(props->fixturePosition2D(id), QPointF(1000, 5000));
    QCOMPARE(props->fixturePosition(id, 0, 0), QVector3D(1000, 1000, 1000));

    // no more questions, and moving from the top keeps the height
    monitor.slotPointOfViewChanged(top);
    monitor.slotFixtureMoved(id, QPointF(2000, 3000));
    QCOMPARE(props->fixturePosition(id, 0, 0), QVector3D(2000, 1000, 3000));

    // from the front, a higher grid doesn't change the height
    monitor.slotPointOfViewChanged(front);
    monitor.m_gridHSpin->setValue(8);
    QCOMPARE(props->gridSize(), QVector3D(5, 8, 6));
    QCOMPARE(props->fixturePosition(id, 0, 0), QVector3D(2000, 1000, 3000));
    QCOMPARE(monitor.m_graphicsView->m_fixtures[id]->realPosition(), QPointF(2000, 7000));

    props->reset();
}

void MonitorFixtureItem_Test::view3D()
{
    MonitorProperties *props = m_doc->monitorProperties();
    props->reset();
    props->setGridSize(QVector3D(5, 3, 5));

    QList<quint32> ids;
    for (int i = 0; i < 3; i++)
    {
        Fixture* fxi = new Fixture(m_doc);
        fxi->setAddress(i);
        fxi->setChannels(1);
        m_doc->addFixture(fxi);
        ids << fxi->id();
    }
    props->setFixturePosition(ids[0], 0, 0, QVector3D(1000, 2000, 0));
    props->setFixturePosition(ids[1], 0, 0, QVector3D(3000, 2000, 0));

    Monitor monitor(NULL, m_doc);

    // a flat layout needs a point of view first
    QTimer::singleShot(0, this, []()
    {
        QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        QVERIFY(box != NULL);
        box->button(QMessageBox::Ok)->click();
    });
    monitor.slotShow3DView();
    QVERIFY(monitor.m_view3D == NULL);
    QCOMPARE(props->displayMode(), MonitorProperties::Graphics);

    props->setPointOfView(MonitorProperties::TopView);
    props->setFixturePosition(ids[0], 0, 0, QVector3D(1000, 1000, 1000));
    props->setFixturePosition(ids[1], 0, 0, QVector3D(3000, 1000, 1000));
    monitor.slotShow3DView();
    Monitor3DView *view = monitor.m_view3D;
    QVERIFY(view != NULL);
    QTest::qWait(50);

    // nothing selected: nothing moves
    m_doc->resetModified();
    view->setFixturesPosition(QVector3D(1, 2, 3));
    QCOMPARE(m_doc->isModified(), false);

    // one fixture: absolute position
    const quint32 first = FixtureUtils::fixtureItemID(ids[0], 0, 0),
                  second = FixtureUtils::fixtureItemID(ids[1], 0, 0);
    view->setItemSelection(first, true, 0);
    QCOMPARE(view->fixturesPosition(), QVector3D(1000, 1000, 1000));
    view->setFixturesPosition(QVector3D(2000, 2500, 500));
    QCOMPARE(props->fixturePosition(ids[0], 0, 0), QVector3D(2000, 2500, 500));
    QCOMPARE(m_doc->isModified(), true);

    // a click without modifiers replaces the selection, otherwise it extends it
    view->setItemSelection(second, true, 0);
    QCOMPARE(view->selectedFixturesCount(), 1);
    view->setItemSelection(first, true, Qt::ControlModifier);
    QCOMPARE(view->selectedFixturesCount(), 2);
    view->setFixturesPosition(QVector3D(100, 0, 0));
    QCOMPARE(props->fixturePosition(ids[0], 0, 0), QVector3D(2100, 2500, 500));
    QCOMPARE(props->fixturePosition(ids[1], 0, 0), QVector3D(3100, 1000, 1000));

    // the scene must not add fixtures by itself
    QCOMPARE(props->containsFixture(ids[2]), false);

    // a removed fixture leaves the selection, and the 2D view gets the new positions
    m_doc->deleteFixture(ids[1]);
    QTest::qWait(50);
    QCOMPARE(view->selectedFixturesCount(), 0);
    monitor.showCurrentView();
    QVERIFY(monitor.m_view3D == NULL);
    QCOMPARE(monitor.m_graphicsView->m_fixtures[ids[0]]->realPosition(), QPointF(2100, 500));

    props->reset();
}

void MonitorFixtureItem_Test::sceneObjects()
{
    MonitorProperties *props = m_doc->monitorProperties();
    props->reset();
    Monitor3DView view(m_doc, NULL);
    QTest::qWait(50);

    // the files of the library exist
    QTreeWidgetItem *first = NULL;
    for (int i = 0; i < view.m_objectsTree->topLevelItemCount(); i++)
    {
        QTreeWidgetItem *category = view.m_objectsTree->topLevelItem(i);
        QVERIFY(category->childCount() > 0);
        for (int j = 0; j < category->childCount(); j++)
        {
            const QString mesh = "../../../resources/meshes/" + category->child(j)->data(0, Qt::UserRole).toString();
            QVERIFY2(QFile::exists(mesh), qPrintable(mesh));
            QVERIFY(QFile::exists(QString(mesh).replace(".dae", ".png")));
            if (first == NULL)
                first = category->child(j);
        }
    }

    // a category cannot be added
    view.m_objectsTree->setCurrentItem(view.m_objectsTree->topLevelItem(0));
    view.slotAddObject();
    QCOMPARE(props->genericItemsID().count(), 0);

    m_doc->resetModified();
    view.m_objectsTree->setCurrentItem(first);
    view.slotAddObject();
    QCOMPARE(props->genericItemsID(), QList<quint32>() << 0);
    QCOMPARE(props->itemResource(0), QString("scene/stand_bar_6.dae"));
    QCOMPARE(m_doc->isModified(), true);
    QTest::qWait(50);
    QCOMPARE(view.m_objectsList->count(), 1);

    // copy
    view.m_objectsList->item(0)->setSelected(true);
    view.m_angle[1]->setValue(90);
    view.m_size->setValue(150);
    view.slotDuplicateObjects();
    QTest::qWait(50);
    QCOMPARE(props->genericItemsID().count(), 2);
    QCOMPARE(props->itemRotation(1), QVector3D(0, 90, 0));
    QCOMPARE(props->itemScale(1), QVector3D(1.5, 1.5, 1.5));

    // the project remembers the objects
    QBuffer buffer;
    buffer.open(QIODevice::WriteOnly);
    QXmlStreamWriter writer(&buffer);
    QVERIFY(props->saveXML(&writer, m_doc));
    buffer.close();
    MonitorProperties loaded;
    buffer.open(QIODevice::ReadOnly);
    QXmlStreamReader reader(&buffer);
    reader.readNextStartElement();
    QVERIFY(loaded.loadXML(reader, m_doc));
    QCOMPARE(loaded.genericItemsID().count(), 2);
    QCOMPARE(loaded.itemResource(1), QString("scene/stand_bar_6.dae"));
    QCOMPARE(loaded.itemRotation(1), QVector3D(0, 90, 0));

    // remove
    view.m_objectsList->clearSelection();
    view.m_objectsList->item(0)->setSelected(true);
    QTimer::singleShot(0, this, []()
    {
        QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        QVERIFY(box != NULL);
        box->button(QMessageBox::Yes)->click();
    });
    view.slotRemoveObjects();
    QCOMPARE(props->genericItemsID(), QList<quint32>() << 1);

    props->reset();
}

void MonitorFixtureItem_Test::colorsFromText_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QColor>("icon");
    QTest::addColumn<QColor>("expected");

    QTest::newRow("no icon") << "Rouge" << QColor() << QColor(255, 0, 0);
    QTest::newRow("english") << "Light blue" << QColor() << QColor(0, 210, 255);
    QTest::newRow("bleu ciel") << "Bleu ciel" << QColor() << QColor(0, 210, 255);
    QTest::newRow("wrong icon") << "Vert" << QColor(255, 0, 0) << QColor(0, 255, 0);
    QTest::newRow("wrong white") << "Blanc" << QColor(255, 0, 0) << QColor(255, 255, 255);
    QTest::newRow("good icon kept") << "Red" << QColor(250, 10, 0) << QColor(250, 10, 0);
    QTest::newRow("two colors") << "Orange / violet" << QColor() << QColor(255, 140, 0);
    QTest::newRow("not a color") << "Color change slow to fast" << QColor() << QColor();
    QTest::newRow("inside a word") << "Ouverture filtered" << QColor() << QColor();
    QTest::newRow("rotation") << "Rotation rouge vert" << QColor() << QColor();
}

void MonitorFixtureItem_Test::colorsFromText()
{
    QFETCH(QString, text);
    QFETCH(QColor, icon);
    QFETCH(QColor, expected);

    QLCCapability cap(0, 10, text);
    if (icon.isValid())
    {
        cap.setPreset(QLCCapability::ColorMacro);
        cap.setResource(0, icon);
    }
    QCOMPARE(FixtureUtils::capabilityColor(&cap), expected);
}

void MonitorFixtureItem_Test::strobeFromText()
{
    // a dimmer and a strobe on the same channel
    QLCChannel ch;
    ch.setName("Dimmer / strobe");
    ch.setGroup(QLCChannel::Intensity);
    QCOMPARE(FixtureUtils::dimmerLevel(&ch, 51), 0.2);
    ch.addCapability(new QLCCapability(0, 7, "Closed"));
    ch.addCapability(new QLCCapability(8, 108, "Dimmer 0-100%"));
    ch.addCapability(new QLCCapability(109, 247, "Strobe slow to fast"));
    ch.addCapability(new QLCCapability(248, 255, "Open"));
    QCOMPARE(FixtureUtils::hasShutter(&ch), true);
    QCOMPARE(FixtureUtils::dimmerLevel(&ch, 3), 0.0);
    QCOMPARE(FixtureUtils::dimmerLevel(&ch, 58), 0.5);
    QCOMPARE(FixtureUtils::dimmerLevel(&ch, 200), 1.0);
    QCOMPARE(FixtureUtils::dimmerLevel(&ch, 255), 1.0);

    int high = 0, low = 0;
    QCOMPARE(FixtureUtils::shutterTimings(&ch, 200, high, low), int(QLCCapability::StrobeSlowToFast));
    QCOMPARE(FixtureUtils::shutterTimings(&ch, 255, high, low), int(QLCCapability::ShutterOpen));

    // "no strobe" is not a strobe
    QLCChannel speed;
    speed.setName("strobe");
    speed.setGroup(QLCChannel::Speed);
    speed.addCapability(new QLCCapability(0, 5, "no strobe"));
    speed.addCapability(new QLCCapability(6, 255, "strobe speed from slow to fast"));
    QCOMPARE(FixtureUtils::shutterTimings(&speed, 2, high, low), int(QLCCapability::ShutterOpen));
    QCOMPARE(FixtureUtils::shutterTimings(&speed, 100, high, low), int(QLCCapability::StrobeSlowToFast));

    // a speed of movement is not a strobe
    QLCChannel movement;
    movement.setName("Movement speed");
    movement.setGroup(QLCChannel::Speed);
    movement.addCapability(new QLCCapability(0, 255, "Fast to slow"));
    QCOMPARE(FixtureUtils::hasShutter(&movement), false);
}

void MonitorFixtureItem_Test::severalBeams()
{
    // a bar with 2 motors and 2 wheels of colors, without any declared head
    QLCFixtureDef *def = new QLCFixtureDef;
    def->setManufacturer("Test");
    def->setModel("Bar");
    def->setType(QLCFixtureDef::MovingHead);
    QLCFixtureMode *mode = new QLCFixtureMode(def);
    mode->setName("Mode");
    int position = 0;
    foreach (const QString &name, QStringList() << "Tilt1" << "Colors 1" << "Tilt2" << "Colors 2" << "Tilt2 rotation")
    {
        QLCChannel *ch = new QLCChannel;
        ch->setName(name);
        ch->setGroup(name.startsWith("Tilt") ? QLCChannel::Tilt : QLCChannel::Colour);
        if (name.startsWith("Colors"))
        {
            int min = 0;
            foreach (const QString &color, QStringList() << "none" << "red" << "green" << "blue")
            {
                ch->addCapability(new QLCCapability(min, min + 9, color));
                min += 10;
            }
        }
        def->addChannel(ch);
        mode->insertChannel(ch, position++);
    }
    def->addMode(mode);

    Fixture *fixture = new Fixture(m_doc);
    fixture->setFixtureDefinition(def, mode);
    fixture->setChannelValues(QByteArray::fromHex("000f001900"));

    const FixtureBeams beams = FixtureUtils::beams(fixture);
    QCOMPARE(beams.beams.count(), 2);
    QCOMPARE(beams.tilts, QVector<quint32>() << 0 << 2);
    QCOMPARE(FixtureUtils::beamColor(fixture, beams, 0), QColor(255, 0, 0));
    QCOMPARE(FixtureUtils::beamColor(fixture, beams, 1), QColor(0, 255, 0));
    fixture->setChannelValues(QByteArray::fromHex("0000001900"));
    QCOMPARE(FixtureUtils::beamColor(fixture, beams, 0), QColor(0, 0, 0));
    delete fixture;
    delete def;

    // a normal moving head keeps its single beam
    Fixture *head = new Fixture(m_doc);
    QLCFixtureDef *headDef = m_doc->fixtureDefCache()->fixtureDef("Robe", "Robin 600 LEDWash");
    QVERIFY(headDef != NULL);
    head->setFixtureDefinition(headDef, headDef->modes().first());
    QCOMPARE(FixtureUtils::beams(head).beams.count(), 0);
    delete head;
}

/** A fixture with one mode, each channel being "name|range|range...", spread evenly */
static Fixture *makeFixture(Doc *doc, QLCFixtureDef::FixtureType type, QLCChannel::Group group, const QStringList &channels)
{
    QLCFixtureDef *def = new QLCFixtureDef;
    def->setType(type);
    QLCFixtureMode *mode = new QLCFixtureMode(def);
    mode->setName("Mode");
    for (int i = 0; i < channels.count(); i++)
    {
        QStringList ranges = channels.at(i).split('|');
        QLCChannel *ch = new QLCChannel;
        ch->setName(ranges.takeFirst());
        ch->setGroup(group);
        const int size = ranges.isEmpty() ? 0 : 256 / ranges.count();
        for (int j = 0; j < ranges.count(); j++)
            ch->addCapability(new QLCCapability(j * size, (j + 1) * size - 1, ranges.at(j)));
        def->addChannel(ch);
        mode->insertChannel(ch, i);
    }
    def->addMode(mode);
    Fixture *fixture = new Fixture(doc);
    fixture->setFixtureDefinition(def, mode);
    return fixture;
}

void MonitorFixtureItem_Test::shapeOfModel()
{
    const QList<QPair<QString, QString>> models = {
        { "8BEAM-FX", "twin_beam" }, { "mini spider light", "spider" }, { "Motion Beam 5", "beam_arm" },
        { "LED-WINGS", "moonflower" }, { "PartyBar Derby", "party_derby" }, { "Party Bar", "party_bar" },
        { "LED-GUN 9541", "multi_beam" }, { "ZQ02021 Beam Pro 100W", "" }, { "CO2 LED Gun", "" }
    };
    for (const QPair<QString, QString> &model : models)
    {
        const QString shape = FixtureUtils::shapeOfModel(model.first);
        QCOMPARE(shape, model.second);
        QCOMPARE(FixtureShape::find(shape) != nullptr, shape.isEmpty() == false);
    }

    // the rays of a club effect are in one small group for each lens
    const QVector<QPolygonF> rays = FixtureUtils::rays(32, 2);
    QCOMPARE(rays.count(), 32);
    for (int i = 0; i < 32; i++)
        QVERIFY(qAbs(rays.at(i).first().y() - (i / 16 - 0.5) * 0.92) < 0.21);
}

void MonitorFixtureItem_Test::flower()
{
    QCOMPARE(FixtureUtils::flowers().count(), 224);

    // mode, then one circuit for each lens
    const QString circuit = "|Black-out|Encha\u00eenement 1 / Motif 1|Encha\u00eenement 2 / Motif 2|Encha\u00eenement 5 / Motif 5";
    Fixture *wings = makeFixture(m_doc, QLCFixtureDef::ColorChanger, QLCChannel::Maintenance, QStringList()
        << "Mode|Motif (Pattern fixe)|Encha\u00eenement (S\u00e9quence auto)|Autonome (Standalone)"
        << "Circuit 1" + circuit << "Circuit 2" + circuit << "Circuit 3" + circuit << "Circuit 4" + circuit);
    wings->setChannelValues(QByteArray::fromHex("00c000c0c0"));
    FlowerLook look = FixtureUtils::flowerLook(wings);
    QCOMPARE(look.known, true);
    QCOMPARE(look.frames, QVector<int>() << 31 << 0 << 31 << 31);

    // the first sequence goes from the middle to the outside, on the lenses that use it
    wings->setChannelValues(QByteArray::fromHex("6040400040"));
    look = FixtureUtils::flowerLook(wings);
    QCOMPARE(look.frames.count(), 80);
    QCOMPARE(look.frames.mid(0, 8), QVector<int>() << 1 << 1 << 0 << 1 << 3 << 3 << 0 << 3);

    wings->setChannelValues(QByteArray::fromHex("f000000000"));
    QCOMPARE(FixtureUtils::flowerLook(wings).frames.count(), 400);

    // other channels: all the rings, with the color of the fixture
    Fixture *other = makeFixture(m_doc, QLCFixtureDef::Effect, QLCChannel::Intensity, QStringList() << "Dimmer");
    QCOMPARE(FixtureUtils::flowerLook(other).known, false);
}

void MonitorFixtureItem_Test::laserAndMachines()
{
    Fixture *laser = makeFixture(m_doc, QLCFixtureDef::Laser, QLCChannel::Colour, QStringList()
        << "Mode|Manuel|Automatique (Bleu)" << "Couleur|Blackout|Rouge" << "Motif|Cercle|Triangle"
        << "Zoom|100% \u00e0 5%" << "Mouvement axe X|positions|gauche vers droite" << "Rotation|positions|Rotation anti-horaire");
    laser->setChannelValues(QByteArray::fromHex("000000000000"));
    QCOMPARE(FixtureUtils::laserLook(laser).on, false);

    laser->setChannelValues(QByteArray::fromHex("0080807f7f80"));
    LaserLook look = FixtureUtils::laserLook(laser);
    QCOMPARE(look.on, true);
    QCOMPARE(look.color, QColor(255, 0, 0));
    QCOMPARE(look.drawing.first().count(), 4); // the triangle, closed
    QVERIFY(look.zoom > 0.5 && look.zoom < 0.6);
    QCOMPARE(look.aim.x(), 1.0);
    QVERIFY(look.turn > 0 && look.clockwise == false);

    // it plays alone: the blackout of the color channel is ignored
    laser->setChannelValues(QByteArray::fromHex("800000000000"));
    look = FixtureUtils::laserLook(laser);
    QCOMPARE(look.on, true);
    QCOMPARE(look.color, QColor(0, 0, 255));
    delete laser->fixtureDef();
    delete laser;

    Fixture *smoke = makeFixture(m_doc, QLCFixtureDef::Smoke, QLCChannel::Effect, QStringList()
        << "Fan speed" << "Fog output|Off|Low|High|Full");
    smoke->setChannelValues(QByteArray::fromHex("ff20"));
    QCOMPARE(FixtureUtils::machineOutput(smoke, false), 0.0);
    smoke->setChannelValues(QByteArray::fromHex("00ff"));
    QCOMPARE(FixtureUtils::machineOutput(smoke, false), 1.0);
    delete smoke->fixtureDef();
    delete smoke;

    // without a name that tells it, any level starts the machine, unless it can be the one of its LEDs
    Fixture *gun = makeFixture(m_doc, QLCFixtureDef::Effect, QLCChannel::Intensity, QStringList() << "Channel 1");
    gun->setChannelValues(QByteArray::fromHex("ff"));
    QCOMPARE(FixtureUtils::machineOutput(gun, false), 1.0);
    QCOMPARE(FixtureUtils::machineOutput(gun, true), 0.0);
    delete gun->fixtureDef();
    delete gun;
}

QTEST_MAIN(MonitorFixtureItem_Test)
