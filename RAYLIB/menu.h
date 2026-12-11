#ifndef MENU_H
#define MENU_H

#include "raylib.h"

typedef enum GameState
{
    SPLASH,
    MENU,

    QUICK_MATCH_MODE,
    DIFFICULTY_SELECT,

    TOURNAMENT_TABLE,
    TOURNAMENT_BRACKET,
    TOURNAMENT_CHAMPION,
    TOURNAMENT_ELIMINATED,

    TEAM_SELECT,
    PLAYING,

    INSTRUCTIONS,
    LEADERBOARD,

    EXIT

} GameState;


typedef enum GameMode
{
    MODE_QUICK,
    MODE_TOURNAMENT

} GameMode;


typedef enum MatchType
{
    MATCH_1_PLAYER,
    MATCH_2_PLAYER

} MatchType;


typedef enum Difficulty
{
    DIFFICULTY_EASY,
    DIFFICULTY_NORMAL,
    DIFFICULTY_HARD

} Difficulty;


void LoadMenuAssets(void);
void UnloadMenuAssets(void);

void UpdateSplash(GameState *state);

void UpdateMenu(
    GameState *state,
    GameMode *mode
);

void UpdateQuickMatchMode(
    GameState *state,
    MatchType *matchType
);

void UpdateDifficultySelect(
    GameState *state,
    Difficulty *difficulty
);

void UpdateMenuMusic(void);

void ToggleMenuMusic(void);

bool IsMenuMusicEnabled(void);

void DrawSplash(
    int width,
    int height
);

void DrawMenu(
    int width,
    int height
);

void DrawQuickMatchMode(
    int width,
    int height
);

void DrawDifficultySelect(
    int width,
    int height
);

void UpdateInstructions(
    GameState *state
);

void DrawInstructions(
    int width,
    int height
);

#endif