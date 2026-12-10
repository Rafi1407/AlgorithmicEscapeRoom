// Player movement for the main maze and the challenge mazes

#include "game.h"

// Checks the movement keys. Gives back the direction in dRow/dCol
// and returns 0 if no movement key is held.
static int ReadMoveInput(int *dRow, int *dCol)
{
    *dRow = 0;
    *dCol = 0;

    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))
        *dRow = -1;
    else if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))
        *dRow = 1;
    else if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))
        *dCol = -1;
    else if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D))
        *dCol = 1;
    else
        return 0;

    return 1;
}

// Main maze. Returns the index of the door the player walked into,
// EXIT_REACHED if the player escaped, otherwise NO_EVENT.
int UpdatePlayer(Player *player, int completedDoors[])
{
    player->moveTimer -= GetFrameTime();
    if (player->moveTimer > 0)
        return NO_EVENT;

    int dRow, dCol;
    if (!ReadMoveInput(&dRow, &dCol))
        return NO_EVENT;

    // a key was pressed, so wait a bit before the next step
    player->moveTimer = MOVE_DELAY;

    int nextRow = player->row + dRow;
    int nextCol = player->col + dCol;

    if (IsWall(nextRow, nextCol))
        return NO_EVENT;

    // the exit only works after all doors are done
    if (nextRow == EXIT_ROW && nextCol == EXIT_COL)
    {
        if (CountCompletedDoors(completedDoors) == TOTAL_DOORS)
            return EXIT_REACHED;

        return NO_EVENT;
    }

    // walking into a door starts its challenge (player stays outside)
    for (int i = 0; i < TOTAL_DOORS; i++)
    {
        if (doors[i].row == nextRow && doors[i].col == nextCol
            && !completedDoors[i])
        {
            return i;
        }
    }

    player->row = nextRow;
    player->col = nextCol;
    return NO_EVENT;
}

// Challenge maze. Returns 1 when the player steps on the exit.
int UpdateChallengePlayer(Player *player, int currentDoor)
{
    player->moveTimer -= GetFrameTime();
    if (player->moveTimer > 0)
        return 0;

    int dRow, dCol;
    if (!ReadMoveInput(&dRow, &dCol))
        return 0;

    player->moveTimer = MOVE_DELAY;

    int nextRow = player->row + dRow;
    int nextCol = player->col + dCol;

    if (IsChallengeWall(nextRow, nextCol, currentDoor))
        return 0;

    player->row = nextRow;
    player->col = nextCol;

    ChallengeMaze *current = GetCurrentChallengeMaze(currentDoor);
    return current->cells[nextRow][nextCol] == 'E';
}
