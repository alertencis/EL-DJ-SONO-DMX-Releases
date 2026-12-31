/*
  Q Light Controller Plus
  monitor3dview.h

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

#ifndef MONITOR3DVIEW_H
#define MONITOR3DVIEW_H

#include <QVector3D>
#include <QWidget>
#include <QTimer>
#include <QHash>
#include <QList>
#include <QSet>

class MonitorProperties;
class QQuickItem;
class QComboBox;
class QQuickView;
class QTreeWidget;
class QListWidget;
class QGridLayout;
class QHBoxLayout;
class QPushButton;
class QDoubleSpinBox;
class QAction;
class MainView3D;
class QToolBar;
class QSlider;
class Fixture;
class QLabel;
class Doc;

/** \addtogroup ui_mon DMX Monitor
 * @{
 */

/**
 * The 3D scene of QLC+ 5 in a widget. The scene is written in QML and
 * sees this class as "contextManager", "fixtureManager" and "View2D".
 */
class Monitor3DView final : public QWidget
{
    Q_OBJECT
    Q_DISABLE_COPY(Monitor3DView)

    Q_PROPERTY(QVector3D environmentSize READ environmentSize CONSTANT)
    Q_PROPERTY(int gridUnits READ gridUnits CONSTANT)
    Q_PROPERTY(QVector3D fixturesPosition READ fixturesPosition WRITE setFixturesPosition NOTIFY fixturesPositionChanged)
    Q_PROPERTY(int selectedFixturesCount READ selectedFixturesCount NOTIFY selectedFixturesCountChanged)

public:
    Monitor3DView(Doc* doc, QWidget* parent);
    ~Monitor3DView();

    QToolBar* toolBar() const { return m_toolBar; }

    /** Replace the scene by a new one as soon as possible. Changing the items
     *  of a displayed scene makes Qt3D crash */
    void refresh();

    /** Fixtures shown with a white beam, whatever their DMX values are */
    void setTestLight(const QSet<quint32> &fixtures);

    /*********************************************************************
     * Called by the scene
     *********************************************************************/
public:
    QVector3D environmentSize() const;
    int gridUnits() const;

    /** Get/Set the position in millimeters of the selected fixture.
     *  When several fixtures are selected, set moves them by $position */
    QVector3D fixturesPosition() const;
    void setFixturesPosition(QVector3D position);

    int selectedFixturesCount() const { return m_selection.count(); }

    Q_INVOKABLE void enableContext(QString name, bool enable, QQuickItem *item);
    Q_INVOKABLE bool isFixtureSelected(quint32 itemID) const;
    Q_INVOKABLE void setItemSelection(quint32 itemID, bool enable, int keyModifiers);
    Q_INVOKABLE void setPositionPickPoint(QVector3D) { }
    Q_INVOKABLE quint32 invalidFixture() const;

    /** Middle of everything that is selected, in meters */
    Q_INVOKABLE QVector3D selectionCenter() const;

    /** Move everything that is selected by $shift, in millimeters, as far as the floor and the walls allow it */
    Q_INVOKABLE void moveSelection(QVector3D shift);

protected:
    /** The arrow keys, when the scene has the focus */
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    /** Move the selection by a step to the right, to the top and away, as seen by the camera */
    void moveStep(QVector3D direction, float millimeters);

signals:
    void fixturesPositionChanged();
    void selectedFixturesCountChanged();

    /*********************************************************************
     * Library of objects
     *********************************************************************/
private slots:
    void slotSearch(const QString& text);
    void slotAddObject();
    void slotDuplicateObjects();
    void slotRemoveObjects();

    /** The mesh of an object is ready: a new object can go to its place */
    void slotObjectLoaded();
    void slotListSelectionChanged();
    void slotSceneSelectionChanged();

    void slotUpdatePlace();
    void slotPlaceEdited();
    void slotAngleEdited();
    void slotSizeEdited();

private:
    void initLibrary();
    QDoubleSpinBox* addSpin(QGridLayout *grid, int row, int column, const QString& text,
                            const QString& toolTip, double min, double max, double step);
    void fillObjectsList(const QList<quint32>& selection = QList<quint32>());
    QList<quint32> selectedObjects() const;
    /** ID, and true for an object of the scene or false for a fixture */
    QList<QPair<quint32, bool>> selectedItems() const;
    quint32 newObjectID() const;

    /** Get the place in meters, from the middle of the ground, and the rotation of the first
     *  selected object or fixture. Returns false when nothing is selected */
    bool selectionPlace(QVector3D &place, QVector3D &angle) const;

private:
    QWidget* m_library;
    QAction* m_libraryAction;
    QTreeWidget* m_objectsTree;
    QListWidget* m_objectsList;
    QPushButton* m_copyButton;
    QPushButton* m_removeButton;
    QDoubleSpinBox* m_place[3];
    QDoubleSpinBox* m_angle[3];
    QDoubleSpinBox* m_size;
    QList<QPushButton*> m_moveButtons;

    /** Object that was just added, and the one that was selected then. -1: none */
    int m_newItem;
    int m_newItemBase;
    QList<quint32> m_selectAfterRefresh;

    /*********************************************************************
     * Scene
     *********************************************************************/
private slots:
    void slotCreateScene();
    void slotResetCamera();
    void slotFixtureValuesChanged();
    void slotStageChanged(int index);
    void slotQualityChanged(int index);
    void slotSmokeChanged(int value);
    void slotLightChanged(int value);
    void slotModified();

private:
    void initToolBar();
    void destroyScene();
    void updateFixture(Fixture *fixture);
    QSlider* addSlider(const QString& text, const QString& toolTip, int value);

    /** Show why the 3D cannot be displayed, instead of the scene */
    void showError(const QString& details);

private:
    Doc* m_doc;
    MonitorProperties* m_props;
    QToolBar* m_toolBar;
    QComboBox* m_qualityCombo;
    QSlider* m_smokeSlider;
    QSlider* m_lightSlider;
    QLabel* m_label;

    /** NULL when the 3D cannot be displayed */
    QQuickView* m_view;
    QWidget* m_container;
    QHBoxLayout* m_sceneLayout;
    MainView3D* m_scene;
    QTimer m_refreshTimer;

    /** Items selected with the mouse */
    QList<quint32> m_selection;

    /** Last values displayed for each fixture */
    QHash<quint32, QByteArray> m_values;

    QSet<quint32> m_testLight;
};

/** @} */

#endif
