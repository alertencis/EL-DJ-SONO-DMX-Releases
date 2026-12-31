/*
  Q Light Controller Plus
  monitor3dview.cpp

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

#include <QOpenGLContext>
#include <QSurfaceFormat>
#include <QTreeWidgetItem>
#include <QDoubleSpinBox>
#include <QSignalBlocker>
#include <QListWidget>
#include <QPushButton>
#include <QMessageBox>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QTreeWidget>
#include <QLineEdit>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QQmlEngine>
#include <QComboBox>
#include <QSettings>
#include <QToolBar>
#include <QSlider>
#include <QKeyEvent>
#include <QLabel>

#include "../../../qmlui/fixtureutils.h"
#include "../../../qmlui/mainview3d.h"
#include "monitorproperties.h"
#include "monitor3dview.h"
#include "qlccapability.h"
#include "qlcconfig.h"
#include "qlcfile.h"
#include "fixture.h"
#include "doc.h"

#define SETTINGS_QUALITY "monitor/3dquality"
#define SETTINGS_SMOKE   "monitor/3dsmoke"
#define SETTINGS_LIGHT   "monitor/3dlight"
#define SETTINGS_LIBRARY "monitor/3dlibrary"

/** An object of the scene library */
struct SceneObject
{
    /** Name of the mesh in resources/meshes/scene. NULL: start of a category */
    const char *mesh;
    const char *name;
    /** Height in meters where things are put on it. 0: on its top */
    double deck;
    /** It is usually put on something else, like a table */
    bool small;
};

