/*
  Q Light Controller Plus
  updatechecker_test.cpp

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

#include <QApplication>
#include <QMessageBox>
#include <QFileInfo>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QTest>
#include <QDir>

#define private public
#include "updatechecker.h"
#undef private

#include "updatechecker_test.h"
#include "doc.h"

void UpdateChecker_Test::parse_data()
{
    QTest::addColumn<QByteArray>("tag");
    QTest::addColumn<QByteArray>("digest");
    QTest::addColumn<QString>("version");

    QTest::newRow("newer") << QByteArray("v1.10.0") << QByteArray("sha256:AB") << "1.10.0";
    QTest::newRow("same") << QByteArray("v1.9.0") << QByteArray("sha256:AB") << "";
    QTest::newRow("older") << QByteArray("v1.8.5") << QByteArray("sha256:AB") << "";
    QTest::newRow("bad tag") << QByteArray("v2.0.0/../x") << QByteArray("sha256:AB") << "";
    QTest::newRow("no digest") << QByteArray("v2.0.0") << QByteArray("") << "";
}

void UpdateChecker_Test::parse()
{
    QFETCH(QByteArray, tag);
    QFETCH(QByteArray, digest);
    QFETCH(QString, version);

    const QByteArray json = "{\"tag_name\":\"" + tag + "\",\"assets\":["
        "{\"name\":\"X-Mac-Intel.dmg\",\"digest\":\"sha256:cd\",\"browser_download_url\":\"https://e/mac\"},"
        "{\"name\":\"X-Windows.exe\",\"digest\":\"" + digest + "\",\"browser_download_url\":\"https://e/win\"}]}";

    const UpdateChecker::Update update = UpdateChecker::parse(json, "1.9.0", "-Windows.exe");
    QCOMPARE(update.version, version);
    if (version.isEmpty() == false)
    {
        QCOMPARE(update.url, QUrl("https://e/win"));
        QCOMPARE(update.sha256, QByteArray("ab"));
    }

    QVERIFY(UpdateChecker::parse(json, "1.9.0", "-Linux.AppImage").version.isEmpty());
    QVERIFY(UpdateChecker::parse(json, "1.9.0", "").version.isEmpty());
    QVERIFY(UpdateChecker::parse("<html>", "1.9.0", "-Windows.exe").version.isEmpty());
}

void UpdateChecker_Test::badDownload()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    connect(&server, &QTcpServer::newConnection, &server, [&server]()
    {
        QTcpSocket *socket = server.nextPendingConnection();
        socket->write("HTTP/1.1 200 OK\r\nContent-Length: 3\r\nConnection: close\r\n\r\nabc");
        socket->disconnectFromHost();
    });

    Doc doc(NULL);
    QWidget window;
    window.show();
    UpdateChecker checker(&window, &doc);
    UpdateChecker::Update update;
    update.version = "9.9.9";
    update.url = QUrl(QString("http://127.0.0.1:%1/x").arg(server.serverPort()));
    update.sha256 = QByteArray(64, '0');

    bool warned = false;
    QTimer timer;
    connect(&timer, &QTimer::timeout, this, [&warned]()
    {
        QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (box == NULL)
            return;
        warned = true;
        box->accept();
    });
    timer.start(50);
    checker.download(update);

    // a file that does not match is refused and removed, the program stays open
    QTRY_VERIFY(warned);
    QVERIFY(window.isVisible());
    QVERIFY(QFileInfo::exists(QDir::temp().filePath("EL-DJ-Sono-DMX-9.9.9" + UpdateChecker::fileSuffix())) == false);
}

QTEST_MAIN(UpdateChecker_Test)
