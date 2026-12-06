#include "gui/MainWindow.h"
#include "gui/ChessBoardWidget.h"
#include "gui/EvalBar.h"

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
#include <QVBoxLayout>
#include <QtConcurrent>
#include <cmath>
#include <cstdlib>

namespace {

constexpr int MATE_THRESHOLD = MATE - 1000;

bool isMateScore(int score) {
    return std::abs(score) >= MATE_THRESHOLD;
}

QString formatScore(int whiteScore) {
    if (isMateScore(whiteScore)) return whiteScore > 0 ? "+M" : "-M";
    return QString("%1%2").arg(whiteScore >= 0 ? "+" : "-").arg(std::abs(whiteScore) / 100.0, 0, 'f', 2);
}

QString formatBarText(int whiteScore) {
    if (isMateScore(whiteScore)) return "M";
    const double pawns = std::abs(whiteScore) / 100.0;
    return pawns >= 10 ? QString::number(static_cast<int>(pawns)) : QString::number(pawns, 'f', 1);
}

double whiteShare(int whiteScore) {
    if (isMateScore(whiteScore)) return whiteScore > 0 ? 1.0 : 0.0;
    return 1.0 / (1.0 + std::exp(-whiteScore / 250.0));
}

}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Chess Engine");

    boardWidget_ = new ChessBoardWidget(&game_, this);
    evalBar_ = new EvalBar(boardWidget_, this);
    watcher_ = new QFutureWatcher<Node>(this);

    statusLabel_ = new QLabel(this);
    QFont statusFont = statusLabel_->font();
    statusFont.setPointSize(statusFont.pointSize() + 2);
    statusFont.setBold(true);
    statusLabel_->setFont(statusFont);
    statusLabel_->setWordWrap(true);

    evalLabel_ = new QLabel("+0.00", this);
    QFont evalFont = evalLabel_->font();
    evalFont.setPointSize(evalFont.pointSize() + 10);
    evalFont.setBold(true);
    evalLabel_->setFont(evalFont);

    bestMoveLabel_ = new QLabel(this);
    bestMoveLabel_->setStyleSheet("color: palette(placeholder-text);");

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

    auto* evalBox = new QGroupBox("Evaluation", this);
    auto* evalLayout = new QVBoxLayout(evalBox);
    evalLayout->addWidget(evalLabel_);
    evalLayout->addWidget(bestMoveLabel_);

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
    sideLayout->addWidget(evalBox);
    sideLayout->addWidget(gameBox);
    sideLayout->addWidget(positionBox);
    sideLayout->addWidget(historyBox, 1);

    auto* central = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(8);
    mainLayout->addWidget(evalBar_);
    mainLayout->addWidget(boardWidget_, 1);
    mainLayout->addSpacing(4);
    mainLayout->addWidget(sidePanel);
    setCentralWidget(central);
    resize(1040, 680);

    connect(watcher_, &QFutureWatcher<Node>::finished, this, &MainWindow::onAnalysisFinished);
    connect(boardWidget_, &ChessBoardWidget::moveMade, this, &MainWindow::positionChanged);
    connect(newButton, &QPushButton::clicked, this, &MainWindow::newGame);
    connect(undoButton_, &QPushButton::clicked, this, &MainWindow::undo);
    connect(flipButton, &QPushButton::clicked, this, &MainWindow::flipBoard);
    connect(loadFenButton, &QPushButton::clicked, this, &MainWindow::loadFen);
    connect(copyFenButton, &QPushButton::clicked, this, &MainWindow::copyFen);
    connect(modeCombo_, &QComboBox::currentIndexChanged, this, [this](int index) {
        mode_ = static_cast<Mode>(index);
        newGame();
    });

    positionChanged();
}

MainWindow::~MainWindow() {
    watcher_->waitForFinished();
}

void MainWindow::newGame() {
    if (mode_ == Mode::PlayWhite) boardWidget_->setFlipped(false);
    if (mode_ == Mode::PlayBlack) boardWidget_->setFlipped(true);
    evalBar_->setFlipped(boardWidget_->isFlipped());
    loadPosition(START_FEN);
}

void MainWindow::loadPosition(const std::string& fen) {
    game_.reset(fen);
    hasEngineEval_ = false;
    startedWithBlack_ = game_.board().turn == Color::Black;
    startMoveNumber_ = game_.board().fullMoveNumber;
    positionChanged();
}

void MainWindow::undo() {
    if (!game_.undo()) return;
    while (mode_ != Mode::TwoPlayers && engineToMove() && game_.undo()) {}
    hasEngineEval_ = false;
    positionChanged();
}

void MainWindow::flipBoard() {
    boardWidget_->setFlipped(!boardWidget_->isFlipped());
    evalBar_->setFlipped(boardWidget_->isFlipped());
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

void MainWindow::positionChanged() {
    positionId_++;
    engineThinking_ = false;
    boardWidget_->refresh();
    startAnalysis();
    updateUi();
}

bool MainWindow::engineToMove() const {
    if (mode_ == Mode::TwoPlayers) return false;
    const Color engineColor = (mode_ == Mode::PlayWhite) ? Color::Black : Color::White;
    return game_.board().turn == engineColor;
}

void MainWindow::startAnalysis() {
    const GameStatus status = game_.status();
    if (status != GameStatus::Ongoing) {
        showGameResult(status);
        boardWidget_->setInteractive(false);
        return;
    }

    engineThinking_ = engineToMove();
    boardWidget_->setInteractive(!engineThinking_);

    if (mode_ != Mode::TwoPlayers && !engineThinking_) {
        if (!hasEngineEval_) clearEvaluation();
        return;
    }

    bestMoveLabel_->setText("Analyzing...");

    if (watcher_->isRunning()) return;

    analysisId_ = positionId_;
    Board board = game_.board();
    const int depth = DEPTH - 1;
    watcher_->setFuture(QtConcurrent::run([board, depth]() mutable { return findBestMove(board, depth); }));
}

void MainWindow::onAnalysisFinished() {
    if (analysisId_ != positionId_) {
        startAnalysis();
        return;
    }

    const Node result = watcher_->result();
    const int whiteScore = game_.board().turn == Color::White ? result.score : -result.score;
    showEvaluation(whiteScore);

    if (engineThinking_ && engineToMove()) {
        game_.play(result.move);
        hasEngineEval_ = true;
        bestMoveLabel_->setText("Engine played: " + QString::fromStdString(game_.sanMoves().back()));
        positionChanged();
        return;
    }

    bestMoveLabel_->setText("Best move: " + QString::fromStdString(moveToString(result.move)));
}

void MainWindow::showEvaluation(int whiteScore) {
    evalLabel_->setText(formatScore(whiteScore));
    evalBar_->setEvaluation(whiteShare(whiteScore), formatBarText(whiteScore));
}

void MainWindow::clearEvaluation() {
    evalLabel_->setText(QString::fromUtf8("\u2014"));
    bestMoveLabel_->clear();
    evalBar_->setEvaluation(0.5, QString());
}

void MainWindow::showGameResult(GameStatus status) {
    bestMoveLabel_->clear();
    if (status == GameStatus::Checkmate) {
        const bool whiteWins = game_.board().turn == Color::Black;
        evalLabel_->setText(whiteWins ? "1-0" : "0-1");
        evalBar_->setEvaluation(whiteWins ? 1.0 : 0.0, whiteWins ? "1-0" : "0-1");
    } else {
        evalLabel_->setText(QString::fromUtf8("½-½"));
        evalBar_->setEvaluation(0.5, QString::fromUtf8("½"));
    }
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
