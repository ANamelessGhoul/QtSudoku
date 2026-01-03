#include "sudoku.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "resizable_array.h"
#include <stdio.h>

#include <time.h>

#define rand01() (rand() / ((double)RAND_MAX + 1))

typedef struct {
    // bit arrays of number presence
    unsigned int row_bits[SUDOKU_ROW_COUNT];
    unsigned int col_bits[SUDOKU_COLUMN_COUNT];
    unsigned int box_bits[SUDOKU_BOX_COUNT];

    // Sudoku board values
    unsigned int values[SUDOKU_CELL_COUNT];
} SudokuSolverIteration;

typedef struct {
    size_t count;
    size_t capacity;
    SudokuSolverIteration* items;
} SudokuSolverStack;

typedef struct {
    SudokuSolverStack stack;
} SudokuSolverState;

void SolverEliminateSingles(SudokuBoard* board, SudokuProgressiveSolverState* state);


void _SolverStateInsert(SudokuSolverIteration *state, int col, int row, int n);
void _SolverStateClear( SudokuSolverIteration *state, int row, int col );
bool _SolveFastIterative(SudokuBoard *board, int *solution_count, int solutions_required);
int _BitCount(unsigned int x);


bool _IsBoardFull(SudokuBoard* board)
{
    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        if (board->cells[i] == SUDOKU_BLANK_CELL) 
        {
            return false;
        }
    }

    return true;
}

SudokuBoard SudokuGenerateBoard()
{
    clock_t start = clock();


    SudokuBoard board = {0};
    while (true)
    {
        SudokuSolverIteration state = {0};
        // Fill in some numbers
        for (int i = 0; i < 20; i++)
        {
            while(true)
            {
                int rand_col = rand01() * SUDOKU_COLUMN_COUNT;
                int rand_row = rand01() * SUDOKU_ROW_COUNT;
                int rand_index = rand_row * SUDOKU_COLUMN_COUNT + rand_col;
                int n = rand01() * SUDOKU_NUMBER_COUNT;
                
                if( state.values[rand_index] != 0) continue;
                if( state.row_bits[rand_row] & (1 << n) ) continue;
                if( state.col_bits[rand_col] & (1 << n) ) continue;
                int box_index = ((rand_row / 3) * 3) + (rand_col / 3);
                if( state.box_bits[box_index] & (1 << n) ) continue;
                _SolverStateInsert( &state, rand_row, rand_col, n );
                board.cells[rand_index] = n + 1;

                break;
            }

        }


        int solution_count = 0;
        _SolveFastIterative(&board, &solution_count, 10 + rand01() * 5);

        printf("Initial generation: %u Solutions found!\n", solution_count);

        if (solution_count == 0)
        {
            // No solution? Try again.
            board = (SudokuBoard){0};
            continue;
        }
        break;
    }

    while (true)
    {
        int rand_index = rand01() * SUDOKU_CELL_COUNT;
        SudokuBoard candidate = board;
        candidate.cells[rand_index] = 0;
        int solution_count = 0;
        SudokuBoard temp = candidate;
        _SolveFastIterative(&temp, &solution_count, 2);
        printf("Pruning: %u Solutions found!\n", solution_count);

        if (solution_count > 1)
        {
            break;
        }
        else
        {
            board = candidate;
        }
    
    }

    double time_taken = (double)(clock() - start) * (1000 / (double)(CLOCKS_PER_SEC));
    printf("Generation time: %fms\n", time_taken);


    return board;

}

int SudokuSolve(SudokuBoard* board)
{
    clock_t start = clock();

    int solutions = 0;
    bool result = _SolveFastIterative(board, &solutions, 2);

    double time_taken = (double)(clock() - start) * (1000 / (double)(CLOCKS_PER_SEC));

    printf("%u Solutions found! Time: %fms\n", solutions, time_taken);

    return solutions;
}

