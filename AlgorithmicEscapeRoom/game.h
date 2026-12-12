#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "mazes.h"

//Window
#define SCREEN_WIDTH 900
#define SCREEN_HEIGHT 600

// Main maze 
#define ROWS 33
#define COLS 33
#define CELL_SIZE 15

#define MAZE_X ((SCREEN_WIDTH - (COLS * CELL_SIZE)) / 2)
#define MAZE_Y 62

#define START_ROW 1
#define START_COL 1
#define EXIT_ROW 31
#define EXIT_COL 31

// Challenge mazes 
#define CH_CELL 15
#define CH_X ((SCREEN_WIDTH - (MAX_CH_COLS * CH_CELL)) / 2)
#define CH_Y 100

#define CHALLENGE_TIME 30.0f

// Game rules
#define TOTAL_LIVES 3
#define MAX_LIVES 5          // hearts cannot push lives above this
#define TOTAL_DOORS 5

#define MOVE_DELAY 0.13f     // seconds between two steps
#define HINT_DURATION 5.0f   // how long the hint path stays on screen

// Final escape: timer that starts after the fifth challenge
#define FINAL_ESCAPE_TIME 60.0f
#define FINAL_WARNING_TIME 10.0f   // warning appears at this many seconds left
#define WARNING_SHOW_TIME 2.5f     // how long the warning text stays

// UpdatePlayer() returns a door index (0-4), or one of these:
#define NO_EVENT -1
#define EXIT_REACHED TOTAL_DOORS

typedef enum
{
    SCREEN_MENU,
    SCREEN_MAIN_MAZE,
    SCREEN_CHALLENGE,
    SCREEN_GAME_OVER,
    SCREEN_VICTORY
} Screen;

typedef struct
{
    int row;
    int col;
    float moveTimer;
} Player;

typedef struct
{
    int row;
    int col;
} Door;

extern char maze[ROWS][COLS + 1];
extern Door doors[TOTAL_DOORS];

// maze.c

void GenerateRandomMaze(void);
ChallengeMaze *GetCurrentChallengeMaze(int currentDoor);

int IsWall(int row, int col);
int IsChallengeWall(int row, int col, int currentDoor);

void DrawMainMaze(Player player, int completedDoors[], int lives);
void DrawChallengeMaze(Player player, int currentDoor);

void GenerateDijkstraHint(Player player, int completedDoors[]);
void GenerateChallengeDijkstraHint(Player player, int currentDoor);
void UpdateHintTimer(float deltaTime);

// player.c
int UpdatePlayer(Player *player, int completedDoors[]);
int UpdateChallengePlayer(Player *player, int currentDoor);

//game.c
int DrawButton(const char *text, Rectangle button, Color buttonColor);
int CountCompletedDoors(int completedDoors[]);
void ResetGame(Player *player, int completedDoors[], int *lives);

#endif