static const SceneObject sceneObjects[] =
{
    { NULL, QT_TRANSLATE_NOOP("Monitor3DView", "Stands and trusses"), 0, false },
    { "stand_bar_6", QT_TRANSLATE_NOOP("Monitor3DView", "Tripod with a bar, 3 spots on each side"), 0, false },
    { "stand_bar_4", QT_TRANSLATE_NOOP("Monitor3DView", "Tripod with a bar, 2 spots on each side"), 0, false },
    { "stand_bar_2", QT_TRANSLATE_NOOP("Monitor3DView", "Tripod with a small bar, 2 spots"), 0, false },
    { "stand_double_bar", QT_TRANSLATE_NOOP("Monitor3DView", "Tripod with two bars, 8 spots"), 0, false },
    { "stand_single", QT_TRANSLATE_NOOP("Monitor3DView", "Tripod without bar"), 0, false },
    { "stand_winch", QT_TRANSLATE_NOOP("Monitor3DView", "Wind-up stand"), 0, false },
    { "gantry_tube", QT_TRANSLATE_NOOP("Monitor3DView", "Two tripods and a tube"), 0, false },
    { "gantry_stands", QT_TRANSLATE_NOOP("Monitor3DView", "Two tripods and a truss"), 0, false },
    { "tube_bar", QT_TRANSLATE_NOOP("Monitor3DView", "Tube, 3 m"), 0, false },
    { "truss_square_1", QT_TRANSLATE_NOOP("Monitor3DView", "Square truss, 1 m"), 0, false },
    { "truss_square_2", QT_TRANSLATE_NOOP("Monitor3DView", "Square truss, 2 m"), 0, false },
    { "truss_square_3", QT_TRANSLATE_NOOP("Monitor3DView", "Square truss, 3 m"), 0, false },
    { "truss_triangle", QT_TRANSLATE_NOOP("Monitor3DView", "Triangular truss, 2 m"), 0, false },
    { "truss_ladder", QT_TRANSLATE_NOOP("Monitor3DView", "Ladder truss, 2 m"), 0, false },
    { "totem_1", QT_TRANSLATE_NOOP("Monitor3DView", "Truss totem, 1 m"), 0, false },
    { "totem_2", QT_TRANSLATE_NOOP("Monitor3DView", "Truss totem, 2 m"), 0, false },
    { "totem_cover", QT_TRANSLATE_NOOP("Monitor3DView", "Totem with a white cover, 2 m"), 0, false },
    { "truss_gate", QT_TRANSLATE_NOOP("Monitor3DView", "Truss gate, 4 x 3 m"), 0, false },
    { "ground_support", QT_TRANSLATE_NOOP("Monitor3DView", "Truss structure, 6 x 4 m"), 0, false },
    { NULL, QT_TRANSLATE_NOOP("Monitor3DView", "DJ"), 0, false },
    { "table", QT_TRANSLATE_NOOP("Monitor3DView", "Folding table"), 0, false },
    { "table_cloth", QT_TRANSLATE_NOOP("Monitor3DView", "Table with a black cloth"), 0, false },
    { "booth_white", QT_TRANSLATE_NOOP("Monitor3DView", "DJ booth, white front"), 0.95, false },
    { "booth_led", QT_TRANSLATE_NOOP("Monitor3DView", "DJ booth, LED front"), 0.93, false },
    { "controller_4", QT_TRANSLATE_NOOP("Monitor3DView", "4 channel controller (DDJ-FLX10 size)"), 0, true },
    { "controller_2", QT_TRANSLATE_NOOP("Monitor3DView", "2 channel controller (DDJ-FLX4 size)"), 0, true },
    { "player", QT_TRANSLATE_NOOP("Monitor3DView", "Media player (CDJ size)"), 0, true },
    { "mixer", QT_TRANSLATE_NOOP("Monitor3DView", "DJ mixer"), 0, true },
    { "turntable", QT_TRANSLATE_NOOP("Monitor3DView", "Vinyl turntable"), 0, true },
    { "laptop", QT_TRANSLATE_NOOP("Monitor3DView", "Laptop"), 0, true },
    { "laptop_stand", QT_TRANSLATE_NOOP("Monitor3DView", "Laptop on its stand"), 0, true },
    { "mic_stand", QT_TRANSLATE_NOOP("Monitor3DView", "Microphone on its stand"), 0, false },
    { NULL, QT_TRANSLATE_NOOP("Monitor3DView", "Sound"), 0, false },
    { "speaker_stand", QT_TRANSLATE_NOOP("Monitor3DView", "Speaker on a tripod"), 0, false },
    { "speaker_sub", QT_TRANSLATE_NOOP("Monitor3DView", "Speaker on a subwoofer"), 0, false },
    { "speaker", QT_TRANSLATE_NOOP("Monitor3DView", "Speaker"), 0, false },
    { "subwoofer", QT_TRANSLATE_NOOP("Monitor3DView", "Subwoofer"), 0, false },
    { "column_speaker", QT_TRANSLATE_NOOP("Monitor3DView", "Column speaker"), 0, false },
    { "wedge", QT_TRANSLATE_NOOP("Monitor3DView", "Stage monitor"), 0, false },
    { "line_array", QT_TRANSLATE_NOOP("Monitor3DView", "Line array"), 0, false },
    { NULL, QT_TRANSLATE_NOOP("Monitor3DView", "Control and transport"), 0, false },
    { "control_desk", QT_TRANSLATE_NOOP("Monitor3DView", "Control desk (console and PC)"), 0.74, false },
    { "lighting_console", QT_TRANSLATE_NOOP("Monitor3DView", "Lighting console"), 0, true },
    { "computer", QT_TRANSLATE_NOOP("Monitor3DView", "PC and its screen"), 0, true },
    { "rack", QT_TRANSLATE_NOOP("Monitor3DView", "Rack"), 0, false },
    { "flight_case", QT_TRANSLATE_NOOP("Monitor3DView", "Flight case"), 0, false },
    { NULL, QT_TRANSLATE_NOOP("Monitor3DView", "Stage"), 0, false },
    { "riser_20", QT_TRANSLATE_NOOP("Monitor3DView", "Riser 2 x 1 m, 20 cm high"), 0, false },
    { "riser_40", QT_TRANSLATE_NOOP("Monitor3DView", "Riser 2 x 1 m, 40 cm high"), 0, false },
    { "riser_60", QT_TRANSLATE_NOOP("Monitor3DView", "Riser 2 x 1 m, 60 cm high"), 0, false },
    { "riser_100", QT_TRANSLATE_NOOP("Monitor3DView", "Riser 2 x 1 m, 1 m high"), 0, false },
    { "stairs", QT_TRANSLATE_NOOP("Monitor3DView", "Stairs"), 0, false },
    { "stage_roof", QT_TRANSLATE_NOOP("Monitor3DView", "Stage roof, 6 x 4 m"), 0, false },
    { "led_wall", QT_TRANSLATE_NOOP("Monitor3DView", "LED wall, 3 x 2 m"), 0, false },
    { "projection_screen", QT_TRANSLATE_NOOP("Monitor3DView", "Projection screen"), 0, false },
    { "tv_stand", QT_TRANSLATE_NOOP("Monitor3DView", "TV on its stand"), 0, false },
    { "curtain_black", QT_TRANSLATE_NOOP("Monitor3DView", "Black curtain, 3 x 3 m"), 0, false },
    { "curtain_white", QT_TRANSLATE_NOOP("Monitor3DView", "White curtain, 3 x 3 m"), 0, false },
    { "curtain_red", QT_TRANSLATE_NOOP("Monitor3DView", "Red curtain, 3 x 3 m"), 0, false },
    { "crowd_barrier", QT_TRANSLATE_NOOP("Monitor3DView", "Crowd barrier"), 0, false },
    { "stage_barrier", QT_TRANSLATE_NOOP("Monitor3DView", "Stage front barrier"), 0, false },
    { "cable_ramp", QT_TRANSLATE_NOOP("Monitor3DView", "Cable ramp"), 0, false },
    { NULL, QT_TRANSLATE_NOOP("Monitor3DView", "Party and people"), 0, false },
    { "person_standing", QT_TRANSLATE_NOOP("Monitor3DView", "Person"), 0, false },
    { "crowd", QT_TRANSLATE_NOOP("Monitor3DView", "Group of 12 people dancing"), 0, false },
    { "dance_floor", QT_TRANSLATE_NOOP("Monitor3DView", "Dance floor, 3 x 3 m"), 0, false },
    { "tent_3x3", QT_TRANSLATE_NOOP("Monitor3DView", "Tent, 3 x 3 m"), 0, false },
    { "tent_5x5", QT_TRANSLATE_NOOP("Monitor3DView", "Tent, 5 x 5 m"), 0, false },
    { "round_table", QT_TRANSLATE_NOOP("Monitor3DView", "Round table with 8 chairs"), 0, false },
    { "chair", QT_TRANSLATE_NOOP("Monitor3DView", "Chair"), 0, false },
    { "high_table", QT_TRANSLATE_NOOP("Monitor3DView", "High table"), 0, false },
    { "bar_counter", QT_TRANSLATE_NOOP("Monitor3DView", "Bar"), 0, false },
    { "bar_stool", QT_TRANSLATE_NOOP("Monitor3DView", "Bar stool"), 0, false },
    { "sofa", QT_TRANSLATE_NOOP("Monitor3DView", "Sofa"), 0, false },
    { "plant", QT_TRANSLATE_NOOP("Monitor3DView", "Plant"), 0, false }
};

/** The path written in the project, relative to the folder of the meshes */
static QString scenePath(const SceneObject &object)
{
    return QString("scene/%1.dae").arg(object.mesh);
}

static const SceneObject* sceneObject(const QString &path)
{
    for (const SceneObject &object : sceneObjects)
    {
        if (object.mesh != NULL && path == scenePath(object))
            return &object;
    }
    return NULL;
}

