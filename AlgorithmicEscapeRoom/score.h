#ifndef SCORE_H
#define SCORE_H

void ResetScore(void);

void AddMazeScore(void);
void AddTimeBonus(int remainingSeconds);
void AddLifeScore(void);

void ApplySecondChancePenalty(void);

int GetScore(void);

#endif
