#pragma once
#include <QWidget>
#include <vector>
#include "engine/Game.h"

class ChessBoardWidget : public QWidget {
    Q_OBJECT

public:
    explicit ChessBoardWidget(Game* game, QWidget* parent = nullptr);

    void setFlipped(bool flipped);
    bool isFlipped() const { return flipped_; }
    void setInteractive(bool interactive);
    void refresh();

    QRectF boardRect() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void moveMade();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    Game* game_;
    bool flipped_ = false;
    bool interactive_ = true;
    Square selected_ = NO_SQUARE;
    std::vector<Move> selectedMoves_;
    bool dragging_ = false;
    QPointF dragPos_;

    QRectF squareRect(Square sq) const;
    Square squareAt(const QPointF& pos) const;

    void select(Square sq);
    void clearSelection();
    bool isTarget(Square sq) const;
    bool tryMove(Square to);
    PieceType askPromotion();

    void drawPiece(QPainter& painter, const Piece& piece, const QRectF& rect) const;
};
