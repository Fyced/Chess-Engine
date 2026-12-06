#include "gui/EvalBar.h"
#include "gui/ChessBoardWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

EvalBar::EvalBar(const ChessBoardWidget* board, QWidget* parent)
    : QWidget(parent), board_(board) {
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    setFixedWidth(28);
}

void EvalBar::setEvaluation(double whiteShare, const QString& text) {
    whiteShare_ = std::clamp(whiteShare, 0.0, 1.0);
    text_ = text;
    update();
}

void EvalBar::setFlipped(bool flipped) {
    flipped_ = flipped;
    update();
}

void EvalBar::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF boardArea = board_->boardRect();
    const QRectF bar(0, boardArea.top(), width(), boardArea.height());
    if (bar.height() <= 0) return;

    QPainterPath clip;
    clip.addRoundedRect(bar, 4, 4);
    painter.setClipPath(clip);

    const QColor black(64, 61, 57);
    const QColor white(242, 242, 242);
    painter.fillRect(bar, black);

    const double whiteHeight = bar.height() * whiteShare_;
    const QRectF whiteRect = flipped_
        ? QRectF(bar.left(), bar.top(), bar.width(), whiteHeight)
        : QRectF(bar.left(), bar.bottom() - whiteHeight, bar.width(), whiteHeight);
    painter.fillRect(whiteRect, white);

    painter.setClipping(false);
    painter.setPen(QPen(QColor(128, 128, 128, 90), 1));
    const double mid = bar.top() + bar.height() / 2.0;
    painter.drawLine(QPointF(bar.left(), mid), QPointF(bar.right(), mid));

    if (text_.isEmpty()) return;

    QFont font = this->font();
    font.setPixelSize(10);
    font.setBold(true);
    painter.setFont(font);

    const bool whiteAhead = whiteShare_ >= 0.5;
    const bool atBottom = (whiteAhead != flipped_);
    const QRectF textRect = atBottom
        ? QRectF(bar.left(), bar.bottom() - 20, bar.width(), 18)
        : QRectF(bar.left(), bar.top() + 2, bar.width(), 18);
    painter.setPen(whiteAhead ? black : white);
    painter.drawText(textRect, Qt::AlignCenter, text_);
}