static QSurfaceFormat sceneFormat()
{
    // The scene only works with OpenGL 3.3 or later
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    return format;
}

Monitor3DView::Monitor3DView(Doc* doc, QWidget* parent)
    : QWidget(parent)
    , m_newItem(-1)
    , m_newItemBase(-1)
    , m_doc(doc)
    , m_props(doc->monitorProperties())
    , m_toolBar(new QToolBar(this))
    , m_view(NULL)
    , m_container(NULL)
    , m_scene(NULL)
{
    m_label = new QLabel(tr("Click: select - Drag or arrows: move to the sides, up and down - "
                            "With Shift: move closer or away - Ctrl + arrows: small steps\n"
                            "Right button: turn around - Middle button: shift the view - Wheel: zoom"), this);
    m_label->setWordWrap(true);
    m_label->setMargin(4);

    initToolBar();
    initLibrary();

    QVBoxLayout *vLayout = new QVBoxLayout(this);
    vLayout->setContentsMargins(0, 0, 0, 0);
    vLayout->addWidget(m_toolBar);
    m_sceneLayout = new QHBoxLayout();
    m_sceneLayout->addWidget(m_library);
    vLayout->addLayout(m_sceneLayout, 1);
    vLayout->addWidget(m_label);

    m_refreshTimer.setSingleShot(true);
    connect(&m_refreshTimer, SIGNAL(timeout()), this, SLOT(slotCreateScene()));

    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    qputenv("QT3D_RENDERER", "opengl");
    qmlRegisterUncreatableType<MonitorProperties>("org.qlcplus.classes", 1, 0, "MonitorProperties", "");
    qmlRegisterUncreatableType<QLCCapability>("org.qlcplus.classes", 1, 0, "QLCCapability", "");

    QOpenGLContext glContext;
    glContext.setFormat(sceneFormat());
    if (glContext.create() == false || glContext.format().version() < qMakePair(3, 3))
        showError(tr("OpenGL 3.3 is not available."));
    else
        refresh();
}

Monitor3DView::~Monitor3DView()
{
    destroyScene();
}

void Monitor3DView::showError(const QString& details)
{
    m_refreshTimer.disconnect(this);
    if (m_container != NULL)
        m_container->hide();
    m_library->hide();
    m_libraryAction->setEnabled(false);
    m_label->setAlignment(Qt::AlignCenter);
    m_label->setText(tr("The 3D view cannot be displayed on this computer. "
                        "The other views are still available.") + "\n" + details);
}

/****************************************************************************
 * Toolbar
 ****************************************************************************/

void Monitor3DView::initToolBar()
{
    QSettings settings;

    // same order as MonitorProperties::StageType
    QComboBox *stageCombo = new QComboBox();
    stageCombo->addItems(QStringList() << tr("Simple ground") << tr("Box") << tr("Rock stage") << tr("Theatre"));
    stageCombo->setToolTip(tr("Type of stage"));
    stageCombo->setAccessibleName(stageCombo->toolTip());
    stageCombo->setCurrentIndex(m_props->stageType());
    m_toolBar->addWidget(stageCombo);
    connect(stageCombo, SIGNAL(currentIndexChanged(int)), this, SLOT(slotStageChanged(int)));

    // same order as MainView3D::RenderQuality
    QComboBox *qualityCombo = new QComboBox();
    qualityCombo->addItems(QStringList() << tr("Low quality (no beams)") << tr("Medium quality")
                                         << tr("High quality") << tr("Ultra quality"));
    qualityCombo->setToolTip(tr("Choose a lower quality if the picture is not smooth"));
    qualityCombo->setAccessibleName(tr("Quality"));
    qualityCombo->setCurrentIndex(qBound(0, settings.value(SETTINGS_QUALITY, 1).toInt(), 3));
    m_qualityCombo = qualityCombo;
    m_toolBar->addWidget(qualityCombo);
    connect(qualityCombo, SIGNAL(currentIndexChanged(int)), this, SLOT(slotQualityChanged(int)));

    m_smokeSlider = addSlider(tr("Smoke"), tr("Amount of smoke in the beams"), settings.value(SETTINGS_SMOKE, 80).toInt());
    connect(m_smokeSlider, SIGNAL(valueChanged(int)), this, SLOT(slotSmokeChanged(int)));
    m_lightSlider = addSlider(tr("Light"), tr("Ambient light"), settings.value(SETTINGS_LIGHT, 30).toInt());
    connect(m_lightSlider, SIGNAL(valueChanged(int)), this, SLOT(slotLightChanged(int)));

    m_toolBar->addSeparator();
    m_toolBar->addAction(tr("Reset the view"), this, SLOT(slotResetCamera()));

    m_libraryAction = m_toolBar->addAction(tr("Scene objects"));
    m_libraryAction->setCheckable(true);
    m_libraryAction->setChecked(settings.value(SETTINGS_LIBRARY, true).toBool());
    m_libraryAction->setToolTip(tr("Show the library of objects and the settings of the selection"));
}

QSlider* Monitor3DView::addSlider(const QString& text, const QString& toolTip, int value)
{
    QLabel *label = new QLabel(text);
    label->setMargin(5);
    m_toolBar->addWidget(label);

    QSlider *slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 100);
    slider->setValue(value);
    slider->setMaximumWidth(100);
    slider->setToolTip(toolTip);
    slider->setAccessibleName(toolTip);
    m_toolBar->addWidget(slider);
    return slider;
}

void Monitor3DView::slotStageChanged(int index)
{
    m_props->setStageType(MonitorProperties::StageType(index));
    slotModified();
    refresh();
}

void Monitor3DView::slotQualityChanged(int index)
{
    QSettings().setValue(SETTINGS_QUALITY, index);
    refresh();
}

