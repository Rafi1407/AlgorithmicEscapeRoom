// Algorithmic Escape Room - main loop and screens

#include <stdlib.h>
#include <time.h>
#include "game.h"
#include "score.h"

typedef struct
{
    Screen screen;
    int currentDoor;                 // door being played, NO_EVENT if none
    int completedDoors[TOTAL_DOORS];
    int lives;
    float challengeTimer;
    Player player;                   // position in the main maze
    Player challengePlayer;          // position inside a challenge maze

    int secondChanceUsed;            // Time Rewinder can be used once per game

    // Final escape (starts after the fifth challenge)
    int finalEscapeStarted;
    int finalEscapeFailed;
    int finalEscapeWarningShown;
    float finalEscapeTimer;
    float warningDisplayTimer;
} GameState;

// menu buttons
static const Rectangle startButton   = {325, 350, 250, 60};
static const Rectangle exitButton    = {325, 435, 250, 60};

// game over / victory buttons
static const Rectangle rewindButton  = {325, 340, 250, 60};
static const Rectangle restartButton = {325, 420, 250, 60};
static const Rectangle menuButton    = {325, 500, 250, 60};


//text position

static void DrawCenteredText(const char *text, int y, int fontSize, Color color)
{
    int textWidth = MeasureText(text, fontSize);
    DrawText(text, (SCREEN_WIDTH - textWidth) / 2, y, fontSize, color);
}

// Gives the final escape a 60 seconds timer
static void RestartFinalEscapeTimer(GameState *game)
{
    game->finalEscapeTimer = FINAL_ESCAPE_TIME;
    game->finalEscapeWarningShown = 0;
    game->warningDisplayTimer = 0.0f;
    game->finalEscapeFailed = 0;
}

// Fresh mazes, full lives, score back to 0
static void StartNewGame(GameState *game)
{
    GenerateRandomMaze();
    GenerateChallengeMazes();
    ResetGame(&game->player, game->completedDoors, &game->lives);

    game->currentDoor = NO_EVENT;
    game->challengeTimer = CHALLENGE_TIME;
    game->secondChanceUsed = 0;

    game->finalEscapeStarted = 0;
    RestartFinalEscapeTimer(game);

    game->screen = SCREEN_MAIN_MAZE;
}

// Moves the player from the main maze into a challenge
static void EnterChallenge(GameState *game, int door)
{
    game->currentDoor = door;

    game->challengePlayer.row = START_ROW;
    game->challengePlayer.col = START_COL;
    game->challengePlayer.moveTimer = 0;

    game->challengeTimer = CHALLENGE_TIME;
    game->screen = SCREEN_CHALLENGE;
}

// A hint costs one life. Returns 1 if the hint can be used,
// 0 if there are no lives left to pay for it.
static int PayForHint(GameState *game)
{
    if (game->lives <= 0)
        return 0;

    game->lives--;
    return 1;
}

static void CompleteChallenge(GameState *game)
{
    game->completedDoors[game->currentDoor] = 1;

    // the final escape timer starts when the last door is done
    if (CountCompletedDoors(game->completedDoors) == TOTAL_DOORS)
    {
        game->finalEscapeStarted = 1;
        RestartFinalEscapeTimer(game);
    }

    AddMazeScore();
    AddTimeBonus((int)game->challengeTimer);

    // put the player back on the door they just opened
    game->player.row = doors[game->currentDoor].row;
    game->player.col = doors[game->currentDoor].col;
    game->player.moveTimer = 0;

    game->currentDoor = NO_EVENT;
    game->screen = SCREEN_MAIN_MAZE;
}

// Second chance after Game Over: the score will be half
static void UseTimeRewinder(GameState *game)
{
    ApplySecondChancePenalty();

    game->lives = 1;
    game->currentDoor = NO_EVENT;
    game->challengeTimer = CHALLENGE_TIME;
    game->secondChanceUsed = 1;

    // if the final escape ran out, it gets a new 60 seconds
    if (game->finalEscapeFailed)
        RestartFinalEscapeTimer(game);

    game->screen = SCREEN_MAIN_MAZE;
}



