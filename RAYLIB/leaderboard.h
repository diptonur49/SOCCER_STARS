#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include "raylib.h"
#include "menu.h"

#define MAX_LEADERBOARD_RECORDS 5

typedef struct LeaderboardRecord
{
    char team[32];
    char opponent[32];

    int goals;

    float goalTime;

    int mode;

} LeaderboardRecord;

void InitLeaderboard(void);

void SaveLeaderboard(void);

void UpdateLeaderboardAfterMatch(
    const char *team1,
    const char *team2,

    int score1,
    int score2,

    float fastestGoalTime,
    int fastestGoalTeam,

    MatchType matchType);

void UpdateLeaderboardScreen(
    GameState *state);

void DrawLeaderboard(
    int width,
    int height);

#endif