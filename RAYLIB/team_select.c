#include "team_select.h"
#include "tournament.h"
#include <stdio.h>

// ========================================================
// GLOBAL TEAM LIST
// ========================================================

Team teamList[TOTAL_TEAMS] = {
    {"Argentina", "ARG", (Color){117, 170, 219, 255}, WHITE, {0}, "assets/sprites/flags/arg.png", {0}, "assets/sprites/flags/argc.png", 9, 9, 9},

    {"Brazil", "BRA", (Color){254, 221, 0, 255}, (Color){0, 156, 59, 255}, {0}, "assets/sprites/flags/bra.png", {0}, "assets/sprites/flags/brac.png", 8, 8, 8},

    {"France", "FRA", (Color){0, 35, 149, 255}, RED, {0}, "assets/sprites/flags/fra.png", {0}, "assets/sprites/flags/frac.png", 10, 8, 10},

    {"Germany", "GER", BLACK, RED, {0}, "assets/sprites/flags/ger.png", {0}, "assets/sprites/flags/gerc.png", 8, 9, 8},

    {"Spain", "ESP", RED, YELLOW, {0}, "assets/sprites/flags/esp.png", {0}, "assets/sprites/flags/espc.png", 8, 9, 10},

    {"England", "ENG", WHITE, RED, {0}, "assets/sprites/flags/eng.png", {0}, "assets/sprites/flags/engc.png", 9, 8, 8},

    {"Portugal", "POR", RED, GREEN, {0}, "assets/sprites/flags/por.png", {0}, "assets/sprites/flags/porc.png", 9, 7, 8},

    {"Netherlands", "NED", ORANGE, WHITE, {0}, "assets/sprites/flags/ned.png", {0}, "assets/sprites/flags/nedc.png", 8, 9, 8},

    {"Italy", "ITA", BLUE, WHITE, {0}, "assets/sprites/flags/ita.png", {0}, "assets/sprites/flags/itac.png", 7, 10, 8},

    {"Japan", "JPN", (Color){0, 32, 96, 255}, RED, {0}, "assets/sprites/flags/jpn.png", {0}, "assets/sprites/flags/jpnc.png", 8, 8, 8}};

// ========================================================
// TEAM SELECTION VARIABLES
// ========================================================

static int p1HoverIdx = 0;
static int p2HoverIdx = 1;

static int selectedP1Idx = 0;

static bool p1Confirmed = false;
static bool p2Confirmed = false;

// ========================================================
// TEAM SELECTION BACKGROUND
// ========================================================

static Texture2D teamSelectBackground;

// ========================================================
// LOAD CIRCULAR FLAG TEXTURE
// ========================================================

Texture2D LoadCircularTexture(const char *filename)
{
    Image img = LoadImage(filename);

    if (img.data != NULL)
    {
        // Create transparent mask
        Image mask =
            GenImageColor(
                img.width,
                img.height,
                (Color){0, 0, 0, 0});

        int radius =
            (img.width < img.height
                 ? img.width
                 : img.height) /
            2;

        ImageDrawCircle(
            &mask,
            img.width / 2,
            img.height / 2,
            radius,
            WHITE);

        // Apply circular mask
        ImageAlphaMask(
            &img,
            mask);

        UnloadImage(mask);

        // Convert image to texture
        Texture2D tex =
            LoadTextureFromImage(img);

        UnloadImage(img);

        return tex;
    }

    return (Texture2D){0};
}

// ========================================================
// INITIALIZE TEAM SELECTION
// ========================================================

void InitTeamSelect(void)
{
    // ----------------------------------------------------
    // LOAD MENU BACKGROUND
    // ----------------------------------------------------

    teamSelectBackground =
        LoadTexture(
            "assets/sprites/menu.png");

    // ----------------------------------------------------
    // LOAD TEAM FLAGS
    // ----------------------------------------------------

    for (int i = 0; i < TOTAL_TEAMS; i++)
    {
        if (FileExists(teamList[i].flagPath))
        {
            teamList[i].flag =
                LoadCircularTexture(
                    teamList[i].flagPath);
        }

        if (FileExists(teamList[i].circleFlagPath))
        {
            teamList[i].circleFlag =
                LoadCircularTexture(
                    teamList[i].circleFlagPath);
        }
    }
}