//  Update (one function per playable screen)


static void UpdateFinalEscapeTimer(GameState *game, float deltaTime)
{
    if (!game->finalEscapeStarted)
        return;

    game->finalEscapeTimer -= deltaTime;

    if (game->finalEscapeTimer <= 0.0f)
    {
        game->finalEscapeTimer = 0.0f;
        game->finalEscapeFailed = 1;
        game->screen = SCREEN_GAME_OVER;
    }
    else if (!game->finalEscapeWarningShown &&
             game->finalEscapeTimer <= FINAL_WARNING_TIME)
    {
        game->finalEscapeWarningShown = 1;
        game->warningDisplayTimer = WARNING_SHOW_TIME;
    }
}

static void UpdateMainMaze(GameState *game)
{
    float deltaTime = GetFrameTime();

    UpdateFinalEscapeTimer(game, deltaTime);
    if (game->screen != SCREEN_MAIN_MAZE)
        return;

    UpdateHintTimer(deltaTime);

    if (game->warningDisplayTimer > 0.0f)
    {
        game->warningDisplayTimer -= deltaTime;
        if (game->warningDisplayTimer < 0.0f)
            game->warningDisplayTimer = 0.0f;
    }

    if (IsKeyPressed(KEY_H) && PayForHint(game))
        GenerateDijkstraHint(game->player, game->completedDoors);

    int result = UpdatePlayer(&game->player, game->completedDoors);

    if (result == EXIT_REACHED)
        game->screen = SCREEN_VICTORY;
    else if (result != NO_EVENT)
        EnterChallenge(game, result);

    // no pausing once the final escape has started
    if (game->screen == SCREEN_MAIN_MAZE &&
        !game->finalEscapeStarted &&
        IsKeyPressed(KEY_ESCAPE))
    {
        game->screen = SCREEN_MENU;
    }
}

static void UpdateChallenge(GameState *game)
{
    UpdateHintTimer(GetFrameTime());

    if (IsKeyPressed(KEY_H) && PayForHint(game))
        GenerateChallengeDijkstraHint(game->challengePlayer, game->currentDoor);

    game->challengeTimer -= GetFrameTime();

    // time ran out: lose a life and go back to the main maze
    if (game->challengeTimer <= 0)
    {
        game->lives--;
        game->currentDoor = NO_EVENT;
        game->screen = (game->lives <= 0) ? SCREEN_GAME_OVER : SCREEN_MAIN_MAZE;
        return;
    }

    int reachedExit = UpdateChallengePlayer(&game->challengePlayer,
                                            game->currentDoor);

    // pick up the heart (only if there is room for another life)
    if (game->lives < MAX_LIVES &&
        IsChallengeHeartAt(game->currentDoor,
                           game->challengePlayer.row,
                           game->challengePlayer.col))
    {
        CollectChallengeHeart(game->currentDoor);
        game->lives++;
        AddLifeScore();
    }

    if (reachedExit)
        CompleteChallenge(game);
}


//  maze drawing


static void DrawMenuScreen(GameState *game, int *shouldExit)
{
    ClearBackground((Color){10, 20, 45, 255});

    DrawCenteredText("ALGORITHMIC", 105, 55, SKYBLUE);
    DrawCenteredText("ESCAPE ROOM", 170, 55, WHITE);
    DrawCenteredText("A 2D MAZE ADVENTURE GAME", 245, 23, LIGHTGRAY);

    if (DrawButton("START GAME", startButton, DARKGREEN))
        StartNewGame(game);

    if (DrawButton("EXIT GAME", exitButton, DARKGRAY))
        *shouldExit = 1;

    DrawCenteredText("USE YOUR MIND | FIND YOUR WAY", 540, 18, GRAY);
}

static void DrawMainMazeScreen(GameState *game)
{
    DrawMainMaze(game->player, game->completedDoors, game->lives);

    DrawText(TextFormat("SCORE: %d", GetScore()), 755, 20, 20, GOLD);

    if (game->finalEscapeStarted)
    {
        Color timerColor =
            (game->finalEscapeTimer <= FINAL_WARNING_TIME) ? RED : GOLD;

        DrawText(TextFormat("FINAL TIME: %02d",
                            (int)(game->finalEscapeTimer + 0.99f)),
                 735, 48, 18, timerColor);
    }

    if (game->warningDisplayTimer > 0.0f)
        DrawCenteredText("10 SECONDS LEFT!", 40, 24, RED);
}

