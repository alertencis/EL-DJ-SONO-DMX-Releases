/*
  Q Light Controller Plus
  efxpatterndialog.cpp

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

#include <QDialogButtonBox>
#include <QSignalBlocker>
#include <QListWidget>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QLabel>
#include <QLineF>

#include "efxpatterndialog.h"

#define POINT_RADIUS    10
#define BORDER          34 // room for the names of the directions
#define LINE_DISTANCE   8
#define KEY_STEP        (2.0 / 255.0)

/****************************************************************************
 * Drawing area
 ****************************************************************************/

EFXPatternArea::EFXPatternArea(QWidget *parent)
    : QWidget(parent)
    , m_selected(-1)
    , m_dragging(false)
{
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void EFXPatternArea::setPoints(const QPolygonF &points)
{
    m_points = points;
    m_selected = -1;
    m_dragging = false;
    update();
    emit pointsChanged();
}

void EFXPatternArea::addPoint(const QPointF &point)
{
    if (m_points.isEmpty() || m_points.last() != point)
        m_points << point;
    m_selected = m_points.size() - 1;
    update();
    emit pointsChanged();
}

void EFXPatternArea::select(int index)
{
    m_selected = index >= 0 && index < m_points.size() ? index : -1;
    update();
    emit selectionChanged();
}

void EFXPatternArea::drawDirections(QPainter &painter, const QRectF &area, bool outside)
{
    QFont font = painter.font();
    font.setPixelSize(13);
    font.setBold(true);
    painter.setFont(font);

    const qreal size = 20;
    const qreal shift = outside ? size + POINT_RADIUS + 2 : 0;
    painter.drawText(QRectF(area.left(), area.top() - shift, area.width(), size), Qt::AlignCenter,
                     EFXPatternDialog::tr("Up"));
    painter.drawText(QRectF(area.left(), area.bottom() - size + shift, area.width(), size), Qt::AlignCenter,
                     EFXPatternDialog::tr("Down"));

    /* On the sides, the text is turned to stay narrow */
    for (int side = -1; side <= 1; side += 2)
    {
        painter.save();
        painter.translate(area.center().x() + side * (area.width() / 2 - size / 2 + shift), area.center().y());
        painter.rotate(side * 90);
        painter.drawText(QRectF(-area.height() / 2, -size / 2, area.height(), size), Qt::AlignCenter,
                         side < 0 ? EFXPatternDialog::tr("Left") : EFXPatternDialog::tr("Right"));
        painter.restore();
    }
}

QRectF EFXPatternArea::drawingRect() const
{
    // leave some room to grab the points placed on the borders
    const qreal side = qMin(width(), height()) - BORDER * 2;
    return QRectF((width() - side) / 2, (height() - side) / 2, side, side);
}

QPointF EFXPatternArea::toWidget(const QPointF &pt) const
{
    const QRectF area = drawingRect();
    return area.center() + pt * area.width() / 2;
}

QPointF EFXPatternArea::fromWidget(const QPointF &pos) const
{
    const QRectF area = drawingRect();
    const QPointF pt = (pos - area.center()) / (area.width() / 2);
    return QPointF(qBound(-1.0, pt.x(), 1.0), qBound(-1.0, pt.y(), 1.0));
}

int EFXPatternArea::pointAt(const QPointF &pos) const
{
    for (int i = m_points.size() - 1; i >= 0; i--)
    {
        if (QLineF(toWidget(m_points.at(i)), pos).length() <= POINT_RADIUS)
            return i;
    }
    return -1;
}

int EFXPatternArea::insertIndexAt(const QPointF &pos) const
{
    for (int i = 0; i < m_points.size(); i++)
    {
        const QPointF start = toWidget(m_points.at(i));
        const QPointF line = toWidget(m_points.at((i + 1) % m_points.size())) - start;
        const qreal squaredLength = QPointF::dotProduct(line, line);
        if (squaredLength == 0)
            continue;

        const qreal t = qBound(0.0, QPointF::dotProduct(pos - start, line) / squaredLength, 1.0);
        if (QLineF(start + line * t, pos).length() <= LINE_DISTANCE)
            return i + 1;
    }
    return m_points.size();
}

void EFXPatternArea::removePoint(int index)
{
    if (index < 0 || index >= m_points.size())
        return;

    m_points.removeAt(index);
    m_selected = -1;
    m_dragging = false;
    update();
    emit pointsChanged();
}

void EFXPatternArea::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), palette().color(QPalette::Base));

    /* Borders and crosshairs */
    const QRectF area = drawingRect();
    QColor line = palette().color(QPalette::Text);
    line.setAlpha(110);
    painter.setPen(line);
    painter.drawRect(area);
    painter.drawLine(QPointF(area.center().x(), area.top()), QPointF(area.center().x(), area.bottom()));
    painter.drawLine(QPointF(area.left(), area.center().y()), QPointF(area.right(), area.center().y()));

    painter.setPen(palette().color(QPalette::Text));
    drawDirections(painter, area, true);

    if (m_points.isEmpty())
        return;

    QPolygonF path;
    for (const QPointF &pt : m_points)
        path << toWidget(pt);

    painter.setPen(QPen(palette().color(QPalette::Text), 2));
    painter.drawPolyline(path);
    // the way back to the first point is automatic
    painter.setPen(QPen(palette().color(QPalette::Text), 2, Qt::DashLine));
    painter.drawLine(path.last(), path.first());

    /* Arrows in the middle of the lines */
    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().color(QPalette::Text));
    for (int i = 0; i < path.size(); i++)
    {
        const QLineF line(path.at(i), path.at((i + 1) % path.size()));
        if (line.length() < POINT_RADIUS * 4)
            continue;
        painter.save();
        painter.translate(line.center());
        painter.rotate(-line.angle());
        painter.drawPolygon(QPolygonF({ QPointF(8, 0), QPointF(-5, -6), QPointF(-5, 6) }));
        painter.restore();
    }

    QFont font = painter.font();
    font.setPixelSize(12);
    font.setBold(true);
    painter.setFont(font);
    for (int i = path.size() - 1; i >= 0; i--)
    {
        const bool selected = (i == m_selected);
        painter.setPen(QPen(palette().color(QPalette::Text), 1));
        painter.setBrush(palette().color(selected ? QPalette::Highlight : QPalette::Button));
        painter.drawEllipse(path.at(i), POINT_RADIUS, POINT_RADIUS);
        painter.setPen(palette().color(selected ? QPalette::HighlightedText : QPalette::ButtonText));
        painter.drawText(QRectF(path.at(i).x() - POINT_RADIUS, path.at(i).y() - POINT_RADIUS,
                                POINT_RADIUS * 2, POINT_RADIUS * 2),
                         Qt::AlignCenter, QString::number(i + 1));
    }
}