void Monitor3DView::slotSmokeChanged(int value)
{
    if (m_scene != NULL)
        m_scene->setSmokeAmount(value / 100.0);
    QSettings().setValue(SETTINGS_SMOKE, value);
}

void Monitor3DView::slotLightChanged(int value)
{
    if (m_scene != NULL)
        m_scene->setAmbientIntensity(value / 100.0);
    QSettings().setValue(SETTINGS_LIGHT, value);
}

void Monitor3DView::slotResetCamera()
{
    if (m_scene != NULL)
        m_scene->resetCameraPosition();
}

void Monitor3DView::slotModified()
{
    m_doc->setModified();
}

/****************************************************************************
 * Scene
 ****************************************************************************/

void Monitor3DView::refresh()
{
    m_selection.clear();
    m_selectAfterRefresh = selectedObjects();
    emit selectedFixturesCountChanged();
    m_refreshTimer.start(0);
}

void Monitor3DView::slotCreateScene()
{
    QVector3D position, upVector, viewCenter;
    const bool keepCamera = m_scene != NULL;
    if (keepCamera)
    {
        position = m_scene->cameraPosition();
        upVector = m_scene->cameraUpVector();
        viewCenter = m_scene->cameraViewCenter();
    }
    destroyScene();

    m_view = new QQuickView();
    m_view->setFormat(sceneFormat());
    m_view->setColor(Qt::black);
    m_view->setResizeMode(QQuickView::SizeRootObjectToView);
    // without this, a graphics error would close the whole application
    connect(m_view, &QQuickWindow::sceneGraphError, this,
            [this](QQuickWindow::SceneGraphError, const QString &message) { showError(message); });

    m_view->installEventFilter(this);
    m_container = QWidget::createWindowContainer(m_view, this);
    m_sceneLayout->insertWidget(0, m_container, 1);

    m_scene = new MainView3D(m_view, m_doc, this);
    m_scene->setRenderQuality(MainView3D::RenderQuality(m_qualityCombo->currentIndex()));
    m_scene->setWhiteFixtures(m_testLight);
    m_scene->setSmokeAmount(m_smokeSlider->value() / 100.0);
    m_scene->setAmbientIntensity(m_lightSlider->value() / 100.0);
    if (keepCamera)
    {
        m_scene->setCameraPosition(position);
        m_scene->setCameraUpVector(upVector);
        m_scene->setCameraViewCenter(viewCenter);
    }
    connect(m_scene, SIGNAL(genericItemsPositionChanged()), this, SLOT(slotModified()));
    connect(m_scene, SIGNAL(genericItemsPositionChanged()), this, SLOT(slotUpdatePlace()));
    connect(m_scene, SIGNAL(genericItemsListChanged()), this, SLOT(slotObjectLoaded()));
    connect(m_scene, SIGNAL(genericSelectedCountChanged()), this, SLOT(slotSceneSelectionChanged()));
    fillObjectsList();

    m_values.clear();
    foreach (Fixture *fixture, m_doc->fixtures())
    {
        if (m_props->containsFixture(fixture->id()))
            connect(fixture, SIGNAL(valuesChanged()),
                    this, SLOT(slotFixtureValuesChanged()), Qt::UniqueConnection);
    }

    // the scene adds the fixtures by itself when it is ready
    QQmlContext *context = m_view->rootContext();
    context->setContextProperty("View2D", this);
    context->setContextProperty("View3D", m_scene);
    context->setContextProperty("contextManager", this);
    context->setContextProperty("fixtureManager", this);
    context->setContextProperty("screenPixelDensity", logicalDpiX() / 25.4);
    m_view->setSource(QUrl("qrc:/3DView.qml"));
    if (m_view->status() == QQuickView::Error)
        showError(m_view->errors().first().toString());
}

void Monitor3DView::destroyScene()
{
    if (m_view == NULL)
        return;

    // the scene must be closed while everything it uses still exists
    delete m_view->rootObject();
    delete m_scene;
    m_scene = NULL;
    delete m_container; // with the view
    m_container = NULL;
    m_view = NULL;
}

void Monitor3DView::slotFixtureValuesChanged()
{
    updateFixture(qobject_cast<Fixture*>(sender()));
}

void Monitor3DView::updateFixture(Fixture *fixture)
{
    if (m_scene == NULL || fixture == NULL)
        return;

    QByteArray &previous = m_values[fixture->id()];
    const QByteArray current = fixture->channelValues();
    if (previous.size() != current.size())
        previous.clear();

    m_scene->updateFixture(fixture, previous);
    previous = current;
}

void Monitor3DView::setTestLight(const QSet<quint32> &fixtures)
{
    const QSet<quint32> changed = m_testLight | fixtures;
    m_testLight = fixtures;
    if (m_scene == NULL)
        return;
    m_scene->setWhiteFixtures(fixtures);
    foreach (quint32 id, changed)
    {
        /* All its values again, as if it was new */
        m_values.remove(id);
        if (m_props->containsFixture(id))
            updateFixture(m_doc->fixture(id));
    }
}

/****************************************************************************
 * Library of objects
 ****************************************************************************/

QDoubleSpinBox* Monitor3DView::addSpin(QGridLayout *grid, int row, int column, const QString& text,
                                       const QString& toolTip, double min, double max, double step)
{
    QDoubleSpinBox *spin = new QDoubleSpinBox();
    spin->setRange(min, max);
    spin->setSingleStep(step);
    spin->setDecimals(step < 1 ? 2 : 0);
    spin->setKeyboardTracking(false);
    spin->setToolTip(toolTip);
    spin->setAccessibleName(toolTip);
    QLabel *label = new QLabel(text);
    label->setBuddy(spin);
    grid->addWidget(label, row * 2, column);
    grid->addWidget(spin, row * 2 + 1, column);
    return spin;
}

