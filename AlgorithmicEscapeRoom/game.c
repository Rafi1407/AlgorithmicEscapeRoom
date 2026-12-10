// Small helpers: buttons, door counting and game reset

#include "game.h"
#include "score.h"

// Draws a button and returns 1 on the frame it gets clicked
int DrawButton(const char *text, Rectangle button, Color buttonColor)
{
    DrawRectangleRounded(button, 0.2f, 10, buttonColor);
    DrawRectangleRoundedLines(button, 0.2f, 10, SKYBLUE);

    int textWidth = MeasureText(text, 24);
    DrawText(text,
             button.x + (button.width - textWidth) / 2,
             button.y + 18,
             24, WHITE);

    return CheckCollisionPointRec(GetMousePosition(), button)
           && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

int CountCompletedDoors(int completedDoors[])
{
    int count = 0;

    for (int i = 0; i < TOTAL_DOORS; i++)
    {
        if (completedDoors[i])
            count++;
    }

    return count;
}

void ResetGame(Player *player, int completedDoors[], int *lives)
{
    player->row = START_ROW;
    player->col = START_COL;
    player->moveTimer = 0;

    *lives = TOTAL_LIVES;

    for (int i = 0; i < TOTAL_DOORS; i++)
        completedDoors[i] = 0;

    ResetScore();
}
