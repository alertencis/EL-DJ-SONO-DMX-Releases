/*
  Q Light Controller Plus
  updatechecker.h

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

#ifndef UPDATECHECKER_H
#define UPDATECHECKER_H

#include <QObject>
#include <QUrl>

class QNetworkAccessManager;
class QWidget;
class Doc;

/** @addtogroup ui
 * @{
 */

/** Look for a new version on GitHub, then download and install it if the user agrees.
 *  Without network nothing is shown: the program is often used offline */
class UpdateChecker final : public QObject
{
    Q_OBJECT

public:
    struct Update
    {
        QString version;
        QUrl url;
        QByteArray sha256;
    };

    UpdateChecker(QWidget *window, Doc *doc);

    void check(const QUrl &url = QUrl(UPDATE_URL));

    /** Read the answer of GitHub. The version is empty when there is nothing to install:
     *  same or older version, or no verifiable file whose name ends with $suffix */
    static Update parse(const QByteArray &json, const QString &current, const QString &suffix);

    /** End of the file name for this computer. Empty when the program can't be updated */
    static QString fileSuffix();

private:
    void propose(const Update &update);
    void download(const Update &update);
    void install(const QString &fileName);
    void fail(const QString &reason);

private:
    static constexpr const char *UPDATE_URL =
        "https://api.github.com/repos/alertencis/EL-DJ-SONO-DMX-Releases/releases/latest";

    QWidget *m_window;
    Doc *m_doc;
    QNetworkAccessManager *m_network;
};

/** @} */

#endif
