/*
  Q Light Controller Plus
  webremote.h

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

#ifndef WEBREMOTE_H
#define WEBREMOTE_H

#include <QObject>

class WebAccess;
class QAction;
class App;

/** Toolbar button and window that turn the web remote control on and off */
class WebRemote final : public QObject
{
    Q_OBJECT

public:
    explicit WebRemote(App *app);

    /** Start with the options of the command line, without code */
    void start(int port, bool enableAuth, const QString &passwordFile);

    /** Start if the user asked for it in the window, or in the project */
    void autoStart();

private slots:
    void slotShowWindow();
    /** The project that has just been opened has its own code */
    void slotWebCodeLoaded();

private:
    /** Start with the code of the user. False if no port is available */
    bool startWithCode();
    void create(int port, bool enableAuth, const QString &passwordFile);
    void stop();

    /** Digits to type on the phone. Created once, then remembered */
    static QString code(bool renew = false);

    /** Remember the code chosen by the user, and use it from now on */
    void changeCode(const QString &code);

    /** Addresses to open on the phone, the most likely first */
    QStringList addresses() const;

private:
    App *m_app;
    QAction *m_action;
    WebAccess *m_webAccess;
    int m_port;
    bool m_useCode;
    /** The code asked by the running remote control */
    QString m_code;
};

#endif
