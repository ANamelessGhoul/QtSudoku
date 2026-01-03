#include "game.h"
#include "macros.h"
#include "resizable_array.h"
#include "sudoku.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

GameState g_state = { 0 };

void GameInit()
{
    g_state.selected_number = 0;
    srand(time(NULL));
}


void GameTerm()
{
    ra_free(&g_state.undo_redo);
}


void GameNewBoard()
{

    g_state.clue_board = SudokuGenerateBoard();
    g_state.board = g_state.clue_board;
}


GError GameLoadBoard(const char *board_file_path)
{
    FILE* sudoku_file = fopen(board_file_path, "r");
    if (!sudoku_file)
    {
        DEBUG_LOG("Error: Could not open file for reading %s\n", board_file_path);
        return GErr_CantOpenFile;
    }

    int index = 0;
    while (!feof(sudoku_file) || index < SUDOKU_CELL_COUNT)
    {
        char next_char = fgetc(sudoku_file);
        if (next_char == EOF)
        {
            break;
        }
        if (next_char >= '0' && next_char <= '9')
        {
            g_state.clue_board.cells[index++] = next_char - '0';
        }
        else if (next_char == ' ') 
        {
            g_state.clue_board.cells[index++] = SUDOKU_BLANK_CELL;
        }
    }

    fclose(sudoku_file);

    g_state.board = g_state.clue_board;

    return GErr_Success;
}

GError GameExportBoard(const char* export_path)
{
    FILE* sudoku_file = fopen(export_path, "w");
    if (!sudoku_file)
    {
        DEBUG_LOG("Error: Could not open file for writing %s\n", export_path);
        return GErr_CantOpenFile;
    }

    char buffer[SUDOKU_COLUMN_COUNT + 2];
    buffer[SUDOKU_COLUMN_COUNT] = '\n';
    buffer[SUDOKU_COLUMN_COUNT + 1] = '\0';
    for (int row = 0; row < SUDOKU_ROW_COUNT; row++)
    {
        for (int col = 0; col < SUDOKU_COLUMN_COUNT; col++)
        {
            int index = row * SUDOKU_COLUMN_COUNT + col;
            buffer[col] = g_state.clue_board.cells[index] + '0';
        }
        fputs(buffer, sudoku_file);
    }

    fclose(sudoku_file);

    return GErr_Success;
}

GError GameSaveState(const char* save_path)
{
    FILE* save_file = fopen(save_path, "w");
    if (!save_file)
    {
        DEBUG_LOG("Error: Could not open file for writing %s\n", save_path);
        return GErr_CantOpenFile;
    }

    char buffer[SUDOKU_CELL_COUNT + 2];
    buffer[SUDOKU_CELL_COUNT] = '\n';
    buffer[SUDOKU_CELL_COUNT + 1] = '\0';

    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        buffer[i] = '0' + g_state.clue_board.cells[i];
    }
    fputs(buffer, save_file);

    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        buffer[i] = '0' + g_state.board.cells[i];
    }
    fputs(buffer, save_file);

    fprintf(save_file, "%zu\n", g_state.undo_redo.count);
    fprintf(save_file, "%zu\n", g_state.undo_redo.position);

    for (int undo_idx = 0; undo_idx < g_state.undo_redo.count; undo_idx++)
    {
        SudokuBoard* board = &g_state.undo_redo.items[undo_idx];
        for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
        {
            buffer[i] = '0' + g_state.undo_redo.items[undo_idx].cells[i];
        }
        fputs(buffer, save_file);
    }

    fclose(save_file);


    return GErr_Success;
}

GError GameLoadState(const char* load_path)
{
    FILE* load_file = fopen(load_path, "r");
    if (!load_file)
    {
        DEBUG_LOG("Error: Could not open file for reading: %s\n", load_path);
        return GErr_CantOpenFile;
    }

    char buffer[SUDOKU_CELL_COUNT + 2];

    fgets(buffer, SUDOKU_CELL_COUNT + 2, load_file);
    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        g_state.clue_board.cells[i] = buffer[i] - '0';
    }

    fgets(buffer, SUDOKU_CELL_COUNT + 2, load_file);
    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        g_state.board.cells[i] = buffer[i] - '0';
    }

    // NOTE: Making sure the stack was freed if it was allocated
    ra_free(&g_state.undo_redo);
    size_t undo_count = 0;
    fscanf(load_file, "%zu\n", &undo_count);
    size_t undo_position;
    fscanf(load_file, "%zu\n", &undo_position);

    for (int undo_idx = 0; undo_idx < undo_count; undo_idx++)
    {
        SudokuBoard undo_board = { 0 };
        fgets(buffer, SUDOKU_CELL_COUNT + 2, load_file);
        for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
        {
            undo_board.cells[i] = buffer[i] - '0';
        }

        ra_append(&g_state.undo_redo, undo_board);
    }

    g_state.undo_redo.position = undo_position;

    fclose(load_file);

    return GErr_Success;
}

bool GameIsFinished()
{
    return SudokuBoardIsComplete(&g_state.board);
}


GError GameSolve()
{
    int solution_count = SudokuSolve(&g_state.board);
    if (solution_count == 0)
    {
        return GErr_NoSolution;
    }
    else if (solution_count > 1)
    {
        return GErr_ManySolutions;
    }
    
    return GErr_Success;
}

