#include "game/game.h"
#include "window.hpp"
#include <QApplication>

extern GameState g_state;

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    GameInit();

    MainWindow window;
    window.show();

    app.exec();

    GameTerm();
}