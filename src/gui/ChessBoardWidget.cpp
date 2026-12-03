#include "gui/ChessBoardWidget.h"
#include <QCursor>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

namespace {

const QColor LIGHT_SQUARE(240, 217, 181);
const QColor DARK_SQUARE(181, 136, 99);
const QColor LAST_MOVE(205, 210, 106, 150);
const QColor SELECTED(20, 85, 30, 110);
const QColor TARGET(20, 85, 30, 90);

QChar solidGlyph(PieceType type) {
    switch (type) {
        case PieceType::King:   return QChar(0x265A);
        case PieceType::Queen:  return QChar(0x265B);
        case PieceType::Rook:   return QChar(0x265C);
        case PieceType::Bishop: return QChar(0x265D);
        case PieceType::Knight: return QChar(0x265E);
        case PieceType::Pawn:   return QChar(0x265F);
        case PieceType::None:   break;
    }
    return QChar(' ');
}

QChar outlineGlyph(PieceType type) {
    return QChar(solidGlyph(type).unicode() - 6);
}

QFont pieceFont(int pixelSize) {
    QFont font;
    font.setFamilies({"Segoe UI Symbol", "DejaVu Sans", "Noto Sans Symbols2"});
    font.setPixelSize(pixelSize);
    return font;
}

QPainterPath glyphPath(QChar glyph, const QFont& font, const QPointF& center) {
    QPainterPath path;
    path.addText(0, 0, font, QString(glyph));
    path.translate(center - path.boundingRect().center());
    return path;
}

}

ChessBoardWidget::ChessBoardWidget(Game* game, QWidget* parent)
    : QWidget(parent), game_(game) {
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

QSize ChessBoardWidget::sizeHint() const { return {640, 640}; }
QSize ChessBoardWidget::minimumSizeHint() const { return {320, 320}; }

void ChessBoardWidget::setFlipped(bool flipped) {
    flipped_ = flipped;
    update();
}

void ChessBoardWidget::setInteractive(bool interactive) {
    interactive_ = interactive;
    if (!interactive) clearSelection();
    update();
}

void ChessBoardWidget::refresh() {
    clearSelection();
    update();
}

QRectF ChessBoardWidget::boardRect() const {
    const double side = std::min(width(), height());
    return {(width() - side) / 2.0, (height() - side) / 2.0, side, side};
}

QRectF ChessBoardWidget::squareRect(Square sq) const {
    const QRectF board = boardRect();
    const double size = board.width() / 8.0;
    const int col = flipped_ ? 7 - fileOf(sq) : fileOf(sq);
    const int row = flipped_ ? rankOf(sq) : 7 - rankOf(sq);
    return {board.left() + col * size, board.top() + row * size, size, size};
}

Square ChessBoardWidget::squareAt(const QPointF& pos) const {
    const QRectF board = boardRect();
    if (!board.contains(pos)) return NO_SQUARE;

    const double size = board.width() / 8.0;
    const int col = std::clamp(static_cast<int>((pos.x() - board.left()) / size), 0, 7);
    const int row = std::clamp(static_cast<int>((pos.y() - board.top()) / size), 0, 7);
    const int file = flipped_ ? 7 - col : col;
    const int rank = flipped_ ? row : 7 - row;
    return makeSquare(file, rank);
}

void ChessBoardWidget::select(Square sq) {
    selected_ = sq;
    selectedMoves_.clear();
    for (const Move& m : game_->legalMoves()) {
        if (m.from == sq) selectedMoves_.push_back(m);
    }
}

void ChessBoardWidget::clearSelection() {
    selected_ = NO_SQUARE;
    selectedMoves_.clear();
    dragging_ = false;
}

bool ChessBoardWidget::isTarget(Square sq) const {
    return std::any_of(selectedMoves_.begin(), selectedMoves_.end(),
                       [sq](const Move& m) { return m.to == sq; });
}

PieceType ChessBoardWidget::askPromotion() {
    const Color color = game_->board().turn;
    const std::pair<PieceType, QString> options[] = {
        {PieceType::Queen, "Queen"}, {PieceType::Rook, "Rook"},
        {PieceType::Bishop, "Bishop"}, {PieceType::Knight, "Knight"},
    };

    QMenu menu(this);
    QFont font = menu.font();
    font.setPointSize(font.pointSize() + 4);
    menu.setFont(font);

    for (const auto& [type, name] : options) {
        const QChar glyph = color == Color::White ? outlineGlyph(type) : solidGlyph(type);
        QAction* action = menu.addAction(QString(glyph) + "  " + name);
        action->setData(static_cast<int>(type));
    }

    QAction* chosen = menu.exec(QCursor::pos());
    return chosen ? static_cast<PieceType>(chosen->data().toInt()) : PieceType::None;
}

bool ChessBoardWidget::tryMove(Square to) {
    std::vector<Move> candidates;
    for (const Move& m : selectedMoves_) {
        if (m.to == to) candidates.push_back(m);
    }
    if (candidates.empty()) return false;

    Move move = candidates.front();
    if (candidates.size() > 1) {
        const PieceType promotion = askPromotion();
        if (promotion == PieceType::None) {
            clearSelection();
            update();
            return false;
        }
        move.promotion = promotion;
    }

    clearSelection();
    const bool played = game_->play(move);
    update();
    if (played) emit moveMade();
    return played;
}

void ChessBoardWidget::mousePressEvent(QMouseEvent* event) {
    if (!interactive_ || event->button() != Qt::LeftButton) return;

    const QPointF pos = event->position();
    const Square sq = squareAt(pos);

    if (sq != NO_SQUARE && selected_ != NO_SQUARE && isTarget(sq)) {
        tryMove(sq);
        return;
    }

    const Board& board = game_->board();
    if (sq != NO_SQUARE && !board.board[sq].isEmpty() && board.board[sq].color == board.turn) {
        select(sq);
        dragging_ = true;
        dragPos_ = pos;
    } else {
        clearSelection();
    }
    update();
}

void ChessBoardWidget::mouseMoveEvent(QMouseEvent* event) {
    const Square sq = squareAt(event->position());
    const Board& board = game_->board();
    const bool canPick = interactive_ && sq != NO_SQUARE && !board.board[sq].isEmpty() &&
                         board.board[sq].color == board.turn;
    setCursor(dragging_ ? Qt::ClosedHandCursor
                        : (canPick || (sq != NO_SQUARE && isTarget(sq)) ? Qt::PointingHandCursor : Qt::ArrowCursor));

    if (dragging_) {
        dragPos_ = event->position();
        update();
    }
}

void ChessBoardWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (!dragging_ || event->button() != Qt::LeftButton) return;
    dragging_ = false;

    const Square sq = squareAt(event->position());
    if (sq != NO_SQUARE && sq != selected_ && isTarget(sq)) {
        tryMove(sq);
        return;
    }
    update();
}