void EFXPatternArea::mousePressEvent(QMouseEvent *e)
{
    const QPointF pos = e->pos();
    const int index = pointAt(pos);

    if (e->button() == Qt::RightButton)
    {
        removePoint(index);
    }
    else if (e->button() == Qt::LeftButton)
    {
        m_selected = index;
        if (index < 0)
        {
            m_selected = insertIndexAt(pos);
            m_points.insert(m_selected, fromWidget(pos));
            emit pointsChanged();
        }
        m_dragging = true;
        update();
        emit selectionChanged();
    }
}

void EFXPatternArea::mouseMoveEvent(QMouseEvent *e)
{
    if (m_dragging == false)
        return;

    m_points[m_selected] = fromWidget(e->pos());
    update();
    emit pointsChanged();
}

void EFXPatternArea::mouseReleaseEvent(QMouseEvent *)
{
    m_dragging = false;
}

void EFXPatternArea::keyPressEvent(QKeyEvent *e)
{
    QPointF offset;
    switch (e->key())
    {
        case Qt::Key_Left: offset.setX(-KEY_STEP); break;
        case Qt::Key_Right: offset.setX(KEY_STEP); break;
        case Qt::Key_Up: offset.setY(-KEY_STEP); break;
        case Qt::Key_Down: offset.setY(KEY_STEP); break;
        case Qt::Key_Delete:
        case Qt::Key_Backspace:
            removePoint(m_selected);
            return;
        default:
            QWidget::keyPressEvent(e);
            return;
    }

    if (m_selected < 0)
        return;

    const QPointF pt = m_points.at(m_selected) + offset;
    m_points[m_selected] = QPointF(qBound(-1.0, pt.x(), 1.0), qBound(-1.0, pt.y(), 1.0));
    update();
    emit pointsChanged();
}

/****************************************************************************
 * Dialog
 ****************************************************************************/

EFXPatternDialog::EFXPatternDialog(const QPolygonF &points, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Draw a pattern"));

    QVBoxLayout *lay = new QVBoxLayout(this);

    QLabel *help = new QLabel(tr("Press the positions in the order wanted, or click in the drawing. "
                                 "Drag a point to move it, right click on it to remove it."), this);
    help->setWordWrap(true);
    lay->addWidget(help);

    m_area = new EFXPatternArea(this);
    m_area->setAccessibleName(tr("Pattern drawing area"));
    m_live = new QCheckBox(tr("Show live on the fixtures (turns them on and moves them)"), this);
    m_live->hide();

    QHBoxLayout *content = new QHBoxLayout;
    content->addWidget(m_area, 1);
    content->addWidget(createTools());
    lay->addLayout(content, 1);
    lay->addWidget(m_live);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QPushButton *clear = buttons->addButton(tr("Clear"), QDialogButtonBox::ResetRole);
    lay->addWidget(buttons);

    connect(clear, &QPushButton::clicked, this, [this]() { m_area->setPoints(QPolygonF()); });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QPushButton *ok = buttons->button(QDialogButtonBox::Ok);
    connect(m_area, &EFXPatternArea::pointsChanged, this, [this, ok, clear]()
    {
        // a movement needs at least two points
        ok->setEnabled(m_area->points().size() >= 2);
        clear->setEnabled(m_area->points().isEmpty() == false);
    });
    connect(m_area, SIGNAL(pointsChanged()), this, SLOT(slotUpdate()));
    connect(m_area, SIGNAL(selectionChanged()), this, SLOT(slotUpdate()));
    connect(m_live, SIGNAL(toggled(bool)), this, SLOT(slotUpdate()));

    m_area->setPoints(points);
}