static void DrawChallengeScreen(GameState *game)
{
    DrawChallengeMaze(game->challengePlayer, game->currentDoor);

    DrawText(TextFormat("TIME: %02d", (int)(game->challengeTimer + 0.99f)),
             30, 52, 18, GOLD);
    DrawText(TextFormat("LIVES: %d", game->lives), 30, 76, 18, GREEN);
    DrawText(TextFormat("SCORE: %d", GetScore()), 755, 20, 20, GOLD);
}

// Game over and victory share the same two buttons
static void DrawEndButtons(GameState *game)
{
    if (DrawButton("RESTART GAME", restartButton, DARKBLUE))
        StartNewGame(game);

    if (DrawButton("MAIN MENU", menuButton, DARKGRAY))
        game->screen = SCREEN_MENU;
}

static void DrawGameOverScreen(GameState *game)
{
    ClearBackground((Color){10, 20, 38, 255});

    DrawCenteredText("GAME OVER", 105, 50, RED);

    if (game->finalEscapeFailed)
        DrawCenteredText("You failed to reach the exit in time!", 180, 22, WHITE);
    else
        DrawCenteredText("You have lost all your lives!", 180, 22, WHITE);

    DrawCenteredText(TextFormat("FINAL SCORE: %d", GetScore()), 245, 22, GOLD);

    // Time Rewinder can only be used once per game
    if (!game->secondChanceUsed)
    {
        if (DrawButton("TIME REWINDER", rewindButton, DARKGREEN))
            UseTimeRewinder(game);
    }
    else
    {
        DrawCenteredText("TIME REWINDER USED", 355, 20, GRAY);
    }

    DrawEndButtons(game);
}

static void DrawVictoryScreen(GameState *game)
{
    ClearBackground((Color){10, 25, 40, 255});

    DrawCenteredText("YOU WIN!", 85, 60, GREEN);
    DrawCenteredText("CONGRATULATIONS!", 165, 30, GOLD);
    DrawCenteredText("You have successfully escaped the maze!", 220, 22, WHITE);
    DrawCenteredText("All mandatory challenges completed.", 265, 18, LIGHTGRAY);
    DrawCenteredText(TextFormat("FINAL SCORE: %d", GetScore()), 325, 22, GOLD);

    DrawEndButtons(game);
}


int main(void)
{
    srand((unsigned int)time(NULL) ^ (unsigned int)clock());

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Algorithmic Escape Room");
    SetExitKey(KEY_NULL);   // ESC should open the menu, not close the window
    SetTargetFPS(60);

    GameState game = {0};
    game.screen = SCREEN_MENU;
    game.currentDoor = NO_EVENT;
    game.lives = TOTAL_LIVES;
    game.challengeTimer = CHALLENGE_TIME;
    game.finalEscapeTimer = FINAL_ESCAPE_TIME;
    game.player.row = START_ROW;
    game.player.col = START_COL;
    game.challengePlayer = game.player;

    int shouldExit = 0;

    while (!WindowShouldClose() && !shouldExit)
    {
        if (game.screen == SCREEN_MAIN_MAZE)
            UpdateMainMaze(&game);
        else if (game.screen == SCREEN_CHALLENGE)
            UpdateChallenge(&game);

        BeginDrawing();

        switch (game.screen)
        {
            case SCREEN_MENU:
                DrawMenuScreen(&game, &shouldExit);
                break;
            case SCREEN_MAIN_MAZE:
                DrawMainMazeScreen(&game);
                break;
            case SCREEN_CHALLENGE:
                DrawChallengeScreen(&game);
                break;
            case SCREEN_GAME_OVER:
                DrawGameOverScreen(&game);
                break;
            case SCREEN_VICTORY:
                DrawVictoryScreen(&game);
                break;
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
