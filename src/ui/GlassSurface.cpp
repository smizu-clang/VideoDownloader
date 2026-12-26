#include "GlassSurface.h"

#include <QPainter>
#include <QRadialGradient>

GlassSurface::GlassSurface(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
}

void GlassSurface::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF area = rect();
    QLinearGradient base(area.topLeft(), area.bottomRight());
    base.setColorAt(0, QColor("#101b35"));
    base.setColorAt(0.55, QColor("#172a46"));
    base.setColorAt(1, QColor("#241b3f"));
    painter.fillRect(area, base);

    auto glow = [&painter, &area](QPointF position, qreal radius, QColor color) {
        const QPointF center(area.width() * position.x(), area.height() * position.y());
        QRadialGradient gradient(center, qMax(area.width(), area.height()) * radius);
        gradient.setColorAt(0, color);
        color.setAlpha(0);
        gradient.setColorAt(1, color);
        painter.fillRect(area, gradient);
    };
    glow({0.08, 0.08}, 0.66, QColor(40, 150, 205, 145));
    glow({0.95, 0.25}, 0.57, QColor(110, 75, 205, 150));
    glow({0.35, 1.05}, 0.6, QColor(16, 150, 155, 105));
}

QString GlassSurface::styleSheet()
{
    return R"(
        QWidget { color: #f0f5ff; font-size: 14pt; }
        QLabel#title { font-size: 28pt; font-weight: 700; color: #ffffff; }
        QLabel#subtitle, QLabel#secondary { color: #c6d8ee; }
        QLabel#sectionTitle { font-size: 15pt; font-weight: 600; color: #ffffff; }
        QFrame#glassPanel {
            background: qlineargradient(x1:0, y1:0, x2:0.9, y2:1,
                stop:0 rgba(64, 91, 121, 220), stop:0.45 rgba(33, 51, 76, 205),
                stop:1 rgba(40, 48, 83, 220));
            border: 1px solid rgba(195, 222, 255, 85);
            border-radius: 22px;
        }
        QLineEdit, QComboBox, QPlainTextEdit {
            background: rgba(12, 25, 45, 205);
            border: 1px solid rgba(185, 211, 246, 85);
            border-radius: 12px;
            padding: 9px 12px;
            selection-background-color: #387fbb;
        }
        QLineEdit, QComboBox { min-height: 26px; }
        QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus { border: 2px solid #8cdfff; }
        QComboBox::drop-down { width: 30px; border: none; }
        QComboBox QAbstractItemView { background: #21334c; color: #f0f5ff; selection-background-color: #35658e; }
        QPushButton {
            background: rgba(112, 145, 185, 70);
            border: 1px solid rgba(198, 222, 255, 100);
            border-radius: 14px;
            padding: 9px 16px;
            font-weight: 600;
            min-height: 24px;
        }
        QPushButton:hover { background: rgba(135, 177, 219, 110); }
        QPushButton:pressed { background: rgba(92, 136, 180, 130); }
        QPushButton#primary {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #84e6ff, stop:1 #9baaff);
            color: #102444;
            border: 1px solid #c8edff;
        }
        QPushButton#primary:hover { background: #b2edff; }
        QPushButton:disabled { color: #8495ac; background: rgba(55, 72, 95, 150); border-color: rgba(140, 160, 185, 65); }
        QPushButton#primary:disabled { color: #8495ac; background: rgba(55, 72, 95, 150); border-color: rgba(140, 160, 185, 65); }
        QProgressBar {
            background: rgba(12, 25, 45, 205);
            border: 1px solid rgba(185, 211, 246, 85);
            border-radius: 10px;
            min-height: 24px;
            text-align: center;
            color: white;
        }
        QProgressBar::chunk { border-radius: 9px; background: #357ca7; }
        QToolTip { background: #21334c; color: white; border: 1px solid #8cdfff; }
    )";
}
