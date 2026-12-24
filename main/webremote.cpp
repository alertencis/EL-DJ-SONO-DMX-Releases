/*
  Q Light Controller Plus
  webremote.cpp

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

#include <QRandomGenerator>
#include <QDesktopServices>
#include <QNetworkInterface>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QSettings>
#include <QAction>
#include <QDialog>
#include <QLabel>
#include <QUrl>

#include "virtualconsole.h"
#include "simpledesk.h"
#include "webaccess.h"
#include "webremote.h"
#include "app.h"

#define SETTINGS_WEB_CODE  "webremote/code"
#define SETTINGS_WEB_START "webremote/autostart"

#define FIRST_PORT 9999
#define PORTS_COUNT 5

WebRemote::WebRemote(App *app)
    : QObject(app)
    , m_app(app)
    , m_action(new QAction(QIcon(":/webremote.svg"), tr("Web remote control"), this))
    , m_webAccess(nullptr)
    , m_port(0)
    , m_useCode(false)
{
    m_action->setCheckable(true);
    connect(m_action, SIGNAL(triggered(bool)), this, SLOT(slotShowWindow()));
    m_app->addToolBarAction(m_action);
}

void WebRemote::start(int port, bool enableAuth, const QString &passwordFile)
{
    m_useCode = false;
    create(port ? port : FIRST_PORT, enableAuth, passwordFile);
}

void WebRemote::autoStart()
{
    if (m_webAccess == nullptr && QSettings().value(SETTINGS_WEB_START).toBool())
        startWithCode();
}

bool WebRemote::startWithCode()
{
    /* The port may be used by another program, QLC+ for example */
    for (int i = 0; i < PORTS_COUNT && m_webAccess == nullptr; i++)
        create(FIRST_PORT + i, false, QString());

    if (m_webAccess == nullptr)
        return false;

    m_useCode = true;
    m_webAccess->setAccessCode(code());
    return true;
}

void WebRemote::create(int port, bool enableAuth, const QString &passwordFile)
{
    m_webAccess = new WebAccess(m_app->doc(), VirtualConsole::instance(), SimpleDesk::instance(),
                                port, enableAuth, passwordFile, this);
    m_port = port;
    if (m_webAccess->isListening() == false)
    {
        stop();
        return;
    }

    connect(m_webAccess, SIGNAL(toggleDocMode()), m_app, SLOT(slotModeToggle()));
    connect(m_webAccess, SIGNAL(loadProject(QString)), m_app, SLOT(slotLoadDocFromMemory(QString)));
    connect(m_webAccess, SIGNAL(storeAutostartProject(QString)), m_app, SLOT(slotSaveAutostart(QString)));
    m_action->setChecked(true);
}

void WebRemote::stop()
{
    delete m_webAccess;
    m_webAccess = nullptr;
    m_action->setChecked(false);
}

QString WebRemote::code(bool renew)
{
    QSettings settings;
    QString value = settings.value(SETTINGS_WEB_CODE).toString();
    if (renew || value.isEmpty())
    {
        value = QString::number(QRandomGenerator::system()->bounded(100000, 1000000));
        settings.setValue(SETTINGS_WEB_CODE, value);
    }
    return value;
}

QStringList WebRemote::addresses() const
{
    QStringList list;
    foreach (const QNetworkInterface &card, QNetworkInterface::allInterfaces())
    {
        if (!(card.flags() & QNetworkInterface::IsRunning) || (card.flags() & QNetworkInterface::IsLoopBack))
            continue;

        foreach (const QNetworkAddressEntry &entry, card.addressEntries())
        {
            QHostAddress ip = entry.ip();
            if (ip.protocol() != QAbstractSocket::IPv4Protocol || ip.isLinkLocal())
                continue;

            QString address = QString("http://%1:%2").arg(ip.toString()).arg(m_port);
            /* Home networks before virtual cards and VPN */
            if (ip.isInSubnet(QHostAddress("192.168.0.0"), 16) && card.type() != QNetworkInterface::Virtual)
                list.prepend(address);
            else
                list.append(address);
        }
    }
    return list;
}

void WebRemote::slotShowWindow()
{
    /* The click only opens the window */
    m_action->setChecked(m_webAccess != nullptr);

    QDialog dialog(m_app);
    dialog.setWindowTitle(tr("Web remote control"));
    dialog.setMinimumWidth(440);

    QPushButton *power = new QPushButton(&dialog);
    power->setMinimumHeight(44);
    QLabel *info = new QLabel(&dialog);
    info->setWordWrap(true);
    info->setTextInteractionFlags(Qt::TextSelectableByMouse);
    QPushButton *open = new QPushButton(tr("Open on this computer"), &dialog);
    QPushButton *renew = new QPushButton(tr("New code"), &dialog);
    QCheckBox *automatic = new QCheckBox(tr("Turn on when the program starts"), &dialog);
    automatic->setChecked(QSettings().value(SETTINGS_WEB_START).toBool());
    QDialogButtonBox *close = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);

    QHBoxLayout *tools = new QHBoxLayout;
    tools->addWidget(open);
    tools->addWidget(renew);
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->addWidget(power);
    layout->addWidget(info);
    layout->addLayout(tools);
    layout->addWidget(automatic);
    layout->addWidget(close);

    auto refresh = [&]() {
        bool on = m_webAccess != nullptr;
        power->setText(on ? tr("Turn off") : tr("Turn on"));
        open->setEnabled(on);
        renew->setEnabled(on && m_useCode);
        if (on == false)
        {
            info->setText(tr("Control the virtual console from a phone or a tablet, without installing anything."));
            return;
        }

        QStringList list = addresses();
        QString text = list.isEmpty() ? tr("This computer is not connected to a network.")
                                      : tr("On the phone, connected to the same network, open:") +
                                        "<h2>" + list.takeFirst() + "</h2>";
        if (m_useCode)
            text += tr("Code:") + "<h2>" + code() + "</h2>";
        if (list.isEmpty() == false)
            text += tr("Other addresses of this computer:") + " " + list.join(", ");
        info->setText(text);
    };

    connect(power, &QPushButton::clicked, &dialog, [&]() {
        if (m_webAccess != nullptr)
            stop();
        else if (startWithCode() == false)
        {
            info->setText(tr("Unable to start: the ports %1 to %2 are already used.")
                          .arg(FIRST_PORT).arg(FIRST_PORT + PORTS_COUNT - 1));
            return;
        }
        refresh();
    });
    connect(renew, &QPushButton::clicked, &dialog, [&]() {
        /* Restart, to disconnect the devices that used the old code */
        code(true);
        stop();
        startWithCode();
        refresh();
    });
    connect(open, &QPushButton::clicked, &dialog, [this]() {
        QDesktopServices::openUrl(QUrl(QString("http://127.0.0.1:%1").arg(m_port)));
    });
    connect(automatic, &QCheckBox::toggled, &dialog, [](bool on) {
        QSettings().setValue(SETTINGS_WEB_START, on);
    });
    connect(close, SIGNAL(rejected()), &dialog, SLOT(reject()));

    refresh();
    dialog.exec();
}
