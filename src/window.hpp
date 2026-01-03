#pragma once

#include "game/sudoku.h"
#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QWidget>
#include <qpushbutton.h>
#include <QDir>

constexpr int NumberCount = SUDOKU_NUMBER_COUNT;
constexpr int BoardWidth = SUDOKU_COLUMN_COUNT;
constexpr int BoardHeight = SUDOKU_ROW_COUNT;
constexpr int BoardSize = BoardWidth * BoardHeight;

class BoardAreaWidget;


class MainWindow : public QMainWindow
{
    Q_OBJECT

    BoardAreaWidget* m_sudokuWidget;
    std::array<QPushButton*, NumberCount> m_numberButtons;

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow() = default;

    void applyGameState();
    void updateBoardSize(int width, int height);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;


private:
    void onNumberButtonPressed(int button_number);

    QDir storagePath;

    void createActions();
    void createMenus();

    QMenu* fileMenu;
    QAction* newGameAction;
    QAction* loadBoardAction;
    QAction* exportBoardAction;

    QMenu* editMenu;
    QAction* undoAction;
    QAction* redoAction;
    QAction* clearAction;

    QMenu* helpMenu;
    QAction* solveAction;
    QAction* aboutAction;

};




class BoardAreaWidget : public QWidget
{
    Q_OBJECT

public:
    explicit BoardAreaWidget(QWidget *parent = nullptr);

    void updateBoardSize(int width, int height);

    std::array<QPushButton*, BoardSize>& getCellButtons() { return m_sudokuButtons; }

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void onCellClicked(int cell_index);

    QWidget* m_boardWidget;

    std::array<QPushButton*, BoardSize> m_sudokuButtons;


signals:
    void sigStateUpdated();
};