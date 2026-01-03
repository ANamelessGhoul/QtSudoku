#ifndef SUDOKU_H
#define SUDOKU_H


#ifdef __cplusplus
extern "C" {
#endif // __cplusplus


#include <stdint.h>
#include <stdbool.h>


#define SUDOKU_BLANK_CELL 0
#define SUDOKU_ROW_COUNT 9
#define SUDOKU_COLUMN_COUNT 9
#define SUDOKU_BOX_COUNT 9
#define SUDOKU_NUMBER_COUNT 9
#define SUDOKU_CELL_COUNT (SUDOKU_ROW_COUNT * SUDOKU_COLUMN_COUNT)

typedef struct {
    uint8_t cells[SUDOKU_CELL_COUNT];
} SudokuBoard;

typedef struct {
    uint32_t cell_posibilities[SUDOKU_CELL_COUNT];
} SudokuProgressiveSolverState;

SudokuBoard SudokuGenerateBoard();

// Returns number of solution and fills board if successfully solved, leaves board as is if no solutions found
int SudokuSolve(SudokuBoard* board);
bool SudokuMakeNextMove(SudokuBoard* board); // TODO: Implement heuristic solver

bool SudokuBoardIsInvalid(SudokuBoard* board);
bool SudokuBoardIsComplete(SudokuBoard* board);


#ifdef __cplusplus
}
#endif // __cplusplus

#endif // SUDOKU_H