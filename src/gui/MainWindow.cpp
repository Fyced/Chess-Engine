#include "gui/MainWindow.h"
#include "gui/ChessBoardWidget.h"
#include "engine/Search.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Chess Engine");

    boardWidget_ = new ChessBoardWidget(&game_, this);

    statusLabel_ = new QLabel(this);
    QFont statusFont = statusLabel_->font();
    statusFont.setPointSize(statusFont.pointSize() + 2);
    statusFont.setBold(true);
    statusLabel_->setFont(statusFont);
    statusLabel_->setWordWrap(true);

    modeCombo_ = new QComboBox(this);
    modeCombo_->addItems({"Two players", "Play as White vs engine", "Play as Black vs engine"});

    auto* newButton = new QPushButton("New game", this);
    undoButton_ = new QPushButton("Undo", this);
    auto* flipButton = new QPushButton("Flip board", this);
    auto* loadFenButton = new QPushButton("Load FEN", this);
    auto* copyFenButton = new QPushButton("Copy FEN", this);

    historyTable_ = new QTableWidget(0, 3, this);
    historyTable_->setHorizontalHeaderLabels({"#", "White", "Black"});
    historyTable_->verticalHeader()->hide();
    historyTable_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    historyTable_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    historyTable_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    historyTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    historyTable_->setSelectionMode(QAbstractItemView::NoSelection);
    historyTable_->setFocusPolicy(Qt::NoFocus);

    auto* gameBox = new QGroupBox("Game", this);
    auto* gameLayout = new QVBoxLayout(gameBox);
    gameLayout->addWidget(modeCombo_);
    auto* gameButtons = new QHBoxLayout;
    gameButtons->addWidget(newButton);
    gameButtons->addWidget(undoButton_);
    gameButtons->addWidget(flipButton);
    gameLayout->addLayout(gameButtons);

    auto* positionBox = new QGroupBox("Position", this);
    auto* positionLayout = new QHBoxLayout(positionBox);
    positionLayout->addWidget(loadFenButton);
    positionLayout->addWidget(copyFenButton);

    auto* historyBox = new QGroupBox("Moves", this);
    auto* historyLayout = new QVBoxLayout(historyBox);
    historyLayout->addWidget(historyTable_);

    auto* sidePanel = new QWidget(this);
    sidePanel->setFixedWidth(300);
    auto* sideLayout = new QVBoxLayout(sidePanel);
    sideLayout->setContentsMargins(0, 0, 0, 0);
    sideLayout->addWidget(statusLabel_);
    sideLayout->addWidget(gameBox);
    sideLayout->addWidget(positionBox);
    sideLayout->addWidget(historyBox, 1);

    auto* central = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(12);
    mainLayout->addWidget(boardWidget_, 1);
    mainLayout->addWidget(sidePanel);
    setCentralWidget(central);
    resize(1000, 680);

    connect(boardWidget_, &ChessBoardWidget::moveMade, this, &MainWindow::onMoveMade);
    connect(newButton, &QPushButton::clicked, this, &MainWindow::newGame);
    connect(undoButton_, &QPushButton::clicked, this, &MainWindow::undo);
    connect(flipButton, &QPushButton::clicked, this, &MainWindow::flipBoard);
    connect(loadFenButton, &QPushButton::clicked, this, &MainWindow::loadFen);
    connect(copyFenButton, &QPushButton::clicked, this, &MainWindow::copyFen);
    connect(modeCombo_, &QComboBox::currentIndexChanged, this, [this](int index) {
        mode_ = static_cast<Mode>(index);
        newGame();
    });

    updateUi();
}

void MainWindow::newGame() {
    if (mode_ == Mode::PlayWhite) boardWidget_->setFlipped(false);
    if (mode_ == Mode::PlayBlack) boardWidget_->setFlipped(true);
    loadPosition(START_FEN);
}

void MainWindow::loadPosition(const std::string& fen) {
    gameId_++;
    engineThinking_ = false;
    game_.reset(fen);
    startedWithBlack_ = game_.board().turn == Color::Black;
    startMoveNumber_ = game_.board().fullMoveNumber;

    boardWidget_->setInteractive(true);
    boardWidget_->refresh();
    updateUi();
    scheduleEngineMove();
}

