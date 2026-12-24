/*
  Q Light Controller Plus
  efxzonedialog.h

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

#ifndef EFXZONEDIALOG_H
#define EFXZONEDIALOG_H

#include <QDialog>

class GenericDMXSource;
class QCheckBox;
class QSpinBox;
class QLabel;
class EFX;
class Doc;

/** Area covered by the movement of an EFX, in degrees, and direction of the
 *  fixtures: which way is really right, left, up and down for the audience */
class EFXZoneDialog final : public QDialog
{
    Q_OBJECT

public:
    /** The EFX is changed immediately, and restored by Cancel */
    EFXZoneDialog(EFX *efx, Doc *doc, QWidget *parent = 0);

    /** Turn on the fixtures of an EFX and send them to a point of its pattern */
    static void showPoint(const EFX *efx, const Doc *doc, GenericDMXSource *source, const QPointF &point);

    /** Convert degrees to DMX steps, for a head that turns by $range degrees in all */
    static int toDmx(int degrees, int range);
    static int toDegrees(int dmx, int range);

public slots:
    void reject() override;

signals:
    /** Where the fixtures must go. $live is false when they must be released */
    void liveChanged(bool live, const QPointF &point);

private slots:
    void slotChanged();
    void slotFacingAudience();
    void slotTurnAround();

private:
    /** Read the EFX again */
    void refresh();

private:
    EFX *m_efx;
    int m_panRange;
    int m_tiltRange;
    int m_original[6];
    QPointF m_point;

    QSpinBox *m_width;
    QSpinBox *m_height;
    QSpinBox *m_pan;
    QSpinBox *m_tilt;
    QCheckBox *m_panInverted;
    QCheckBox *m_tiltInverted;
    QCheckBox *m_live;
    QLabel *m_drawing;
};

#endif
