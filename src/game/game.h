#pragma once

#ifndef GAME_H
#define GAME_H

#include "sudoku.h"

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

#include "resizable_array.h"


typedef enum {
    GErr_Success = 0,
    GErr_OutOfBounds,
    GErr_InvalidParams,
    GErr_InvalidState,
    GErr_CantOpenFile,
    GErr_NoSolution,
    GErr_ManySolutions,
} GError;

typedef struct {
    size_t count;
    size_t capacity;
    SudokuBoard* items;
    size_t position;
} UndoRedoStack;

typedef struct {
    SudokuBoard board;
    SudokuBoard clue_board;

    int selected_number;

    UndoRedoStack undo_redo;
} GameState;

void GameInit();
void GameTerm();

void GameNewBoard();
GError GameLoadBoard(const char* board_file_path);
GError GameExportBoard(const char* export_path);

GError GameSaveState(const char* save_path);
GError GameLoadState(const char* load_path);

bool GameIsFinished();
GError GameSolve();
void GameClear();

GError GameGetBoard(SudokuBoard* board);
GError GameGetClueBoard(SudokuBoard* board);

GError GameGetCell(int row, int column, int* cell);
GError GameSetCell(int row, int column, int value);

GError GameGetCellIndexed(int index, int* cell);
GError GameSetCellIndexed(int index, int value);

bool GameHasSelectedNumber();
void GameClearSelectedNumber();
GError GameGetSelectedNumber(int* number);
GError GameSetSelectedNumber(int number);

bool GameHasUndo();
bool GameHasRedo();
void GamePushUndo();
GError GameDoUndo();
GError GameDoRedo();
void GameClearUndo();

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // GAME_H