void Monitor3DView::initLibrary()
{
    m_library = new QWidget(this);
    m_library->setFixedWidth(300);
    m_library->setVisible(m_libraryAction->isChecked());
    connect(m_libraryAction, &QAction::toggled, this, [this](bool on)
    {
        m_library->setVisible(on);
        QSettings().setValue(SETTINGS_LIBRARY, on);
    });

    QLineEdit *search = new QLineEdit();
    search->setPlaceholderText(tr("Search an object"));
    search->setAccessibleName(search->placeholderText());
    search->setClearButtonEnabled(true);
    connect(search, SIGNAL(textChanged(QString)), this, SLOT(slotSearch(QString)));

    m_objectsTree = new QTreeWidget();
    m_objectsTree->setHeaderHidden(true);
    m_objectsTree->setIconSize(QSize(44, 44));
    m_objectsTree->setIndentation(10);
    m_objectsTree->setWordWrap(true);
    m_objectsTree->setAccessibleName(tr("Library of objects"));
    const QString pictures = QLCFile::systemDirectory(MESHESDIR).absolutePath() + "/scene/%1.png";
    QTreeWidgetItem *category = NULL;
    for (const SceneObject &object : sceneObjects)
    {
        if (object.mesh == NULL)
        {
            category = new QTreeWidgetItem(m_objectsTree, QStringList(tr(object.name)));
            continue;
        }
        QTreeWidgetItem *item = new QTreeWidgetItem(category, QStringList(tr(object.name)));
        item->setIcon(0, QIcon(pictures.arg(object.mesh)));
        item->setToolTip(0, tr(object.name));
        item->setData(0, Qt::UserRole, scenePath(object));
    }
    m_objectsTree->topLevelItem(0)->setExpanded(true);
    connect(m_objectsTree, SIGNAL(itemActivated(QTreeWidgetItem*,int)), this, SLOT(slotAddObject()));

    QPushButton *addButton = new QPushButton(QIcon(":/edit_add.png"), tr("Add to the scene"));
    addButton->setToolTip(tr("Select a table first to put a controller or a PC on it"));
    connect(addButton, SIGNAL(clicked()), this, SLOT(slotAddObject()));

    m_objectsList = new QListWidget();
    m_objectsList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_objectsList->setAccessibleName(tr("Objects in the scene"));
    connect(m_objectsList, SIGNAL(itemSelectionChanged()), this, SLOT(slotListSelectionChanged()));

    m_copyButton = new QPushButton(QIcon(":/editcopy.png"), tr("Duplicate"));
    connect(m_copyButton, SIGNAL(clicked()), this, SLOT(slotDuplicateObjects()));
    m_removeButton = new QPushButton(QIcon(":/edit_remove.png"), tr("Remove"));
    connect(m_removeButton, SIGNAL(clicked()), this, SLOT(slotRemoveObjects()));
    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->addWidget(m_copyButton);
    buttons->addWidget(m_removeButton);

    /* Same moves as the arrow keys */
    QGridLayout *moves = new QGridLayout();
    moves->setSpacing(4);
    auto addMove = [this, moves](int row, int column, const QString &arrow, const QString &text, const QVector3D &direction)
    {
        QPushButton *button = new QPushButton(arrow + " " + text);
        button->setToolTip(tr("Move the selection by 10 cm, as you see it"));
        button->setAccessibleName(text);
        button->setAutoRepeat(true);
        moves->addWidget(button, row, column);
        connect(button, &QPushButton::clicked, this, [this, direction]() { moveStep(direction, 100); });
        m_moveButtons << button;
    };
    addMove(0, 0, QChar(0x2190), tr("Left"), QVector3D(-1, 0, 0));
    addMove(0, 1, QChar(0x2191), tr("Up"), QVector3D(0, 1, 0));
    addMove(0, 2, QChar(0x2192), tr("Right"), QVector3D(1, 0, 0));
    addMove(1, 0, QChar(0x2197), tr("Away"), QVector3D(0, 0, 1));
    addMove(1, 1, QChar(0x2193), tr("Down"), QVector3D(0, -1, 0));
    addMove(1, 2, QChar(0x2199), tr("Closer"), QVector3D(0, 0, -1));

    QGridLayout *grid = new QGridLayout();
    grid->setVerticalSpacing(2);
    m_place[0] = addSpin(grid, 0, 0, tr("Side (m)"), tr("Position from left to right, 0 is the middle of the stage"), -100, 100, 0.1);
    m_place[1] = addSpin(grid, 0, 1, tr("Height (m)"), tr("Height above the ground"), -100, 100, 0.1);
    m_place[2] = addSpin(grid, 0, 2, tr("Depth (m)"), tr("Position from the back to the public, 0 is the middle of the stage"), -100, 100, 0.1);
    m_angle[0] = addSpin(grid, 1, 0, tr("Tilt (°)"), tr("Lean to the front or to the back"), 0, 359, 5);
    m_angle[1] = addSpin(grid, 1, 1, tr("Turn (°)"), tr("Turn on itself"), 0, 359, 5);
    m_angle[2] = addSpin(grid, 1, 2, tr("Roll (°)"), tr("Lean to the side"), 0, 359, 5);
    m_size = addSpin(grid, 2, 0, tr("Size (%)"), tr("Size of the object, 100 is the real one"), 10, 1000, 10);
    for (int i = 0; i < 3; i++)
    {
        m_angle[i]->setWrapping(true);
        connect(m_place[i], SIGNAL(valueChanged(double)), this, SLOT(slotPlaceEdited()));
        connect(m_angle[i], SIGNAL(valueChanged(double)), this, SLOT(slotAngleEdited()));
    }
    connect(m_size, SIGNAL(valueChanged(double)), this, SLOT(slotSizeEdited()));

    QVBoxLayout *vLayout = new QVBoxLayout(m_library);
    vLayout->setContentsMargins(4, 0, 4, 0);
    vLayout->addWidget(search);
    vLayout->addWidget(m_objectsTree, 3);
    vLayout->addWidget(addButton);
    vLayout->addWidget(new QLabel(tr("Objects in the scene")));
    vLayout->addWidget(m_objectsList, 1);
    vLayout->addLayout(buttons);
    vLayout->addWidget(new QLabel(tr("Selected object or fixture")));
    vLayout->addLayout(moves);
    vLayout->addLayout(grid);

    connect(this, SIGNAL(fixturesPositionChanged()), this, SLOT(slotUpdatePlace()));
    connect(this, SIGNAL(selectedFixturesCountChanged()), this, SLOT(slotUpdatePlace()));
    slotUpdatePlace();
}