QWidget *EFXPatternDialog::createTools()
{
    QWidget *tools = new QWidget(this);
    QVBoxLayout *lay = new QVBoxLayout(tools);
    lay->setContentsMargins(0, 0, 0, 0);

    /* Buttons placed like the positions */
    QGroupBox *positions = new QGroupBox(tr("Add a position"), tools);
    QGridLayout *grid = new QGridLayout(positions);
    for (int y = -1; y <= 1; y++)
    {
        for (int x = -1; x <= 1; x++)
        {
            const QPointF point(x, y);
            QPushButton *button = new QPushButton(positionName(point), positions);
            button->setMinimumHeight(40);
            button->setAutoDefault(false);
            connect(button, &QPushButton::clicked, this, [this, point]() { m_area->addPoint(point); });
            grid->addWidget(button, y + 1, x + 1);
        }
    }
    lay->addWidget(positions);

    const QList<QPair<QString, QPolygonF>> movements =
    {
        { tr("Left and right"), QPolygonF({ QPointF(-1, 0), QPointF(1, 0) }) },
        { tr("Up and down"), QPolygonF({ QPointF(0, -1), QPointF(0, 1) }) },
        { tr("Diagonal"), QPolygonF({ QPointF(-1, 1), QPointF(1, -1) }) },
        { tr("Square"), QPolygonF({ QPointF(-1, -1), QPointF(1, -1), QPointF(1, 1), QPointF(-1, 1) }) },
        { tr("Cross"), QPolygonF({ QPointF(-1, 0), QPointF(1, 0), QPointF(0, 0),
                                   QPointF(0, -1), QPointF(0, 1), QPointF(0, 0) }) },
        { tr("Zigzag"), QPolygonF({ QPointF(-1, 1), QPointF(-0.5, -1), QPointF(0, 1),
                                    QPointF(0.5, -1), QPointF(1, 1) }) }
    };
    QComboBox *ready = new QComboBox(tools);
    ready->addItem(tr("Start from a ready-made movement..."));
    for (const QPair<QString, QPolygonF> &movement : movements)
        ready->addItem(movement.first, movement.second);
    connect(ready, QOverload<int>::of(&QComboBox::activated), this, [this, ready](int index)
    {
        if (index > 0)
            m_area->setPoints(ready->itemData(index).value<QPolygonF>());
        ready->setCurrentIndex(0);
    });
    lay->addWidget(ready);

    m_steps = new QListWidget(tools);
    m_steps->setAccessibleName(tr("Order of the positions"));
    connect(m_steps, &QListWidget::currentRowChanged, this, [this](int row) { m_area->select(row); });
    lay->addWidget(m_steps, 1);

    return tools;
}

QString EFXPatternDialog::positionName(const QPointF &point)
{
    const int x = point.x() < -0.33 ? 0 : point.x() > 0.33 ? 2 : 1;
    const int y = point.y() < -0.33 ? 0 : point.y() > 0.33 ? 2 : 1;
    const QString names[3][3] =
    {
        { tr("Up left"), tr("Up"), tr("Up right") },
        { tr("Left"), tr("Center"), tr("Right") },
        { tr("Down left"), tr("Down"), tr("Down right") }
    };
    return names[y][x];
}

void EFXPatternDialog::setLiveAvailable(bool available)
{
    m_live->setVisible(available);
}

void EFXPatternDialog::slotUpdate()
{
    const QPolygonF points = m_area->points();
    const int selected = m_area->selected();
    {
        QSignalBlocker blocker(m_steps);
        m_steps->clear();
        for (int i = 0; i < points.size(); i++)
            m_steps->addItem(QString("%1. %2").arg(i + 1).arg(positionName(points.at(i))));
        m_steps->setCurrentRow(selected);
    }

    if (selected >= 0 || m_live->isChecked() == false)
        emit liveChanged(m_live->isChecked(), selected >= 0 ? points.at(selected) : QPointF());
    else
        emit liveChanged(true, points.isEmpty() ? QPointF() : points.first());
}
