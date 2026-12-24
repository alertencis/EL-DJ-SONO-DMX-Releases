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
#include <QVBoxLayout>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QQmlEngine>
#include <QComboBox>
#include <QSettings>
#include <QToolBar>
#include <QSlider>
#include <QLabel>

#include "../../../qmlui/fixtureutils.h"
#include "../../../qmlui/mainview3d.h"
#include "monitorproperties.h"
#include "monitor3dview.h"
#include "qlccapability.h"
#include "fixture.h"
#include "doc.h"

#define SETTINGS_QUALITY "monitor/3dquality"
#define SETTINGS_SMOKE   "monitor/3dsmoke"
#define SETTINGS_LIGHT   "monitor/3dlight"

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
    , m_doc(doc)
    , m_props(doc->monitorProperties())
    , m_toolBar(new QToolBar(this))
    , m_view(NULL)
    , m_container(NULL)
    , m_scene(NULL)
{
    m_label = new QLabel(tr("Click: select - Drag: move - Shift + drag: depth - Right button: turn around - "
                            "Middle button: shift the view - Wheel: zoom"), this);
    m_label->setWordWrap(true);
    m_label->setMargin(4);

    initToolBar();

    QVBoxLayout *vLayout = new QVBoxLayout(this);
    vLayout->setContentsMargins(0, 0, 0, 0);
    vLayout->addWidget(m_toolBar);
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

    m_container = QWidget::createWindowContainer(m_view, this);
    qobject_cast<QVBoxLayout*>(layout())->insertWidget(1, m_container, 1);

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
