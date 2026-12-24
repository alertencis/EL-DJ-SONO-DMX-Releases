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

#include "genericdmxsource.h"
#include "efx.h"

class QDoubleSpinBox;
class QButtonGroup;
class QListWidget;
class QCheckBox;
class QComboBox;
class QSpinBox;
class QLCChannel;
class FrontView;
class Fixture;
class Doc;

/** White light on the fixtures of an EFX, to see where they aim. Only their dimmers and
 *  primary colours are used, and a shutter that would stay closed: any other channel
 *  could start an automatic program. Everything goes back to its previous value */
class FixtureLight final
{
public:
    FixtureLight(Doc *doc);
    ~FixtureLight();

    /** $real: on the real fixtures. $view3D: in the 3D view only, without any DMX.
     *  $point: also send the fixtures to this point of the pattern */
    void show(const EFX *efx, bool real, bool view3D, const QPointF *point = NULL);
    void release();

private:
    /** Set a channel, and remember its value */
    void set(const Fixture *fxi, quint32 channel, uchar value);

    /** The fixtures have received their previous values */
    bool restored();

    /** Brightest value of a dimmer that shares its channel with a strobe or a program */
    static uchar brightest(const QLCChannel *channel);

private:
    Doc *m_doc;
    GenericDMXSource m_source;
    QMap<QPair<quint32, quint32>, uchar> m_previous;
    bool m_real;
};

/** Ready to use movements that stay in front of the fixtures, on the side
 *  that faces the audience, with a test on the real fixtures.
 *
 *  All the angles are seen by the audience: 0 is straight ahead and horizontal,
 *  positive is to the right and up */
class EFXZoneDialog final : public QDialog
{
    Q_OBJECT

public:
    /** The EFX is changed immediately, and restored by Cancel */
    EFXZoneDialog(EFX *efx, Doc *doc, QWidget *parent = 0);
    ~EFXZoneDialog();

public slots:
    void accept() override;
    void reject() override;

private slots:
    void slotMovementSelected(int row);
    void slotPoseChanged();
    void slotApply();
    void slotLiveChanged();
    void slotPlaceIn3D();

private:
    /** Pan (degrees) that looks straight at the audience. $lower tells which half
     *  of the tilt is on that side. */
    int frontPan(bool cables, bool *lower) const;

    /** Read the position of the fixtures and the zone from the EFX.
     *  Returns false if its movement isn't in front of the fixtures */
    bool readZone();

    /** Stop the movement and release the fixtures */
    void stopLive();

private:
    EFX *m_efx;
    Doc *m_doc;
    EFX m_original;
    FixtureLight m_light;
    bool m_moving;
    int m_panRange;
    int m_tiltRange;

    QListWidget *m_list;
    FrontView *m_view;
    QComboBox *m_pose;
    QComboBox *m_side;
    QSpinBox *m_width;
    QSpinBox *m_height;
    QSpinBox *m_aim;
    QDoubleSpinBox *m_time;
    QCheckBox *m_swapped;
    QCheckBox *m_live;
    QCheckBox *m_light3D;
    QCheckBox *m_lightReal;
    QButtonGroup *m_positions;
};

#endif