bool SudokuMakeNextMove(SudokuBoard* board)
{
    SudokuProgressiveSolverState state = { 0 };
    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        if (board->cells[i] == SUDOKU_BLANK_CELL)
        {
            state.cell_posibilities[i] = ((1 << SUDOKU_NUMBER_COUNT) - 1); // Sets first 9 bits to 1
        }
        else
        {
            state.cell_posibilities[i] = 0;
        }
    }

    SolverEliminateSingles(board, &state);

    bool made_move = false;

    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        uint32_t possible_bits = state.cell_posibilities[i];
        bool has_one_bit = (possible_bits & (possible_bits - 1)) == 0;
        if (possible_bits != 0 && has_one_bit)
        {
            int num = 0;
            while (possible_bits > 0)
            {
                possible_bits = possible_bits >> 1;
                num++;
            }
            board->cells[i] = num;
            made_move = true;
        }
    }


    return made_move;
}


int SudokuBoardCompare(void* a, void* b)
{
    SudokuBoard* board_a = (SudokuBoard*)a;
    SudokuBoard* board_b = (SudokuBoard*)b;

    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        if (board_a->cells[i] != board_b->cells[i])
        {
            return false;
        }
    }

    return true;
}

size_t SudokuBoardHash(void* a)
{
    size_t sum = 0;
    SudokuBoard* board_a = (SudokuBoard*)a;

    for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
    {
        sum += board_a->cells[i] * (i + 1);
    }
    return sum;
}



bool SudokuBoardIsInvalid(SudokuBoard* board)
{
    SudokuSolverIteration state = {0};
    for (int row = 0; row < SUDOKU_ROW_COUNT; row++)
    {
        for (int col = 0; col < SUDOKU_COLUMN_COUNT; col++)
        {
            if (board->cells[row * SUDOKU_COLUMN_COUNT + col] == SUDOKU_BLANK_CELL)
            {
                continue;
            }

            int n = board->cells[row * SUDOKU_COLUMN_COUNT + col] - 1;
            if( state.row_bits[row] & (1 << n) ) return true;
            if( state.col_bits[col] & (1 << n) ) return true;
            int box_index = ((row / 3) * 3) + (col / 3);
            if( state.box_bits[box_index] & (1 << n) ) return true;
            
            _SolverStateInsert(&state, row, col, n);

        }
    }

    return false;
}

bool SudokuBoardIsComplete(SudokuBoard* board)
{
    return _IsBoardFull(board) && !SudokuBoardIsInvalid(board);
}


void SolverEliminateSingles(SudokuBoard* board, SudokuProgressiveSolverState* state)
{
    for (int cell_row = 0; cell_row < SUDOKU_ROW_COUNT; cell_row++)
    {
        for (int cell_col = 0; cell_col < SUDOKU_COLUMN_COUNT; cell_col++)
        {
            int cell_index = cell_row * SUDOKU_COLUMN_COUNT + cell_col;
            int number = board->cells[cell_index];
            if (number == SUDOKU_BLANK_CELL)
            {
                continue;
            }
            
            // Clear column
            for (int row = 0; row < SUDOKU_ROW_COUNT; row++) 
            {
                int other_index = row * SUDOKU_COLUMN_COUNT + cell_col;
                state->cell_posibilities[other_index] &= ~(1 << (number - 1));
            }

            // Clear row
            for (int col = 0; col < SUDOKU_ROW_COUNT; col++) 
            {
                int other_index = cell_row * SUDOKU_COLUMN_COUNT + col;
                state->cell_posibilities[other_index] &= ~(1 << (number - 1));
            }

            int box_row = (cell_row / 3) * 3;
            int box_col = (cell_col / 3) * 3;

            for (int row_off = 0; row_off < 3; row_off++)
            {
                for (int col_off = 0; col_off < 3; col_off++)
                {
                    int row = box_row + row_off;
                    int col = box_col + col_off;
                    int other_index = row * SUDOKU_COLUMN_COUNT + col;

                    state->cell_posibilities[other_index] &= ~(1 << (number - 1));
                }
            }
        }
    }
}




