/*
  Q Light Controller Plus
  updatechecker.cpp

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

#include <QNetworkAccessManager>
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QProgressDialog>
#include <QVersionNumber>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QPushButton>
#include <QJsonArray>
#include <QFileInfo>
#include <QProcess>
#include <QSysInfo>
#include <QDebug>
#include <QFile>
#include <QDir>
#include <cstdio>

#include "updatechecker.h"
#include "qlcconfig.h"
#include "doc.h"

UpdateChecker::UpdateChecker(QWidget *window, Doc *doc)
    : QObject(window)
    , m_window(window)
    , m_doc(doc)
    , m_network(new QNetworkAccessManager(this))
{
}

QString UpdateChecker::fileSuffix()
{
#if defined(Q_OS_WIN)
    return "-Windows.exe";
#elif defined(Q_OS_MACOS)
    return QSysInfo::buildCpuArchitecture() == "arm64" ? "-Mac-Puce-Apple.dmg" : "-Mac-Intel.dmg";
#else
    // only the AppImage can be replaced
    return qEnvironmentVariableIsSet("APPIMAGE") ? "-Linux.AppImage" : QString();
#endif
}

UpdateChecker::Update UpdateChecker::parse(const QByteArray &json, const QString &current, const QString &suffix)
{
    Update update;
    const QJsonObject release = QJsonDocument::fromJson(json).object();
    const QString tag = release.value("tag_name").toString();
    if (suffix.isEmpty() || QRegularExpression("^v\\d+\\.\\d+\\.\\d+$").match(tag).hasMatch() == false ||
        QVersionNumber::fromString(tag.mid(1)) <= QVersionNumber::fromString(current))
        return update;

    const QJsonArray assets = release.value("assets").toArray();
    for (const QJsonValue &value : assets)
    {
        const QJsonObject asset = value.toObject();
        const QString digest = asset.value("digest").toString();
        if (asset.value("name").toString().endsWith(suffix) == false || digest.startsWith("sha256:") == false)
            continue;
        update.version = tag.mid(1);
        update.url = QUrl(asset.value("browser_download_url").toString());
        update.sha256 = digest.mid(7).toLatin1().toLower();
    }

    return update;
}

void UpdateChecker::check(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setTransferTimeout(15000);
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
    {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError)
        {
            qDebug() << Q_FUNC_INFO << reply->errorString();
            return;
        }

        const Update update = parse(reply->readAll(), APPVERSION, fileSuffix());
        // never disturb a show: it will be proposed at the next start
        if (update.version.isEmpty() == false && m_doc->mode() == Doc::Design)
            propose(update);
    });
}

void UpdateChecker::propose(const Update &update)
{
    QMessageBox *box = new QMessageBox(QMessageBox::Information, tr("Update available"),
                                       tr("%1 %2 is available. You have the version %3.")
                                       .arg(APPNAME).arg(update.version).arg(APPVERSION),
                                       QMessageBox::NoButton, m_window);
    box->setAttribute(Qt::WA_DeleteOnClose);
    QPushButton *installButton = box->addButton(tr("Download and install"), QMessageBox::AcceptRole);
    box->setDefaultButton(box->addButton(tr("Later"), QMessageBox::RejectRole));
    connect(installButton, &QPushButton::clicked, this, [this, update]() { download(update); });
    box->open();
}

void UpdateChecker::download(const Update &update)
{
    QFile *file = new QFile(QDir::temp().filePath("EL-DJ-Sono-DMX-" + update.version + fileSuffix()));
    if (file->open(QIODevice::WriteOnly) == false)
    {
        fail(file->errorString());
        delete file;
        return;
    }

    QNetworkRequest request(update.url);
    request.setTransferTimeout(30000);
    QNetworkReply *reply = m_network->get(request);
    file->setParent(reply);

    QProgressDialog *progress = new QProgressDialog(tr("Downloading the version %1...").arg(update.version),
                                                    tr("Cancel"), 0, 100, m_window);
    progress->setWindowTitle(tr("Update"));
    progress->setMinimumDuration(0);
    progress->setAutoClose(false);
    progress->setAutoReset(false);
    progress->setValue(0);
    connect(progress, &QProgressDialog::canceled, reply, &QNetworkReply::abort);
    connect(reply, &QNetworkReply::downloadProgress, progress, [progress](qint64 received, qint64 total)
    {
        if (total > 0)
            progress->setValue(int(received * 100 / total));
    });
    connect(reply, &QNetworkReply::readyRead, file, [reply, file]() { file->write(reply->readAll()); });
    connect(reply, &QNetworkReply::finished, this, [this, reply, file, progress, update]()
    {
        reply->deleteLater();
        const bool canceled = progress->wasCanceled();
        progress->disconnect();
        progress->close();
        progress->deleteLater();

        file->write(reply->readAll());
        const bool written = file->flush() && file->error() == QFile::NoError;
        file->close();

        QString error;
        if (reply->error() != QNetworkReply::NoError)
            error = reply->errorString();
        else if (written == false)
            error = file->errorString();
        else
        {
            QCryptographicHash hash(QCryptographicHash::Sha256);
            if (file->open(QIODevice::ReadOnly) == false || hash.addData(file) == false ||
                hash.result().toHex() != update.sha256)
                error = tr("The downloaded file is damaged.");
            file->close();
        }

        if (canceled || error.isEmpty() == false)
        {
            file->remove();
            if (canceled == false)
                fail(error);
            return;
        }
        install(file->fileName());
    });
}

void UpdateChecker::install(const QString &fileName)
{
#if defined(Q_OS_WIN)
    // closing asks to save the project, and is refused during a show
    if (m_window->close() == false)
        return;

    // the installer waits for the end of this program, then starts the new one.
    // NSIS wants /D at the end, without quotes
    QProcess installer;
    installer.setProgram(fileName);
    installer.setNativeArguments("/UPDATE /D=" +
                                 QDir::toNativeSeparators(QCoreApplication::applicationDirPath()));
    if (installer.startDetached() == false)
        fail(installer.errorString());
    QCoreApplication::quit();
#elif defined(Q_OS_MACOS)
    QDesktopServices::openUrl(QUrl::fromLocalFile(fileName));
    QMessageBox::information(m_window, tr("Update"),
                             tr("Close the program, then drag the new version to the Applications folder."));
#else
    // the running AppImage stays valid until it is closed
    const QString target = qEnvironmentVariable("APPIMAGE");
    const QString copy = target + ".new";
    QFile::remove(copy);
    if (QFile::copy(fileName, copy) == false ||
        QFile::setPermissions(copy, QFile::permissions(target)) == false ||
        std::rename(QFile::encodeName(copy).constData(), QFile::encodeName(target).constData()) != 0)
    {
        QFile::remove(copy);
        fail(tr("Unable to replace %1").arg(target));
        return;
    }
    QFile::remove(fileName);
    QMessageBox::information(m_window, tr("Update"),
                             tr("The new version will be used at the next start."));
#endif
}

void UpdateChecker::fail(const QString &reason)
{
    QMessageBox::warning(m_window, tr("Update"),
                         tr("The update could not be installed. Your version still works.") + "\n\n" + reason);
}