void Monitor3DView::slotSearch(const QString& text)
{
    for (int i = 0; i < m_objectsTree->topLevelItemCount(); i++)
    {
        QTreeWidgetItem *category = m_objectsTree->topLevelItem(i);
        int found = 0;
        for (int j = 0; j < category->childCount(); j++)
        {
            const bool match = category->child(j)->text(0).contains(text, Qt::CaseInsensitive);
            category->child(j)->setHidden(match == false);
            found += match;
        }
        category->setHidden(found == 0);
        category->setExpanded(text.isEmpty() ? i == 0 : found > 0);
    }
}

QList<quint32> Monitor3DView::selectedObjects() const
{
    QList<quint32> ids;
    foreach (QListWidgetItem *item, m_objectsList->selectedItems())
        ids << item->data(Qt::UserRole).toUInt();
    return ids;
}

void Monitor3DView::fillObjectsList(const QList<quint32>& selection)
{
    const QSignalBlocker blocker(m_objectsList);
    m_objectsList->clear();
    foreach (quint32 id, m_props->genericItemsID())
    {
        const SceneObject *object = sceneObject(m_props->itemResource(id));
        QListWidgetItem *item = new QListWidgetItem(object != NULL ? tr(object->name) : m_props->itemName(id), m_objectsList);
        item->setData(Qt::UserRole, id);
        item->setSelected(selection.contains(id));
    }
    slotUpdatePlace();
}

quint32 Monitor3DView::newObjectID() const
{
    const QList<quint32> ids = m_props->genericItemsID();
    return ids.isEmpty() ? 0 : ids.last() + 1; // sorted
}

void Monitor3DView::slotAddObject()
{
    QTreeWidgetItem *item = m_objectsTree->currentItem();
    if (item == NULL || item->data(0, Qt::UserRole).isNull())
        return;

    const QList<quint32> selected = selectedObjects();
    m_newItemBase = selected.count() == 1 ? int(selected.first()) : -1;
    m_newItem = newObjectID();
    // the right place depends on its size: see slotObjectLoaded()
    m_props->setItemResource(m_newItem, item->data(0, Qt::UserRole).toString());
    m_props->setItemPosition(m_newItem, m_props->gridSize() * QVector3D(500, 0, 500));
    m_props->setItemRotation(m_newItem, QVector3D());
    m_props->setItemScale(m_newItem, QVector3D(1, 1, 1));
    m_props->setItemFlags(m_newItem, 0);
    slotModified();
    refresh();
    m_selectAfterRefresh = QList<quint32>() << quint32(m_newItem);
}

void Monitor3DView::slotDuplicateObjects()
{
    QList<quint32> copies;
    foreach (quint32 id, selectedObjects())
    {
        const quint32 copy = newObjectID();
        m_props->setItemResource(copy, m_props->itemResource(id));
        m_props->setItemPosition(copy, m_props->itemPosition(id) + QVector3D(500, 0, 0));
        m_props->setItemRotation(copy, m_props->itemRotation(id));
        m_props->setItemScale(copy, m_props->itemScale(id));
        m_props->setItemFlags(copy, m_props->itemFlags(id));
        copies << copy;
    }
    if (copies.isEmpty())
        return;
    slotModified();
    refresh();
    m_selectAfterRefresh = copies;
}

void Monitor3DView::slotRemoveObjects()
{
    const QList<quint32> ids = selectedObjects();
    if (ids.isEmpty() || QMessageBox::question(this, tr("Remove"),
            tr("Remove the selected objects from the scene?")) != QMessageBox::Yes)
        return;

    foreach (quint32 id, ids)
        m_props->removeItem(id);
    slotModified();
    refresh();
}

void Monitor3DView::slotObjectLoaded()
{
    if (m_newItem >= 0 && m_scene->itemSize(m_newItem, true).isNull() == false)
    {
        const QVector3D size = m_scene->itemSize(m_newItem, true), center = m_scene->itemCenter(m_newItem, true);
        QVector3D target; // on the ground, in the middle of the stage
        bool ready = true;

        if (m_newItemBase >= 0 && m_props->containsItem(quint32(m_newItemBase)))
        {
            const QVector3D baseSize = m_scene->itemSize(m_newItemBase, true);
            const SceneObject *object = sceneObject(m_props->itemResource(m_newItem)),
                              *base = sceneObject(m_props->itemResource(m_newItemBase));
            ready = baseSize.isNull() == false;
            target = m_scene->itemCenter(m_newItemBase, true);
            target.setY(m_props->itemPosition(m_newItemBase).y() / 1000.0);
            if (object != NULL && object->small && base != NULL && base->small == false)
                target.setY(target.y() + (base->deck ? base->deck * m_props->itemScale(m_newItemBase).y() : baseSize.y()));
            else // beside the selected object
                target.setX(target.x() + (baseSize.x() + size.x()) / 2 + 0.05);
        }

        if (ready)
        {
            const quint32 id = m_newItem;
            m_newItem = m_newItemBase = -1;
            QVector3D position = m_props->itemPosition(id);
            position += QVector3D(target.x() - center.x(), 0, target.z() - center.z()) * 1000;
            position.setY(target.y() * 1000);
            m_scene->updateGenericItemPosition(id, position);
        }
    }

    foreach (quint32 id, m_selectAfterRefresh)
    {
        if (m_scene->itemSize(id, true).isNull())
            continue;
        m_selectAfterRefresh.removeAll(id);
        m_scene->setItemSelection(id, true, Qt::ControlModifier);
    }
    slotUpdatePlace();
}

