// Score keeping

#include "score.h"

#define MAZE_POINTS 100         // finishing a challenge maze
#define TIME_BONUS_PER_SEC 5    // for every second left on the timer
#define HEART_POINTS 50         // picking up an extra life

static int score = 0;

void ResetScore(void)
{
    score = 0;
}

void AddMazeScore(void)
{
    score += MAZE_POINTS;
}

void AddTimeBonus(int remainingSeconds)
{
    if (remainingSeconds > 0)
        score += remainingSeconds * TIME_BONUS_PER_SEC;
}

void AddLifeScore(void)
{
    score += HEART_POINTS;
}

// Using the Time Rewinder halves the score
void ApplySecondChancePenalty(void)
{
    score = score / 2;
}

int GetScore(void)
{
    return score;
}