// ========================================================
// RESET TEAM SELECTION
// ========================================================

void ResetTeamSelection(void)
{
    p1HoverIdx = 0;
    p2HoverIdx = 1;

    selectedP1Idx = 0;

    p1Confirmed = false;
    p2Confirmed = false;
}

// ========================================================
// UPDATE TEAM SELECTION
// ========================================================

void UpdateTeamSelect(
    GameState *state,
    GameMode mode,
    MatchType matchType,

    int *playerTeamIdx,
    int *opponentTeamIdx)
{
    // ====================================================
    // PLAYER 1
    // ====================================================

    if (!p1Confirmed)
    {
        if (
            IsKeyPressed(KEY_RIGHT) ||
            IsKeyPressed(KEY_D))
        {
            p1HoverIdx =
                (p1HoverIdx + 1) %
                TOTAL_TEAMS;
        }

        if (
            IsKeyPressed(KEY_LEFT) ||
            IsKeyPressed(KEY_A))
        {
            p1HoverIdx =
                (p1HoverIdx -
                 1 +
                 TOTAL_TEAMS) %
                TOTAL_TEAMS;
        }

        if (
            IsKeyPressed(KEY_ENTER) ||
            IsKeyPressed(KEY_SPACE))
        {
            p1Confirmed = true;

            selectedP1Idx =
                p1HoverIdx;

            if (playerTeamIdx)
            {
                *playerTeamIdx =
                    p1HoverIdx;
            }

            // ------------------------------------------------
            // TOURNAMENT MODE
            // ------------------------------------------------

            if (mode == MODE_TOURNAMENT)
            {
                TournamentStart(
                    p1HoverIdx);

                if (opponentTeamIdx)
                {
                    *opponentTeamIdx =
                        TournamentGetCurrentOpponent(
                            p1HoverIdx);
                }

                p2Confirmed = true;

                if (state)
                {
                    *state =
                        PLAYING;
                }
            }
        }
    }

    // ====================================================
    // PLAYER 2 / AI TEAM
    // ====================================================

    else if (!p2Confirmed)
    {
        if (
            IsKeyPressed(KEY_RIGHT) ||
            IsKeyPressed(KEY_D))
        {
            p2HoverIdx =
                (p2HoverIdx + 1) %
                TOTAL_TEAMS;
        }

        if (
            IsKeyPressed(KEY_LEFT) ||
            IsKeyPressed(KEY_A))
        {
            p2HoverIdx =
                (p2HoverIdx -
                 1 +
                 TOTAL_TEAMS) %
                TOTAL_TEAMS;
        }

        if (
            IsKeyPressed(KEY_ENTER) ||
            IsKeyPressed(KEY_SPACE))
        {
            // Don't allow same team
            if (p2HoverIdx == selectedP1Idx)
            {
                p2HoverIdx =
                    (p2HoverIdx + 1) %
                    TOTAL_TEAMS;
            }
            else
            {
                p2Confirmed = true;

                if (opponentTeamIdx)
                {
                    *opponentTeamIdx =
                        p2HoverIdx;
                }

                if (state)
                {
                    *state =
                        PLAYING;
                }
            }
        }
    }

    // ====================================================
    // BACKSPACE
    // ====================================================

    if (IsKeyPressed(KEY_BACKSPACE))
    {
        if (p2Confirmed)
        {
            p2Confirmed = false;
        }
        else if (p1Confirmed)
        {
            p1Confirmed = false;
        }
    }

    // ====================================================
    // ESCAPE
    // ====================================================

    if (IsKeyPressed(KEY_ESCAPE))
    {
        if (p1Confirmed)
        {
            p1Confirmed = false;
        }
        else
        {
            *state =
                (matchType == MATCH_2_PLAYER)
                    ? QUICK_MATCH_MODE
                    : DIFFICULTY_SELECT;
        }
    }
}

// ========================================================
// DRAW STAT BAR
// ========================================================

static void DrawStatBar(
    int x,
    int y,
    int width,
    int height,
    const char *label,
    int value,
    Color barColor)
{
    DrawText(
        label,
        x,
        y,
        16,
        RAYWHITE);

    DrawRectangle(
        x + 80,
        y,
        width,
        height,
        DARKGRAY);

    DrawRectangle(
        x + 80,
        y,
        (width * value) / 10,
        height,
        barColor);

    DrawRectangleLines(
        x + 80,
        y,
        width,
        height,
        WHITE);
}

