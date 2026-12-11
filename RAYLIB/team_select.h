#ifndef TEAM_SELECT_H
#define TEAM_SELECT_H

#include "raylib.h"
#include "menu.h"

#define TOTAL_TEAMS 10


typedef struct Team
{
    char name[32];
    char code[4];

    Color primaryColor;
    Color secondaryColor;

    Texture2D flag;
    char flagPath[64];

    Texture2D circleFlag;
    char circleFlagPath[64];

    int attack;
    int defense;
    int power;

} Team;


extern Team teamList[TOTAL_TEAMS];


void InitTeamSelect(void);

void ResetTeamSelection(void);


void UpdateTeamSelect(
    GameState *state,
    GameMode mode,
    MatchType matchType,

    int *playerTeamIdx,
    int *opponentTeamIdx
);


void DrawTeamSelect(
    int screenWidth,
    int screenHeight,

    GameMode mode,
    MatchType matchType
);


void UnloadTeamAssets(void);

#endif