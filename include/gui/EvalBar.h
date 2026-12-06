#pragma once
#include <QWidget>

class ChessBoardWidget;

class EvalBar : public QWidget {
    Q_OBJECT

public:
    explicit EvalBar(const ChessBoardWidget* board, QWidget* parent = nullptr);

    void setEvaluation(double whiteShare, const QString& text);
    void setFlipped(bool flipped);

    QSize sizeHint() const override { return {28, 400}; }
    QSize minimumSizeHint() const override { return {28, 100}; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const ChessBoardWidget* board_;
    double whiteShare_ = 0.5;
    QString text_;
    bool flipped_ = false;
};