// ========================================================
// DRAW TEAM SELECTION
// ========================================================

void DrawTeamSelect(
    int screenWidth,
    int screenHeight,

    GameMode mode,
    MatchType matchType)
{
    // ====================================================
    // MENU BACKGROUND
    // ====================================================

    if (teamSelectBackground.id > 0)
    {
        DrawTexturePro(
            teamSelectBackground,

            (Rectangle){
                0,
                0,
                (float)teamSelectBackground.width,
                (float)teamSelectBackground.height},

            (Rectangle){
                0,
                0,
                (float)screenWidth,
                (float)screenHeight},

            (Vector2){0, 0},

            0.0f,

            WHITE);

        // Dark overlay
        // Keeps the background visible while
        // making team information easier to read.

        DrawRectangle(
            0,
            0,
            screenWidth,
            screenHeight,
            Fade(BLACK, 0.48f));
    }
    else
    {
        // Fallback if menu.png couldn't load
        ClearBackground(
            (Color){
                20,
                24,
                30,
                255});
    }

    // ====================================================
    // TITLE
    // ====================================================

    const char *title;

    if (!p1Confirmed)
    {
        title =
            (mode == MODE_TOURNAMENT)
                ? "SELECT YOUR TOURNAMENT TEAM"
                : "SELECT PLAYER 1 TEAM";
    }
    else
    {
        if (matchType == MATCH_2_PLAYER)
        {
            title =
                "SELECT PLAYER 2 TEAM";
        }
        else
        {
            title =
                "SELECT AI TEAM";
        }
    }

    // Title shadow
    DrawText(
        title,

        screenWidth / 2 -
            MeasureText(title, 28) / 2 + 2,

        42,

        28,

        Fade(BLACK, 0.7f));

    // Main title
    DrawText(
        title,

        screenWidth / 2 -
            MeasureText(title, 28) / 2,

        40,

        28,

        GOLD);

    // ====================================================
    // CURRENT TEAM
    // ====================================================

    int currentHover =
        !p1Confirmed
            ? p1HoverIdx
            : p2HoverIdx;

    Team *currentTeam =
        &teamList[currentHover];

    // ====================================================
    // TEAM CARD
    // ====================================================

    int cardWidth = 360;
    int cardHeight = 320;

    int cardX =
        screenWidth / 2 -
        cardWidth / 2;

    int cardY = 110;

    // Card shadow
    DrawRectangleRounded(
        (Rectangle){
            cardX + 7,
            cardY + 8,
            cardWidth,
            cardHeight},

        0.08f,

        12,

        Fade(BLACK, 0.65f));

    // Card background
    DrawRectangleRounded(
        (Rectangle){
            cardX,
            cardY,
            cardWidth,
            cardHeight},

        0.08f,

        12,

        Fade(
            currentTeam->primaryColor,
            0.55f));

    // Card border
    DrawRectangleLinesEx(
        (Rectangle){
            cardX,
            cardY,
            cardWidth,
            cardHeight},

        3,

        currentTeam->primaryColor);

    // ====================================================
    // FLAG
    // ====================================================

    if (currentTeam->flag.id > 0)
    {
        DrawTexturePro(
            currentTeam->flag,

            (Rectangle){
                0,
                0,
                (float)currentTeam->flag.width,
                (float)currentTeam->flag.height},

            (Rectangle){
                cardX +
                    cardWidth / 2 -
                    60,

                cardY + 20,

                120,
                80},

            (Vector2){0, 0},

            0.0f,

            WHITE);
    }
    else
    {
        DrawText(
            currentTeam->code,

            cardX +
                cardWidth / 2 -
                MeasureText(
                    currentTeam->code,
                    40) /
                    2,

            cardY + 35,

            40,

            WHITE);
    }

    // ====================================================
    // TEAM NAME
    // ====================================================

    DrawText(
        currentTeam->name,

        cardX +
            cardWidth / 2 -
            MeasureText(
                currentTeam->name,
                24) /
                2,

        cardY + 115,

        24,

        WHITE);

    // ====================================================
    // STATS
    // ====================================================

    int statX =
        cardX + 40;

    int statY =
        cardY + 160;

    DrawStatBar(
        statX,
        statY,
        180,
        18,
        "ATTACK",
        currentTeam->attack,
        RED);

    DrawStatBar(
        statX,
        statY + 30,
        180,
        18,
        "DEFENSE",
        currentTeam->defense,
        BLUE);

    DrawStatBar(
        statX,
        statY + 60,
        180,
        18,
        "POWER",
        currentTeam->power,
        ORANGE);

    // ====================================================
    // TEAM GRID
    // ====================================================

    int iconSize = 50;
    int spacing = 15;

    int startX =
        screenWidth / 2 -
        ((
             TOTAL_TEAMS *
             (iconSize + spacing)) -
         spacing) /
            2;

    int startY =
        screenHeight - 120;

    for (
        int i = 0;
        i < TOTAL_TEAMS;
        i++)
    {
        int x =
            startX +
            i *
                (iconSize + spacing);

        int y =
            startY;

        // Default border
        Color border =
            DARKGRAY;

        // P1 selection
        if (
            i == p1HoverIdx &&
            !p1Confirmed)
        {
            border = YELLOW;
        }

        // P2 selection
        else if (
            i == p2HoverIdx &&
            p1Confirmed)
        {
            border = GREEN;
        }

        // =================================================
        // ICON BACKGROUND
        // =================================================

        DrawRectangle(
            x,
            y,
            iconSize,
            iconSize,
            teamList[i].primaryColor);

        // =================================================
        // CIRCULAR FLAG
        // =================================================

        if (
            teamList[i].circleFlag.id > 0)
        {
            DrawTexturePro(
                teamList[i].circleFlag,

                (Rectangle){
                    0,
                    0,
                    (float)
                        teamList[i]
                            .circleFlag.width,

                    (float)
                        teamList[i]
                            .circleFlag.height},

                (Rectangle){
                    x + 5,
                    y + 5,
                    iconSize - 10,
                    iconSize - 10},

                (Vector2){0, 0},

                0.0f,

                WHITE);
        }
        else
        {
            DrawText(
                teamList[i].code,

                x +
                    iconSize / 2 -
                    MeasureText(
                        teamList[i].code,
                        14) /
                        2,

                y + 18,

                14,

                WHITE);
        }

        // =================================================
        // ICON BORDER
        // =================================================

        DrawRectangleLinesEx(
            (Rectangle){
                x,
                y,
                iconSize,
                iconSize},

            2,

            border);

        // =================================================
        // P1 LABEL
        // =================================================

        if (
            p1Confirmed &&
            i == selectedP1Idx)
        {
            DrawText(
                "P1",
                x + 2,
                y + 2,
                12,
                YELLOW);
        }

        // =================================================
        // P2 LABEL
        // =================================================

        if (
            p2Confirmed &&
            i == p2HoverIdx)
        {
            DrawText(
                "P2",
                x + 2,
                y + 2,
                12,
                GREEN);
        }
    }

    // ====================================================
    // CONTROL HINT
    // ====================================================

    const char *hint =
        "LEFT / RIGHT = SELECT    ENTER = CONFIRM    ESC = BACK";

    // Hint shadow
    DrawText(
        hint,

        screenWidth / 2 -
            MeasureText(
                hint,
                16) /
                2 +
            1,

        screenHeight - 39,

        16,

        Fade(BLACK, 0.8f));

    // Hint
    DrawText(
        hint,

        screenWidth / 2 -
            MeasureText(
                hint,
                16) /
                2,

        screenHeight - 40,

        16,

        WHITE);
}

// ========================================================
// UNLOAD TEAM ASSETS
// ========================================================

void UnloadTeamAssets(void)
{
    // ----------------------------------------------------
    // UNLOAD FLAGS
    // ----------------------------------------------------

    for (int i = 0; i < TOTAL_TEAMS; i++)
    {
        if (teamList[i].flag.id > 0)
        {
            UnloadTexture(
                teamList[i].flag);
        }

        if (teamList[i].circleFlag.id > 0)
        {
            UnloadTexture(
                teamList[i].circleFlag);
        }
    }

    // ----------------------------------------------------
    // UNLOAD MENU BACKGROUND
    // ----------------------------------------------------

    if (teamSelectBackground.id > 0)
    {
        UnloadTexture(
            teamSelectBackground);

        teamSelectBackground =
            (Texture2D){0};
    }
}