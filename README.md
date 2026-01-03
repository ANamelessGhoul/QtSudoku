# Qt Sudoku

QtSudoku is a desktop Sudoku app capable of generating and solving puzzles written with Qt6. The sudoku logic is written in C while the ui is written in C++.

![Image of an in progress board in the QtSudoku app](images/usage.png)

![Image of a completed board in the QtSudoku app](images/solved.png)

## Features

- Generate Sudoku puzzles that have a unique solution.
- Find the solution to any Sudoku puzzle.
- Undo/Redo with shortcuts and menu buttons.
- Export/Load boards to share with friends.
- Saved session, never lose progress if the app is closed.

## Missing Features

- Visual UI redesign
- Step by step solving via heuristic methods
- Error check with visualizations
- Solution timer
- Remaining number counters

## Compiling

QtSudoku uses CMake. Make sure Qt6 is installed on your device, and follow the official [Qt cmake guide](https://doc.qt.io/qt-6/cmake-build-on-cmdline.html).