void MainWindow::undo() {
    if (!game_.undo()) return;
    while (mode_ != Mode::TwoPlayers && engineToMove() && game_.undo()) {}

    gameId_++;
    engineThinking_ = false;
    boardWidget_->setInteractive(true);
    boardWidget_->refresh();
    updateUi();
    scheduleEngineMove();
}

void MainWindow::flipBoard() {
    boardWidget_->setFlipped(!boardWidget_->isFlipped());
}

void MainWindow::loadFen() {
    bool ok = false;
    const QString fen = QInputDialog::getText(this, "Load FEN", "FEN:", QLineEdit::Normal,
                                              QString::fromStdString(game_.board().toFEN()), &ok).trimmed();
    if (!ok || fen.isEmpty()) return;

    const Board test(fen.toStdString());
    if (test.kingSquare[0] == NO_SQUARE || test.kingSquare[1] == NO_SQUARE) {
        QMessageBox::warning(this, "Invalid FEN", "The position must contain both kings.");
        return;
    }
    loadPosition(fen.toStdString());
}

void MainWindow::copyFen() {
    QApplication::clipboard()->setText(QString::fromStdString(game_.board().toFEN()));
    statusBar()->showMessage("FEN copied to clipboard", 2000);
}

void MainWindow::onMoveMade() {
    updateUi();
    scheduleEngineMove();
}

bool MainWindow::engineToMove() const {
    if (mode_ == Mode::TwoPlayers) return false;
    const Color engineColor = (mode_ == Mode::PlayWhite) ? Color::Black : Color::White;
    return game_.board().turn == engineColor;
}

void MainWindow::scheduleEngineMove() {
    if (!engineToMove() || game_.status() != GameStatus::Ongoing) return;

    engineThinking_ = true;
    boardWidget_->setInteractive(false);
    updateStatus();

    const int id = gameId_;
    QTimer::singleShot(200, this, [this, id] { playEngineMove(id); });
}

void MainWindow::playEngineMove(int gameId) {
    if (gameId != gameId_ || !engineToMove()) return;

    Board board = game_.board();
    const Move move = findBestMove(board);
    game_.play(move);

    engineThinking_ = false;
    boardWidget_->setInteractive(true);
    boardWidget_->refresh();
    updateUi();
}

void MainWindow::updateUi() {
    updateStatus();
    updateHistory();
    undoButton_->setEnabled(!game_.moves().empty());
}

void MainWindow::updateStatus() {
    const Board& board = game_.board();
    const QString side = board.turn == Color::White ? "White" : "Black";
    const GameStatus status = game_.status();

    QString text;
    if (status == GameStatus::Checkmate) {
        text = QString("Checkmate - %1 wins").arg(board.turn == Color::White ? "Black" : "White");
    } else if (status != GameStatus::Ongoing) {
        text = QString::fromStdString(statusToString(status));
    } else if (engineThinking_) {
        text = "Engine is thinking...";
    } else {
        text = side + " to move" + (board.inCheck() ? " - check" : "");
    }
    statusLabel_->setText(text);
}

void MainWindow::updateHistory() {
    const auto& san = game_.sanMoves();
    const int offset = startedWithBlack_ ? 1 : 0;
    const int plies = static_cast<int>(san.size()) + offset;

    historyTable_->setRowCount((plies + 1) / 2);
    historyTable_->clearContents();

    for (int row = 0; row < historyTable_->rowCount(); row++) {
        auto* number = new QTableWidgetItem(QString("%1.").arg(startMoveNumber_ + row));
        number->setForeground(palette().color(QPalette::PlaceholderText));
        historyTable_->setItem(row, 0, number);
    }

    for (int i = 0; i < static_cast<int>(san.size()); i++) {
        const int k = i + offset;
        historyTable_->setItem(k / 2, 1 + k % 2, new QTableWidgetItem(QString::fromStdString(san[i])));
    }
    historyTable_->scrollToBottom();
}