void Monitor3DView::slotListSelectionChanged()
{
    if (m_scene == NULL)
        return;

    const QList<quint32> ids = selectedObjects();
    if (ids.isEmpty() == false && m_selection.isEmpty() == false)
        setItemSelection(Fixture::invalidId(), false, 0);

    m_scene->clearGenericSelection();
    foreach (quint32 id, ids)
        m_scene->setItemSelection(id, true, Qt::ControlModifier);
    slotUpdatePlace();
}

void Monitor3DView::slotSceneSelectionChanged()
{
    const QSignalBlocker blocker(m_objectsList);
    const QList<int> ids = m_scene->genericSelection();
    for (int i = 0; i < m_objectsList->count(); i++)
        m_objectsList->item(i)->setSelected(ids.contains(m_objectsList->item(i)->data(Qt::UserRole).toInt()));
    slotUpdatePlace();
}

/****************************************************************************
 * Place of the selection
 ****************************************************************************/

bool Monitor3DView::selectionPlace(QVector3D &place, QVector3D &angle) const
{
    const QList<quint32> objects = selectedObjects();
    if (m_scene == NULL || (objects.isEmpty() && m_selection.isEmpty()))
        return false;

    QVector3D position;
    if (objects.isEmpty())
    {
        const quint32 id = m_selection.first();
        const quint32 fid = FixtureUtils::itemFixtureID(id);
        const quint16 head = FixtureUtils::itemHeadIndex(id), linked = FixtureUtils::itemLinkedIndex(id);
        position = m_props->fixturePosition(fid, head, linked);
        angle = m_props->fixtureRotation(fid, head, linked);
        place = m_scene->itemCenter(id, false);
    }
    else
    {
        position = m_props->itemPosition(objects.first());
        angle = m_props->itemRotation(objects.first());
        place = m_scene->itemCenter(objects.first(), true);
    }
    place.setY(position.y() / 1000.0);
    return true;
}

void Monitor3DView::slotUpdatePlace()
{
    const QList<quint32> objects = selectedObjects();
    QVector3D place, angle;
    const bool any = selectionPlace(place, angle);

    for (int i = 0; i < 3; i++)
    {
        const QSignalBlocker blockPlace(m_place[i]), blockAngle(m_angle[i]);
        m_place[i]->setEnabled(any && objects.count() + m_selection.count() == 1);
        m_place[i]->setValue(place[i]);
        m_angle[i]->setEnabled(any);
        m_angle[i]->setValue((qRound(angle[i]) % 360 + 360) % 360);
    }
    foreach (QPushButton *button, m_moveButtons)
        button->setEnabled(any);
    const QSignalBlocker blockSize(m_size);
    m_size->setEnabled(objects.isEmpty() == false);
    m_size->setValue(objects.isEmpty() ? 100 : m_props->itemScale(objects.first()).x() * 100);
    m_copyButton->setEnabled(objects.isEmpty() == false);
    m_removeButton->setEnabled(objects.isEmpty() == false);
}

QList<QPair<quint32, bool>> Monitor3DView::selectedItems() const
{
    QList<QPair<quint32, bool>> items;
    foreach (quint32 id, selectedObjects())
        items << qMakePair(id, true);
    foreach (quint32 id, m_selection)
        items << qMakePair(id, false);
    return items;
}

QVector3D Monitor3DView::selectionCenter() const
{
    const QList<QPair<quint32, bool>> items = selectedItems();
    QVector3D sum;
    for (const QPair<quint32, bool> &item : items)
        sum += m_scene->itemCenter(item.first, item.second);
    return items.isEmpty() ? sum : sum / items.count();
}

void Monitor3DView::moveSelection(QVector3D shift)
{
    const QList<QPair<quint32, bool>> items = selectedItems();
    if (m_scene == NULL || items.isEmpty())
        return;

    const bool walls = m_props->stageType() == MonitorProperties::StageBox;
    for (const QPair<quint32, bool> &item : items)
    {
        const QVector3D half = m_scene->itemSize(item.first, item.second) / 2;
        const QVector3D center = m_scene->itemCenter(item.first, item.second);
        const QVector3D free = m_props->gridSize() / 2 - half;
        /* What is already outside can come back, and not go further */
        shift.setY(qMax(shift.y(), qMin(0.0f, (half.y() - center.y()) * 1000)));
        if (walls)
        {
            shift.setX(qBound(qMin(0.0f, (-free.x() - center.x()) * 1000), shift.x(), qMax(0.0f, (free.x() - center.x()) * 1000)));
            shift.setZ(qMax(shift.z(), qMin(0.0f, (-free.z() - center.z()) * 1000)));
        }
    }

    foreach (quint32 id, selectedObjects())
        m_scene->updateGenericItemPosition(id, m_props->itemPosition(id) + shift);
    if (m_selection.isEmpty() == false)
        setFixturesPosition(m_selection.count() == 1 ? fixturesPosition() + shift : shift);
    slotModified();
    slotUpdatePlace();
}