void GameClear()
{
    g_state.board = g_state.clue_board;
}

GError GameGetBoard(SudokuBoard* board)
{
    ASSERT(board != NULL, "Can't call " STR(GameGetBoard) " with NULL, board should never be null here!");
    *board = g_state.board;
    
    return GErr_Success;
}

GError GameGetClueBoard(SudokuBoard* board)
{
    ASSERT(board != NULL, "Can't call " STR(GameGetInitialBoard) " with NULL, board should never be null here!");
    *board = g_state.clue_board;

    return GErr_Success;
}

GError GameGetCell(int row, int column, int* cell)
{
    ASSERT(cell != NULL, "Can't call " STR(GameGetCell) " with NULL, cell should never be null here!");

    if (row < 0 || row >= SUDOKU_ROW_COUNT || column < 0 || column >= SUDOKU_COLUMN_COUNT)
    {
        DEBUG_LOG("Error: Index out of bounds\n");
        return GErr_OutOfBounds;
    }

    int index = row * SUDOKU_COLUMN_COUNT + column;
    *cell = g_state.board.cells[index];
    return GErr_Success;
}

GError GameSetCell(int row, int column, int value)
{
    if (row < 0 || row >= SUDOKU_ROW_COUNT || column < 0 || column >= SUDOKU_COLUMN_COUNT)
    {
        DEBUG_LOG("Error: Index out of bounds\n");
        return GErr_OutOfBounds;
    }

    if (value < 0 || value > SUDOKU_NUMBER_COUNT)
    {
        DEBUG_LOG("Error: Value %d is out of range, expected value in range [0, %d]\n", value, SUDOKU_NUMBER_COUNT);
        return GErr_InvalidParams;
    }

    int index = row * SUDOKU_COLUMN_COUNT + column;
    g_state.board.cells[index] = value;

    return GErr_Success;
}

GError GameGetCellIndexed(int index, int* cell)
{
    ASSERT(cell != NULL, "Can't call GameGetCell with NULL, cell should never be null here!");

    if (index < 0 || index >= SUDOKU_CELL_COUNT)
    {
        DEBUG_LOG("Error: Index out of bounds\n");
        return GErr_OutOfBounds;
    }

    *cell = g_state.board.cells[index];
    return GErr_Success;

}

GError GameSetCellIndexed(int index, int value)
{
    if (index < 0 || index >= SUDOKU_CELL_COUNT)
    {
        DEBUG_LOG("Error: Index out of bounds\n");
        return GErr_OutOfBounds;
    }

    if (value < 0 || value > SUDOKU_NUMBER_COUNT)
    {
        DEBUG_LOG("Error: Value %d is out of range, expected value in range [0, %d]\n", value, SUDOKU_NUMBER_COUNT);
        return GErr_InvalidParams;
    }

    g_state.board.cells[index] = value;
    return GErr_Success;
}

bool GameHasSelectedNumber()
{
    return g_state.selected_number != 0;
}

GError GameGetSelectedNumber(int* number)
{
    ASSERT(number != NULL, "Can't call " STR(GameGetSelectedNumber) " with NULL, number should never be null here!");

    *number = g_state.selected_number;
    return GErr_Success;
}

GError GameSetSelectedNumber(int number)
{
    if (number < 0 || number > SUDOKU_NUMBER_COUNT)
    {
        DEBUG_LOG("Error: Value %d is out of range, expected value in range [0, %d]\n", number, SUDOKU_NUMBER_COUNT);
        return GErr_InvalidParams;
    }

    g_state.selected_number = number;
    return GErr_Success;
}


// I take an action -> state pushed
// I undo -> I peek into the stack
// I take action -> count is moved to current position
// I can no longer redo
// I undo -> I peek into the stack (move position back)
// I redo -> I peek forward into the stack (move position forward)

bool GameHasUndo() 
{
    return g_state.undo_redo.position > 0;
}

bool GameHasRedo()
{
    return (g_state.undo_redo.position + 1) < g_state.undo_redo.count;
}

void GamePushUndo()
{
    g_state.undo_redo.count = g_state.undo_redo.position;
    ra_append(&g_state.undo_redo, g_state.board);
    g_state.undo_redo.position++;
}


GError GameDoUndo()
{
    if (g_state.undo_redo.position == g_state.undo_redo.count)
    {
        GamePushUndo();
        --g_state.undo_redo.position;
    }

    if (g_state.undo_redo.position == 0)
    {
        DEBUG_LOG("Error: No undo state available call " STR(GameHasUndo) " before undoing\n");
        return GErr_InvalidState;
    }

    g_state.board = g_state.undo_redo.items[--g_state.undo_redo.position];
    return GErr_Success;
}

GError GameDoRedo()
{
    if ((g_state.undo_redo.position + 1) >= g_state.undo_redo.count)
    {
        DEBUG_LOG("Error: No redo state available call " STR(GameHasRedo) " before redoing\n");
        return GErr_InvalidState;
    }

    g_state.board = g_state.undo_redo.items[++g_state.undo_redo.position];
    return GErr_Success;
}

void GameClearUndo()
{
    g_state.undo_redo.count = 0;
    g_state.undo_redo.position = 0;
}