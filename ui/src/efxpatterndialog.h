/*
  Q Light Controller Plus
  efxpatterndialog.h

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

#ifndef EFXPATTERNDIALOG_H
#define EFXPATTERNDIALOG_H

#include <QPolygonF>
#include <QDialog>
#include <QWidget>

class QListWidget;
class QCheckBox;

/** @addtogroup ui_functions
 * @{
 */

/** Area where the points of an EFX custom pattern are drawn with the mouse */
class EFXPatternArea final : public QWidget
{
    Q_OBJECT

public:
    EFXPatternArea(QWidget *parent = 0);

    /** Get/Set the points, in the -1.0/+1.0 range */
    QPolygonF points() const { return m_points; }
    void setPoints(const QPolygonF &points);

    QSize sizeHint() const override { return QSize(440, 440); }
    QSize minimumSizeHint() const override { return QSize(300, 300); }

    /** Add a point at the end. Ignored if the last one is already there */
    void addPoint(const QPointF &point);

    /** The point being edited, or -1 */
    int selected() const { return m_selected; }
    void select(int index);

    /** Write up, down, left and right on the borders of $area */
    static void drawDirections(QPainter &painter, const QRectF &area, bool outside);

signals:
    void pointsChanged();
    void selectionChanged();

protected:
    void paintEvent(QPaintEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;

private:
    /** Square and centered area used for drawing */
    QRectF drawingRect() const;
    QPointF toWidget(const QPointF &pt) const;
    QPointF fromWidget(const QPointF &pos) const;

    /** Index of the point under $pos or -1 */
    int pointAt(const QPointF &pos) const;

    /** Index to use to add a point at $pos: in the middle of a line when
     *  it is on it, otherwise after the last point */
    int insertIndexAt(const QPointF &pos) const;

    void removePoint(int index);

private:
    QPolygonF m_points;
    int m_selected;
    bool m_dragging;
};

class EFXPatternDialog final : public QDialog
{
    Q_OBJECT

public:
    EFXPatternDialog(const QPolygonF &points, QWidget *parent = 0);

    QPolygonF points() const { return m_area->points(); }

    /** Offer to move the real fixtures while drawing. Hidden otherwise */
    void setLiveAvailable(bool available);

    /** Name of a position, "Up left" for example */
    static QString positionName(const QPointF &point);

signals:
    /** Where the fixtures must go. $live is false when they must be released */
    void liveChanged(bool live, const QPointF &point);

private slots:
    void slotUpdate();

private:
    QWidget *createTools();

private:
    EFXPatternArea *m_area;
    QListWidget *m_steps;
    QCheckBox *m_live;
};

/** @} */

#endif