int _BitCount(unsigned int x)
{
    int count = 0;

    while(x > 0)
    {
        count += x & 1;
        x = x >> 1;
    }

    return count;
}

void _SolverStateInsert( SudokuSolverIteration *state, int row, int col, int n )
{
    state->row_bits[row] += (1 << n);
    state->col_bits[col] += (1 << n);
    int box_index = ((row / 3) * 3) + (col / 3);
    state->box_bits[box_index] += (1 << n);
    state->values[row * SUDOKU_COLUMN_COUNT + col] = n + 1;
}

void _SolverStateClear( SudokuSolverIteration *state, int row, int col )
{
    int n = state->values[row * SUDOKU_COLUMN_COUNT + col] - 1;
    state->row_bits[row] &= ~(1 << n);
    state->col_bits[col] &= ~(1 << n);
    int box_index = ((row / 3) * 3) + (col / 3);
    state->box_bits[box_index] &= ~(1 << n);
    state->values[row * SUDOKU_COLUMN_COUNT + col] = 0;
}

bool _SolveFastIterative(SudokuBoard *board, int *solution_count, int solutions_required)
{
    SudokuSolverState state = {0};
    SudokuSolverIteration initial_state = {0};

    for (int row = 0; row < SUDOKU_ROW_COUNT; row++)
    {
        for (int col = 0; col < SUDOKU_COLUMN_COUNT; col++)
        {
            int index = row * SUDOKU_COLUMN_COUNT + col;
            if (board->cells[index] != SUDOKU_BLANK_CELL)
            {
                _SolverStateInsert(&initial_state, row, col, board->cells[index] - 1);
            }
        }
    }

    ra_append(&state.stack, initial_state);

    int solutions_found = 0;
    SudokuSolverIteration last_solution = { 0 };

    while(state.stack.count > 0)
    {
        SudokuSolverIteration iteration = state.stack.items[--state.stack.count];

        int best_n = 0; // Find the cell with the least amount of candidates
        int best_row = 0;
        int best_col = 0;

        for(int row = 0; row < SUDOKU_ROW_COUNT; row++)
        {
            for(int col = 0; col < SUDOKU_COLUMN_COUNT; col++)
            {
                if( iteration.values[row * SUDOKU_COLUMN_COUNT + col] == 0 ) // that is still empty
                {
                    // Checking all the conditions 
                    int box_index = ((row / 3) * 3) + (col / 3);
                    int covered_numbers = _BitCount(iteration.row_bits[row] | iteration.col_bits[col] | iteration.box_bits[box_index]);

                    // The most covered numbers means, the least posibilities
                    if( covered_numbers > best_n )
                    {
                        best_n = covered_numbers;
                        best_col = col;
                        best_row = row;
                    }
                }
            }
        }

        if( best_n == 0 )
        {    
            // No empty cells, must be a solution.
            solutions_found++;
            last_solution = iteration;
            if (solutions_required > 0 && solutions_found >= solutions_required)
            {
                break;
            }
        }
        else 
        {
            int col = best_col;
            int row = best_row;
            for(int n = 0; n < SUDOKU_NUMBER_COUNT; n++)    // For each possible number:
            {
                // if any bit mask is set, skip n
                if( iteration.row_bits[row] & (1 << n) ) continue;
                if( iteration.col_bits[col] & (1 << n) ) continue;
                int box_index = ((row / 3) * 3) + (col / 3);
                if( iteration.box_bits[box_index] & (1 << n) ) continue;
                SudokuSolverIteration next = iteration;
                _SolverStateInsert( &next, row, col, n );

                ra_append(&state.stack, next);
            }
        }
    }

    if (solution_count)
    {
        *solution_count = solutions_found;
    }

    if (solutions_found > 0)
    {
        for (int i = 0; i < SUDOKU_CELL_COUNT; i++)
        {
            board->cells[i] = last_solution.values[i];
        }
    }

    ra_free(&state.stack);

    return solutions_found > 0;  
}