#pragma once
#include <QFutureWatcher>
#include <QMainWindow>
#include "engine/Game.h"
#include "engine/Search.h"

class ChessBoardWidget;
class EvalBar;
class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    enum class Mode { TwoPlayers, PlayWhite, PlayBlack };

    int DEPTH = 5;

    Game game_;
    Mode mode_ = Mode::TwoPlayers;
    int positionId_ = 0;
    int analysisId_ = -1;
    bool engineThinking_ = false;
    bool hasEngineEval_ = false;
    bool startedWithBlack_ = false;
    int startMoveNumber_ = 1;

    ChessBoardWidget* boardWidget_;
    EvalBar* evalBar_;
    QLabel* statusLabel_;
    QLabel* evalLabel_;
    QLabel* bestMoveLabel_;
    QTableWidget* historyTable_;
    QComboBox* modeCombo_;
    QPushButton* undoButton_;
    QFutureWatcher<Node>* watcher_;

    void newGame();
    void loadPosition(const std::string& fen);
    void undo();
    void flipBoard();
    void loadFen();
    void copyFen();

    void positionChanged();
    void updateUi();
    void updateHistory();
    void updateStatus();

    bool engineToMove() const;
    void startAnalysis();
    void onAnalysisFinished();
    void showEvaluation(int whiteScore);
    void clearEvaluation();
    void showGameResult(GameStatus status);
};
