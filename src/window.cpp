#include "window.hpp"
#include "game/game.h"
#include "game/sudoku.h"

#include <QVBoxLayout>
#include <QResizeEvent>
#include <algorithm>
#include <qaction.h>
#include <qboxlayout.h>
#include <qdebug.h>
#include <qfiledialog.h>
#include <qkeysequence.h>
#include <qlabel.h>
#include <qlayoutitem.h>
#include <qlogging.h>
#include <qobject.h>
#include <qpushbutton.h>
#include <qsizepolicy.h>
#include <qwidget.h>
#include <QMenuBar>
#include <QKeySequence>
#include <QStandardPaths>
#include <QFileDialog>
#include <QMessageBox>


extern GameState g_state;

int calculateFontSize(QFont font, QString text, int max_width, int minimum_font_size = 9);


MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    resize(800, 600);

    storagePath.mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    storagePath = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
    std::string sessionPath = storagePath.filePath("session.sav").toStdString();
    GameLoadState(sessionPath.c_str());
    

    createActions();
    createMenus();

    auto centralWidget = new QWidget(this);

    auto vLayout = new QVBoxLayout(centralWidget);
    vLayout->setContentsMargins(10, 10, 10, 10);
    

    m_sudokuWidget = new BoardAreaWidget(this);
    {
        m_sudokuWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        
        vLayout->addWidget(m_sudokuWidget, 7);
    }

    auto footer = new QWidget(this);
    {
        auto footerLayout = new QHBoxLayout(footer);

        for (int i = 0; i < NumberCount; i++)
        {
            int button_number = i + 1;
            auto button = new QPushButton(QString::number(button_number), this);
            button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            button->setCheckable(true);

            connect(button, &QPushButton::clicked, this, [button_number, this]() {
                    onNumberButtonPressed(button_number);
                });

            footerLayout->addWidget(button);
            m_numberButtons[i] = button;
        }

        footer->setLayout(footerLayout);

        vLayout->addWidget(footer, 1);
    }

    centralWidget->setLayout(vLayout);
    
    setCentralWidget(centralWidget);

    QObject::connect(m_sudokuWidget, &BoardAreaWidget::sigStateUpdated, this, &MainWindow::applyGameState);

    updateBoardSize(geometry().width(), geometry().height());
    applyGameState();

}

void MainWindow::applyGameState()
{
    std::string sessionPath = storagePath.filePath("session.sav").toStdString();
    GameSaveState(sessionPath.c_str());

    auto buttons = m_sudokuWidget->getCellButtons();

    SudokuBoard currentBoard;
    SudokuBoard initialBoard;

    GameGetBoard(&currentBoard);
    GameGetClueBoard(&initialBoard);

    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        int initialCell = initialBoard.cells[i];
        if (initialCell != SUDOKU_BLANK_CELL)
        {
            buttons[i]->setText(QString::number(initialCell));
            buttons[i]->setDisabled(true);
            continue;
        }

        buttons[i]->setDisabled(false);

        int cell = currentBoard.cells[i];
        if (cell == SUDOKU_BLANK_CELL)
        {
            buttons[i]->setText("");
        }
        else
        {
            buttons[i]->setText(QString::number(cell));
        }
    }


    bool hasSelectedNumber = GameHasSelectedNumber();
    int selectedNumber = 0;
    if (hasSelectedNumber)
    {
        GameGetSelectedNumber(&selectedNumber);
    }

    for (int i = 0; i < NumberCount; i++)
    {
        bool isSelected = hasSelectedNumber && selectedNumber == (i + 1);
        m_numberButtons[i]->setChecked(isSelected);
    }

}


void MainWindow::updateBoardSize(int width, int height)
{
    auto font = m_numberButtons[0]->font();

    int fontSize = calculateFontSize(font, "0", std::min(m_numberButtons[0]->width(), m_numberButtons[0]->height()));

    font.setPixelSize(fontSize);

    for (int i = 0; i < NumberCount; i++) {
        m_numberButtons[i]->setFont(font);
    }
} 


