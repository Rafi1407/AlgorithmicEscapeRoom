#ifndef MAZES_H
#define MAZES_H

#define TOTAL_CHALLENGE_MAZES 5
#define MAX_CH_ROWS 33
#define MAX_CH_COLS 33

// '#' = wall, '.' = path, 'E' = exit of the challenge
typedef struct
{
    char cells[MAX_CH_ROWS][MAX_CH_COLS + 1];
} ChallengeMaze;

void GenerateChallengeMazes(void);

// extra life hearts inside the challenge mazes
int IsChallengeHeartAt(int mazeIndex, int row, int col);
void CollectChallengeHeart(int mazeIndex);

#endif
