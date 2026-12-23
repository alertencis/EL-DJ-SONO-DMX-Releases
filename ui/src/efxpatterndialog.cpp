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
#include <QPushButton>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QLabel>
#include <QLineF>

#include "efxpatterndialog.h"

#define POINT_RADIUS    10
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

QRectF EFXPatternArea::drawingRect() const
{
    // leave some room to grab the points placed on the borders
    const qreal side = qMin(width(), height()) - POINT_RADIUS * 2 - 2;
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
    painter.setPen(palette().color(QPalette::Mid));
    painter.drawRect(area);
    painter.drawLine(QPointF(area.center().x(), area.top()), QPointF(area.center().x(), area.bottom()));
    painter.drawLine(QPointF(area.left(), area.center().y()), QPointF(area.right(), area.center().y()));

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

    QLabel *help = new QLabel(tr("Click to add a point, or click on a line to insert one. "
                                 "Drag a point to move it, right click on it to remove it."), this);
    help->setWordWrap(true);
    lay->addWidget(help);

    m_area = new EFXPatternArea(this);
    m_area->setAccessibleName(tr("Pattern drawing area"));
    lay->addWidget(m_area, 1);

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

    m_area->setPoints(points);
}