void MainWindow::resizeEvent(QResizeEvent *event) 
{
    QSize size = event->size();
    updateBoardSize(size.width(), size.height());
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    int key = event->key();
    
    
    if (key >= Qt::Key_0 && key <= Qt::Key_9)
    {
        int old_number = 0;
        GameGetSelectedNumber(&old_number);

        int number = key - Qt::Key_0;
        if (number == old_number)
        {
            GameSetSelectedNumber(0);
        }
        else
        {
            GameSetSelectedNumber(number);
        }
        applyGameState();
    }
}

void MainWindow::onNumberButtonPressed(int button_number)
{
    int old_number = 0;
    GameGetSelectedNumber(&old_number);
    if (old_number == button_number)
    {
        GameSetSelectedNumber(0);
    }
    else
    {
        GameSetSelectedNumber(button_number);
    }

    applyGameState();
}


void MainWindow::createActions()
{ 
    // FILE
    {
        newGameAction = new QAction(tr("&New"), this);
        QObject::connect(newGameAction, &QAction::triggered, this, 
            [this]()
            {
                GameClearUndo();
                GameNewBoard();
                applyGameState();
            });

        loadBoardAction = new QAction(tr("&Load"), this);
        QObject::connect(loadBoardAction, &QAction::triggered, this, 
            [this]()
            {
                QString str = QFileDialog::getOpenFileName(this, tr("&Open Sudoku"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), "*.txt"); 
                GError err = GameLoadBoard(str.toStdString().c_str()); 
                if (!err)
                {
                    GameClearUndo();
                }
                applyGameState();
            });

        exportBoardAction = new QAction(tr("&Export"), this);
        QObject::connect(exportBoardAction, &QAction::triggered, this, 
            [this]()
            {
                QString str = QFileDialog::getSaveFileName(this, tr("&Save Sudoku"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), "*.txt");
                GameExportBoard(str.toStdString().c_str());
            });
    }

    // Edit
    {
        undoAction = new QAction(tr("&Undo"), this);
        undoAction->setShortcut(QKeySequence(QKeySequence::StandardKey::Undo));
        QObject::connect(undoAction, &QAction::triggered, this, 
            [this]()
            {
                GameDoUndo(); 
                applyGameState();
            });

        redoAction = new QAction(tr("&Redo"), this);
        redoAction->setShortcut(QKeySequence(QKeySequence::StandardKey::Redo));
        QObject::connect(redoAction, &QAction::triggered, this, 
            [this]()
            {
                GameDoRedo(); 
                applyGameState();
            });

        clearAction = new QAction(tr("&Clear"), this);
        QObject::connect(clearAction, &QAction::triggered, this, 
            [this]()
            {
                GamePushUndo(); 
                GameClear(); 
                applyGameState();
            });
        
    }

    // Help
    {
        solveAction = new QAction(tr("&Solve"), this);
        QObject::connect(solveAction, &QAction::triggered, this, 
            [this]()
            {
                GamePushUndo();
                GError err = GameSolve(); 
                if (err == GErr_NoSolution)
                {
                    QMessageBox::critical(this, "Error", "No solution found!");
                    GameDoUndo();
                }
                if (err == GErr_ManySolutions)
                {
                    QMessageBox::warning(this, "Multiple Solutions", "More than one solution was found!");
                }
                applyGameState();
            });

        aboutAction = new QAction(tr("&About"), this);
        QObject::connect(aboutAction, &QAction::triggered, this, 
            [this]()
            {
                const QString text = 
                    "<h2>Qt Sudoku Solver v1.0</h2>"
                    "<p>Solver alogrithm inspired by <a href=\"https://www.sudokuwiki.org\">Andrew Stuart</a>.</p>"
                    "<p>Copyright &copy; 2025 <a href=\"https://www.akintug.com\">Tecelli Akintug</a></p>"
                ;

                QMessageBox::about(this, "About", text);
            });
    }
}


