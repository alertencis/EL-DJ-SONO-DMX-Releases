/*
  Q Light Controller Plus - Test Unit
  monitorproperties_test.cpp

  Copyright (c) Massimo Callegari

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

#include <QtTest>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include "doc.h"
#define private public
#include "monitorproperties.h"
#undef private
#include "monitorproperties_test.h"

void MonitorProperties_Test::defaults()
{
    MonitorProperties mp;

    QCOMPARE(mp.displayMode(), MonitorProperties::DMX);
    QCOMPARE(mp.channelStyle(), MonitorProperties::DMXChannels);
    QCOMPARE(mp.valueStyle(), MonitorProperties::DMXValues);
    QCOMPARE(mp.gridSize(), QVector3D(5, 3, 5));
    QCOMPARE(mp.gridUnits(), MonitorProperties::Meters);
    QCOMPARE(mp.pointOfView(), MonitorProperties::Undefined);
    QCOMPARE(mp.stageType(), MonitorProperties::StageSimple);
    QCOMPARE(mp.labelsVisible(), false);
    QVERIFY(mp.commonBackgroundImage().isEmpty());
}

void MonitorProperties_Test::fixtureItems()
{
    MonitorProperties mp;

    mp.setFixturePosition(10, 0, 0, QVector3D(1, 2, 3));
    mp.setFixtureRotation(10, 0, 0, QVector3D(0, 90, 0));
    mp.setFixtureGelColor(10, 0, 0, QColor(Qt::red));
    mp.setFixtureName(10, 0, 0, "Main");
    mp.setFixtureFlags(10, 0, 0, MonitorProperties::HiddenFlag);

    QCOMPARE(mp.fixturePosition(10,0,0), QVector3D(1,2,3));
    QCOMPARE(mp.fixtureRotation(10,0,0), QVector3D(0,90,0));
    QCOMPARE(mp.fixtureGelColor(10,0,0), QColor(Qt::red));
    QCOMPARE(mp.fixtureName(10,0,0), QString("Main"));
    QCOMPARE(mp.fixtureFlags(10,0,0), quint32(MonitorProperties::HiddenFlag));

    mp.removeFixture(10);
    QCOMPARE(mp.containsFixture(10), false);
}

void MonitorProperties_Test::genericItems()
{
    MonitorProperties mp;

    quint32 id = 100;
    mp.setItemName(id, "Item");
    mp.setItemResource(id, "path");
    mp.setItemPosition(id, QVector3D(1,1,1));
    mp.setItemRotation(id, QVector3D(0,0,90));
    mp.setItemScale(id, QVector3D(2,2,2));
    mp.setItemFlags(id, MonitorProperties::InvertedPanFlag);

    QList<quint32> ids = mp.genericItemsID();
    QCOMPARE(ids.count(), 1);
    QCOMPARE(ids.first(), id);
    QCOMPARE(mp.itemName(id), QString("Item"));
    QCOMPARE(mp.itemResource(id), QString("path"));
    QCOMPARE(mp.itemPosition(id), QVector3D(1,1,1));
    QCOMPARE(mp.itemRotation(id), QVector3D(0,0,90));
    QCOMPARE(mp.itemScale(id), QVector3D(2,2,2));
    QCOMPARE(mp.itemFlags(id), quint32(MonitorProperties::InvertedPanFlag));

    mp.removeItem(id);
    QCOMPARE(mp.containsItem(id), false);
}

void MonitorProperties_Test::reset()
{
    MonitorProperties mp;
    mp.setGridSize(QVector3D(10,10,10));
    mp.setGridUnits(MonitorProperties::Feet);
    mp.setPointOfView(MonitorProperties::FrontView);
    mp.setStageType(MonitorProperties::StageBox);
    mp.setLabelsVisible(true);
    mp.setFixturePosition(1,0,0,QVector3D(1,2,3));
    mp.setItemName(2,"foo");
    mp.setCommonBackgroundImage("img.png");

    mp.reset();

    QCOMPARE(mp.gridSize(), QVector3D(5,3,5));
    QCOMPARE(mp.gridUnits(), MonitorProperties::Meters);
    QCOMPARE(mp.pointOfView(), MonitorProperties::Undefined);
    QCOMPARE(mp.stageType(), MonitorProperties::StageSimple);
    QCOMPARE(mp.labelsVisible(), false);
    QCOMPARE(mp.fixtureItemsID().count(), 0);
    QCOMPARE(mp.genericItemsID().count(), 0);
    QVERIFY(mp.commonBackgroundImage().isEmpty());
}

void MonitorProperties_Test::view2D()
{
    MonitorProperties mp;
    mp.setGridSize(QVector3D(6, 4, 5));
    mp.setPointOfView(MonitorProperties::TopView);
    mp.setFixturePosition(1, 0, 0, QVector3D(1000, 3000, 2000));
    mp.setFixtureRotation(1, 0, 0, QVector3D(10, 20, -90));

    QCOMPARE(mp.gridSize2D(), QSize(6, 5));
    QCOMPARE(mp.fixturePosition2D(1), QPointF(1000, 2000));
    QCOMPARE(mp.fixtureRotation2D(1), 20);

    mp.setPointOfView(MonitorProperties::FrontView);
    QCOMPARE(mp.gridSize2D(), QSize(6, 4));
    QCOMPARE(mp.fixturePosition2D(1), QPointF(1000, 1000));
    QCOMPARE(mp.fixtureRotation2D(1), 270);

    mp.setPointOfView(MonitorProperties::LeftSideView);
    QCOMPARE(mp.gridSize2D(), QSize(5, 4));
    QCOMPARE(mp.fixturePosition2D(1), QPointF(2000, 1000));
    QCOMPARE(mp.fixtureRotation2D(1), 10);

    mp.setPointOfView(MonitorProperties::RightSideView);
    QCOMPARE(mp.fixturePosition2D(1), QPointF(3000, 1000));

    // in every view: what is set is read back, and the hidden axis is kept
    const QVector3D pos(1000, 3000, 2000);
    for (int v = MonitorProperties::TopView; v <= MonitorProperties::LeftSideView; v++)
    {
        mp.setPointOfView(MonitorProperties::PointOfView(v));
        mp.setFixturePosition(1, 0, 0, pos);
        mp.setFixturePosition2D(1, QPointF(500, 700));
        QCOMPARE(mp.fixturePosition2D(1), QPointF(500, 700));
        const QVector3D now = mp.fixturePosition(1, 0, 0);
        QCOMPARE(int(now.x() == pos.x()) + int(now.y() == pos.y()) + int(now.z() == pos.z()), 1);

        const QSize size = mp.gridSize2D();
        mp.setGridSize2D(size);
        QCOMPARE(mp.gridSize(), QVector3D(6, 4, 5));
    }

    mp.setPointOfView(MonitorProperties::FrontView);
    mp.setFixtureRotation(1, 0, 0, QVector3D(10, 20, 30));
    mp.setFixtureRotation2D(1, 45);
    QCOMPARE(mp.fixtureRotation(1, 0, 0), QVector3D(10, 20, 45));
}

static QString toXML(const MonitorProperties &mp, const Doc *doc)
{
    QString xml;
    QXmlStreamWriter writer(&xml);
    mp.saveXML(&writer, doc);
    return xml;
}

static bool fromXML(MonitorProperties &mp, const QString &xml, const Doc *doc)
{
    QXmlStreamReader reader(xml);
    reader.readNextStartElement();
    return mp.loadXML(reader, doc);
}

void MonitorProperties_Test::saveLoad3D()
{
    Doc doc(this);
    MonitorProperties mp;
    mp.setPointOfView(MonitorProperties::FrontView);
    mp.setStageType(MonitorProperties::StageRock);
    mp.setFixturePosition(1, 0, 0, QVector3D(1000, 3000, 2000));
    mp.setFixtureRotation(1, 0, 0, QVector3D(10, 20, 30));
    mp.setFixtureFlags(1, 0, 0, 0);

    MonitorProperties loaded;
    QVERIFY(fromXML(loaded, toXML(mp, &doc), &doc));
    QCOMPARE(loaded.pointOfView(), MonitorProperties::FrontView);
    QCOMPARE(loaded.stageType(), MonitorProperties::StageRock);
    QCOMPARE(loaded.fixturePosition(1, 0, 0), QVector3D(1000, 3000, 2000));
    QCOMPARE(loaded.fixtureRotation(1, 0, 0), QVector3D(10, 20, 30));
}

void MonitorProperties_Test::saveLoadFlat()
{
    // without a point of view, the file format doesn't change
    Doc doc(this);
    MonitorProperties mp;
    mp.setFixturePosition(1, 0, 0, QVector3D(1000, 3000, 0));
    mp.setFixtureRotation2D(1, 20);
    mp.setFixtureFlags(1, 0, 0, 0);
    QCOMPARE(mp.fixturePosition2D(1), QPointF(1000, 3000));

    const QString xml = toXML(mp, &doc);
    QVERIFY(xml.contains("Rotation=\"20\""));
    QVERIFY(xml.contains("ZPos") == false);
    QVERIFY(xml.contains("StageItem") == false);
}

QTEST_APPLESS_MAIN(MonitorProperties_Test)
