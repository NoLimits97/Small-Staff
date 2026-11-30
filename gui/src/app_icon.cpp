#include "app_icon.hpp"

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPixmap>
#include <QRectF>

namespace mk::gui {

namespace {

QPixmap render_icon(int size) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    const qreal radius = size * 0.22;
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0x25, 0x63, 0xEB));
    painter.drawRoundedRect(
        QRectF(0, 0, size, size), radius, radius);

    QFont font;
    font.setBold(true);
    font.setPixelSize(static_cast<int>(size * 0.62));
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(
        QRectF(0, 0, size, size),
        Qt::AlignCenter,
        QStringLiteral("М"));

    return pixmap;
}

}

QIcon make_app_icon() {
    QIcon icon;
    for (const int size : {16, 24, 32, 48, 64, 128, 256}) {
        icon.addPixmap(render_icon(size));
    }
    return icon;
}

}