void MainWindow::createMenus()
{
    fileMenu = menuBar()->addMenu(tr("&File"));
    fileMenu->addAction(newGameAction);
    fileMenu->addAction(loadBoardAction);
    fileMenu->addAction(exportBoardAction);

    editMenu = menuBar()->addMenu(tr("&Edit"));
    editMenu->addAction(undoAction);
    editMenu->addAction(redoAction);
    editMenu->addAction(clearAction);

    helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(solveAction);
    helpMenu->addAction(aboutAction);

}


BoardAreaWidget::BoardAreaWidget(QWidget *parent)
    : QWidget(parent)
    , m_boardWidget(new QWidget(this))
{
    auto sudokuGridLayout = new QGridLayout();
    sudokuGridLayout->setContentsMargins(20, 20, 20, 20);

    for (int row = 0; row < BoardHeight ; row++)
    {
        for (int col = 0; col < BoardWidth; col++)
        {
            int i = row * BoardWidth + col;
            m_sudokuButtons[i] = new QPushButton(QString::number(i), this);
    
            sudokuGridLayout->addWidget(m_sudokuButtons[i], row, col);
            sudokuGridLayout->setRowStretch(row, 1);
            sudokuGridLayout->setColumnStretch(col, 1);
            m_sudokuButtons[i]->setBaseSize(40, 40);
            m_sudokuButtons[i]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

            connect(m_sudokuButtons[i], &QPushButton::clicked, this, [this, i]() {
                onCellClicked(i);
            });
        }
    }

    m_boardWidget->setLayout(sudokuGridLayout);

    updateBoardSize(geometry().width(), geometry().height());
}


void BoardAreaWidget::updateBoardSize(int width, int height)
{
    int side_length = std::min(width, height);
    m_boardWidget->setGeometry((width - side_length) / 2, (height - side_length) / 2, side_length, side_length);

    auto font = m_sudokuButtons[0]->font();
    

    int font_size = calculateFontSize(font, "0", m_boardWidget->width() / 9);

    font.setPixelSize(font_size);

    for (int i = 0; i < 81; i++) {
        m_sudokuButtons[i]->setFont(font);
    }
} 


void BoardAreaWidget::resizeEvent(QResizeEvent *event) 
{
    QSize size = event->size();
    updateBoardSize(size.width(), size.height());
}

void BoardAreaWidget::onCellClicked(int cell_index)
{
    if (GameHasSelectedNumber())
    {
        GamePushUndo();

        int number = 0;
        GameGetSelectedNumber(&number);

        int cell = 0;
        GameGetCellIndexed(cell_index, &cell);

        GError err = GErr_Success;
        if(cell == number)
        {
            err = GameSetCellIndexed(cell_index, 0);
        }
        else
        {
            err = GameSetCellIndexed(cell_index, number);
        }
        
        if (err)
        {
            qDebug() << "Failed to set cell";
            return;
        }

        emit sigStateUpdated();
    }
    else
    {
        int cell;
        GameGetCellIndexed(cell_index, &cell);
        if (cell != SUDOKU_BLANK_CELL)
        {
            GameSetSelectedNumber(cell);
        }
        emit sigStateUpdated();
    }

    if (GameIsFinished())
    {
        QMessageBox::information(this, "Finished", "Board complete!");
    }
}


int calculateFontSize(QFont font, QString text, int maxWidth, int minimumFontSize)
{
    auto fontSize = QFontMetrics(font);
    int targetWidth = maxWidth * 0.5f;

    int textWidth = fontSize.horizontalAdvance(text);
    int textHeight = font.pixelSize();

    int dominantSize = std::max(textWidth, textHeight);

    int scaledSize = font.pixelSize() * ((float)targetWidth / dominantSize);

    return std::max(scaledSize, minimumFontSize);
}