void ChessBoardWidget::drawPiece(QPainter& painter, const Piece& piece, const QRectF& rect) const {
    const QFont font = pieceFont(static_cast<int>(rect.height() * 0.82));
    const QPointF center = rect.center();
    const QPainterPath solid = glyphPath(solidGlyph(piece.type), font, center);

    painter.setPen(Qt::NoPen);
    if (piece.color == Color::White) {
        painter.setBrush(QColor(250, 250, 250));
        painter.drawPath(solid);
        painter.setBrush(QColor(25, 25, 25));
        painter.drawPath(glyphPath(outlineGlyph(piece.type), font, center));
    } else {
        painter.setPen(QPen(QColor(25, 25, 25), rect.height() * 0.02));
        painter.setBrush(QColor(25, 25, 25));
        painter.drawPath(solid);
    }
}

void ChessBoardWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const Board& board = game_->board();
    const double size = boardRect().width() / 8.0;

    for (Square sq = 0; sq < NUM_SQUARES; sq++) {
        const bool light = (fileOf(sq) + rankOf(sq)) % 2 == 1;
        painter.fillRect(squareRect(sq), light ? LIGHT_SQUARE : DARK_SQUARE);
    }

    if (!game_->moves().empty()) {
        const Move& last = game_->moves().back();
        painter.fillRect(squareRect(last.from), LAST_MOVE);
        painter.fillRect(squareRect(last.to), LAST_MOVE);
    }

    if (selected_ != NO_SQUARE) painter.fillRect(squareRect(selected_), SELECTED);

    if (board.inCheck()) {
        const QRectF rect = squareRect(board.kingSquare[colorIndex(board.turn)]);
        QRadialGradient gradient(rect.center(), rect.width() * 0.6);
        gradient.setColorAt(0.0, QColor(255, 0, 0, 230));
        gradient.setColorAt(0.5, QColor(230, 0, 0, 150));
        gradient.setColorAt(1.0, QColor(170, 0, 0, 0));
        painter.fillRect(rect, gradient);
    }

    for (Square sq = 0; sq < NUM_SQUARES; sq++) {
        if (board.board[sq].isEmpty() || (dragging_ && sq == selected_)) continue;
        drawPiece(painter, board.board[sq], squareRect(sq));
    }

    painter.setPen(Qt::NoPen);
    for (const Move& m : selectedMoves_) {
        const QRectF rect = squareRect(m.to);
        if (m.isCapture) {
            QPainterPath ring;
            ring.addRect(rect);
            ring.addEllipse(rect.center(), rect.width() * 0.5, rect.height() * 0.5);
            painter.setBrush(TARGET);
            painter.drawPath(ring);
        } else {
            painter.setBrush(TARGET);
            painter.drawEllipse(rect.center(), size * 0.16, size * 0.16);
        }
    }

    QFont coordFont = font();
    coordFont.setPixelSize(std::max(9, static_cast<int>(size * 0.16)));
    coordFont.setBold(true);
    painter.setFont(coordFont);

    for (int i = 0; i < 8; i++) {
        const Square fileSq = makeSquare(i, flipped_ ? 7 : 0);
        const QRectF fileRect = squareRect(fileSq).adjusted(size * 0.06, size * 0.04, -size * 0.06, -size * 0.04);
        painter.setPen(((fileOf(fileSq) + rankOf(fileSq)) % 2 == 1) ? DARK_SQUARE : LIGHT_SQUARE);
        painter.drawText(fileRect, Qt::AlignRight | Qt::AlignBottom, QString(QChar('a' + i)));

        const Square rankSq = makeSquare(flipped_ ? 7 : 0, i);
        const QRectF rankRect = squareRect(rankSq).adjusted(size * 0.06, size * 0.04, -size * 0.06, -size * 0.04);
        painter.setPen(((fileOf(rankSq) + rankOf(rankSq)) % 2 == 1) ? DARK_SQUARE : LIGHT_SQUARE);
        painter.drawText(rankRect, Qt::AlignLeft | Qt::AlignTop, QString::number(i + 1));
    }

    if (dragging_ && selected_ != NO_SQUARE) {
        const QRectF rect(dragPos_.x() - size / 2, dragPos_.y() - size / 2, size, size);
        drawPiece(painter, board.board[selected_], rect);
    }
}
