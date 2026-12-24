#include "glass_surface.hpp"
#include <QPainter>
#include <QLinearGradient>
#include <QPainterPath>

GlassSurface::GlassSurface(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_StyledBackground, true);
    setAutoFillBackground(false);
}

void GlassSurface::setGlassOpacity(int opacity) {
    glass_opacity_ = qBound(120, opacity, 248);
    update();
}

void GlassSurface::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QRectF bounds = rect().adjusted(1.0, 1.0, -1.0, -1.0);
    QPainterPath shape;
    shape.addRoundedRect(bounds, 28.0, 28.0);

    QLinearGradient glass(bounds.topLeft(), bounds.bottomRight());
    glass.setColorAt(0.0, QColor(255, 255, 255, qMin(245, glass_opacity_ + 20)));
    glass.setColorAt(0.42, QColor(224, 224, 224, glass_opacity_));
    glass.setColorAt(1.0, QColor(164, 164, 164, qMax(110, glass_opacity_ - 38)));
    painter.fillPath(shape, glass);

    QLinearGradient reflection(bounds.topLeft(), QPointF(bounds.right(), bounds.top() + bounds.height() * 0.42));
    reflection.setColorAt(0.0, QColor(255, 255, 255, 48));
    reflection.setColorAt(0.55, QColor(255, 255, 255, 8));
    reflection.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter.fillPath(shape, reflection);

    painter.setPen(QPen(QColor(255, 255, 255, 155), 1.0));
    painter.drawPath(shape);
    painter.setPen(QPen(QColor(45, 45, 45, 38), 1.0));
    painter.drawRoundedRect(bounds.adjusted(1.0, 1.0, -1.0, -1.0), 27.0, 27.0);
}
