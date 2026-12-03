#pragma once
#include <QMainWindow>
#include "engine/Game.h"

class ChessBoardWidget;
class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    enum class Mode { TwoPlayers, PlayWhite, PlayBlack };

    Game game_;
    Mode mode_ = Mode::TwoPlayers;
    int gameId_ = 0;
    bool engineThinking_ = false;
    bool startedWithBlack_ = false;
    int startMoveNumber_ = 1;

    ChessBoardWidget* boardWidget_;
    QLabel* statusLabel_;
    QTableWidget* historyTable_;
    QComboBox* modeCombo_;
    QPushButton* undoButton_;

    void newGame();
    void loadPosition(const std::string& fen);
    void undo();
    void flipBoard();
    void loadFen();
    void copyFen();

    void onMoveMade();
    void updateUi();
    void updateHistory();
    void updateStatus();

    bool engineToMove() const;
    void scheduleEngineMove();
    void playEngineMove(int gameId);
};