void Monitor3DView::moveStep(QVector3D direction, float millimeters)
{
    if (m_scene == NULL)
        return;
    /* Along the walls: the closest direction to the right of the camera */
    const QVector3D side = QVector3D::crossProduct(m_scene->cameraViewCenter() - m_scene->cameraPosition(),
                                                   m_scene->cameraUpVector());
    const QVector3D right = qAbs(side.x()) >= qAbs(side.z()) ? QVector3D(side.x() < 0 ? -1 : 1, 0, 0)
                                                             : QVector3D(0, 0, side.z() < 0 ? -1 : 1);
    const QVector3D up(0, 1, 0);
    moveSelection((right * direction.x() + up * direction.y() +
                   QVector3D::crossProduct(up, right) * direction.z()) * millimeters);
}

bool Monitor3DView::eventFilter(QObject *object, QEvent *event)
{
    if (object == m_view && event->type() == QEvent::KeyPress)
    {
        const QKeyEvent *key = static_cast<QKeyEvent *>(event);
        const bool depth = key->modifiers() & Qt::ShiftModifier;
        QVector3D direction;
        switch (key->key())
        {
            case Qt::Key_Left: direction.setX(-1); break;
            case Qt::Key_Right: direction.setX(1); break;
            case Qt::Key_Up: direction[depth ? 2 : 1] = 1; break;
            case Qt::Key_Down: direction[depth ? 2 : 1] = -1; break;
            default: return QWidget::eventFilter(object, event);
        }
        moveStep(direction, key->modifiers() & Qt::ControlModifier ? 10 : 100);
        return true;
    }
    return QWidget::eventFilter(object, event);
}

void Monitor3DView::slotPlaceEdited()
{
    QVector3D place, angle, shift;
    if (selectionPlace(place, angle) == false)
        return;
    // the values are rounded: only touch the axis that was changed
    for (int i = 0; i < 3; i++)
    {
        if (qAbs(m_place[i]->value() - place[i]) > 0.0051)
            shift[i] = (m_place[i]->value() - place[i]) * 1000;
    }

    moveSelection(shift);
}

void Monitor3DView::slotAngleEdited()
{
    int axis = 0;
    while (axis < 2 && sender() != m_angle[axis])
        axis++;
    const float degrees = m_angle[axis]->value();

    foreach (quint32 id, selectedObjects())
    {
        QVector3D angle = m_props->itemRotation(id);
        angle[axis] = degrees;
        m_scene->updateGenericItemRotation(id, angle);
    }
    foreach (quint32 id, m_selection)
    {
        const quint32 fid = FixtureUtils::itemFixtureID(id);
        const quint16 head = FixtureUtils::itemHeadIndex(id), linked = FixtureUtils::itemLinkedIndex(id);
        QVector3D angle = m_props->fixtureRotation(fid, head, linked);
        angle[axis] = degrees;
        m_props->setFixtureRotation(fid, head, linked, angle);
        m_scene->updateFixtureRotation(id, angle);
    }
    slotModified();
}

void Monitor3DView::slotSizeEdited()
{
    const float scale = m_size->value() / 100.0;
    foreach (quint32 id, selectedObjects())
        m_scene->updateGenericItemScale(id, QVector3D(scale, scale, scale));
    slotModified();
}

/****************************************************************************
 * Called by the scene
 ****************************************************************************/

QVector3D Monitor3DView::environmentSize() const
{
    return m_props->gridSize();
}

int Monitor3DView::gridUnits() const
{
    return m_props->gridUnits();
}

void Monitor3DView::enableContext(QString, bool enable, QQuickItem *item)
{
    m_scene->setContextItem(enable ? item : NULL);
    m_scene->enableContext(enable);
}

quint32 Monitor3DView::invalidFixture() const
{
    return Fixture::invalidId();
}

bool Monitor3DView::isFixtureSelected(quint32 itemID) const
{
    return m_selection.contains(itemID);
}

void Monitor3DView::setItemSelection(quint32 itemID, bool enable, int keyModifiers)
{
    QList<quint32> selection;
    if (keyModifiers != 0)
        selection = m_selection;
    selection.removeAll(itemID);
    if (enable)
        selection.append(itemID);

    if (m_scene != NULL)
    {
        if (enable && keyModifiers == 0 && m_scene->genericSelectedCount() > 0)
            m_scene->clearGenericSelection();
        foreach (quint32 id, m_selection)
            m_scene->updateFixtureSelection(id, false);
        foreach (quint32 id, selection)
            m_scene->updateFixtureSelection(id, true);
    }
    m_selection = selection;

    emit selectedFixturesCountChanged();
    emit fixturesPositionChanged();
}

QVector3D Monitor3DView::fixturesPosition() const
{
    if (m_selection.count() != 1)
        return QVector3D();

    const quint32 id = m_selection.first();
    return m_props->fixturePosition(FixtureUtils::itemFixtureID(id), FixtureUtils::itemHeadIndex(id),
                                    FixtureUtils::itemLinkedIndex(id));
}

void Monitor3DView::setFixturesPosition(QVector3D position)
{
    if (m_selection.isEmpty())
        return;

    foreach (quint32 id, m_selection)
    {
        const quint32 fid = FixtureUtils::itemFixtureID(id);
        const quint16 head = FixtureUtils::itemHeadIndex(id);
        const quint16 linked = FixtureUtils::itemLinkedIndex(id);

        QVector3D newPos = position;
        if (m_selection.count() > 1)
            newPos += m_props->fixturePosition(fid, head, linked);

        m_props->setFixturePosition(fid, head, linked, newPos);
        if (m_scene != NULL)
            m_scene->updateFixturePosition(id, newPos);
    }

    slotModified();
    emit fixturesPositionChanged();
}

// alone, since the Qt3D namespaces must not reach the other headers
#include "moc_monitor3dview.cpp"
