#include "leaderboard.h"

#include <stdio.h>
#include <string.h>

#define LEADERBOARD_FILE \
    "leaderboard.dat"

static LeaderboardRecord highestGoals[MAX_LEADERBOARD_RECORDS];

static LeaderboardRecord fastestGoals[MAX_LEADERBOARD_RECORDS];

static int highestCount = 0;
static int fastestCount = 0;


static void InsertHighest(
    LeaderboardRecord record)
{
    if (highestCount <
        MAX_LEADERBOARD_RECORDS)
    {
        highestGoals[highestCount] =
            record;

        highestCount++;
    }
    else
    {
        if (
            record.goals <=
            highestGoals[MAX_LEADERBOARD_RECORDS - 1].goals)
        {
            return;
        }

        highestGoals[MAX_LEADERBOARD_RECORDS - 1] = record;
    }

    for (
        int i = highestCount - 1;
        i > 0;
        i--)
    {
        if (
            highestGoals[i].goals >
            highestGoals[i - 1].goals)
        {
            LeaderboardRecord temp =
                highestGoals[i];

            highestGoals[i] =
                highestGoals[i - 1];

            highestGoals[i - 1] =
                temp;
        }
    }
}



static void InsertFastest(
    LeaderboardRecord record)
{
    if (fastestCount <
        MAX_LEADERBOARD_RECORDS)
    {
        fastestGoals[fastestCount] =
            record;

        fastestCount++;
    }
    else
    {
        if (
            record.goalTime >=
            fastestGoals[MAX_LEADERBOARD_RECORDS - 1].goalTime)
        {
            return;
        }

        fastestGoals[MAX_LEADERBOARD_RECORDS - 1] = record;
    }

    for (
        int i = fastestCount - 1;
        i > 0;
        i--)
    {
        if (
            fastestGoals[i].goalTime <
            fastestGoals[i - 1].goalTime)
        {
            LeaderboardRecord temp =
                fastestGoals[i];

            fastestGoals[i] =
                fastestGoals[i - 1];

            fastestGoals[i - 1] =
                temp;
        }
    }
}


void InitLeaderboard(void)
{
    FILE *file =
        fopen(
            LEADERBOARD_FILE,
            "rb");

    if (file == NULL)
    {
        highestCount = 0;
        fastestCount = 0;

        return;
    }

    fread(
        &highestCount,
        sizeof(int),
        1,
        file);

    fread(
        &fastestCount,
        sizeof(int),
        1,
        file);

    if (
        highestCount < 0 ||
        highestCount >
            MAX_LEADERBOARD_RECORDS)
    {
        highestCount = 0;
    }

    if (
        fastestCount < 0 ||
        fastestCount >
            MAX_LEADERBOARD_RECORDS)
    {
        fastestCount = 0;
    }

    fread(
        highestGoals,
        sizeof(LeaderboardRecord),
        MAX_LEADERBOARD_RECORDS,
        file);

    fread(
        fastestGoals,
        sizeof(LeaderboardRecord),
        MAX_LEADERBOARD_RECORDS,
        file);

    fclose(file);
}



void SaveLeaderboard(void)
{
    FILE *file =
        fopen(
            LEADERBOARD_FILE,
            "wb");

    if (file == NULL)
        return;

    fwrite(
        &highestCount,
        sizeof(int),
        1,
        file);

    fwrite(
        &fastestCount,
        sizeof(int),
        1,
        file);

    fwrite(
        highestGoals,
        sizeof(LeaderboardRecord),
        MAX_LEADERBOARD_RECORDS,
        file);

    fwrite(
        fastestGoals,
        sizeof(LeaderboardRecord),
        MAX_LEADERBOARD_RECORDS,
        file);

    fclose(file);
}



void UpdateLeaderboardAfterMatch(
    const char *team1,
    const char *team2,

    int score1,
    int score2,

    float fastestGoalTime,
    int fastestGoalTeam,

    MatchType matchType)
{
    LeaderboardRecord record = {0};

   
    if (score1 > 0)
    {
        memset(
            &record,
            0,
            sizeof(record));

        snprintf(
            record.team,
            sizeof(record.team),
            "%s",
            team1);

        snprintf(
            record.opponent,
            sizeof(record.opponent),
            "%s",
            team2);

        record.goals = score1;

        record.mode =
            (int)matchType;

        InsertHighest(record);
    }

    

    if (score2 > 0)
    {
        memset(
            &record,
            0,
            sizeof(record));

        snprintf(
            record.team,
            sizeof(record.team),
            "%s",
            team2);

        snprintf(
            record.opponent,
            sizeof(record.opponent),
            "%s",
            team1);

        record.goals = score2;

        record.mode =
            (int)matchType;

        InsertHighest(record);
    }

    
    if (
        fastestGoalTime > 0.0f &&
        fastestGoalTeam != 0)
    {
        memset(
            &record,
            0,
            sizeof(record));

        if (fastestGoalTeam == 1)
        {
            snprintf(
                record.team,
                sizeof(record.team),
                "%s",
                team1);

            snprintf(
                record.opponent,
                sizeof(record.opponent),
                "%s",
                team2);
        }
        else
        {
            snprintf(
                record.team,
                sizeof(record.team),
                "%s",
                team2);

            snprintf(
                record.opponent,
                sizeof(record.opponent),
                "%s",
                team1);
        }

        record.goalTime =
            fastestGoalTime;

        record.goals = 1;

        record.mode =
            (int)matchType;

        InsertFastest(record);
    }

    SaveLeaderboard();
}

void UpdateLeaderboardScreen(
    GameState *state)
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        *state = MENU;
    }
}


void DrawLeaderboard(
    int width,
    int height)
{
    ClearBackground(
        (Color){
            18,
            22,
            30,
            255});

    DrawText(
        "LEADERBOARD",

        width / 2 -
            MeasureText(
                "LEADERBOARD",
                55) /
                2,

        45,

        55,

        GOLD);

    DrawText(
        "BEST MATCH RECORDS",

        width / 2 -
            MeasureText(
                "BEST MATCH RECORDS",
                20) /
                2,

        105,

        20,

        LIGHTGRAY);

    int panelW = 600;
    int panelH = 330;

    int gap = 25;

    int leftX =
        width / 2 -
        panelW -
        gap / 2;

    int rightX =
        width / 2 +
        gap / 2;

    int panelY = 160;


    DrawRectangleRounded(
        (Rectangle){
            leftX,
            panelY,
            panelW,
            panelH},

        0.05f,

        10,

        (Color){
            28,
            35,
            45,
            255});

    DrawRectangleLinesEx(
        (Rectangle){
            leftX,
            panelY,
            panelW,
            panelH},

        3,

        GOLD);

    DrawText(
        "HIGHEST GOALS",

        leftX + 25,
        panelY + 20,

        30,

        GOLD);

    DrawText(
        "TEAM",
        leftX + 35,
        panelY + 75,
        17,
        LIGHTGRAY);

    DrawText(
        "OPPONENT",
        leftX + 210,
        panelY + 75,
        17,
        LIGHTGRAY);

    DrawText(
        "GOALS",
        leftX + 400,
        panelY + 75,
        17,
        LIGHTGRAY);

    DrawText(
        "MODE",
        leftX + 480,
        panelY + 75,
        17,
        LIGHTGRAY);

    for (
        int i = 0;
        i < MAX_LEADERBOARD_RECORDS;
        i++)
    {
        int y =
            panelY +
            110 +
            i * 42;

        DrawLine(
            leftX + 20,
            y - 8,
            leftX + panelW - 20,
            y - 8,
            DARKGRAY);

        if (i < highestCount)
        {
            char rank[8];

            snprintf(
                rank,
                sizeof(rank),
                "%d.",
                i + 1);

            DrawText(
                rank,
                leftX + 5,
                y,
                18,
                GOLD);

            DrawText(
                highestGoals[i].team,
                leftX + 35,
                y,
                17,
                WHITE);

            DrawText(
                highestGoals[i].opponent,
                leftX + 210,
                y,
                17,
                LIGHTGRAY);

            char goals[16];

            snprintf(
                goals,
                sizeof(goals),
                "%d",
                highestGoals[i].goals);

            DrawText(
                goals,
                leftX + 420,
                y,
                20,
                GREEN);

            const char *modeText =
                highestGoals[i].mode ==
                        MATCH_2_PLAYER
                    ? "2P"
                    : "AI";

            DrawText(
                modeText,
                leftX + 490,
                y,
                16,
                SKYBLUE);
        }
    }


    DrawRectangleRounded(
        (Rectangle){
            rightX,
            panelY,
            panelW,
            panelH},

        0.05f,

        10,

        (Color){
            28,
            35,
            45,
            255});

    DrawRectangleLinesEx(
        (Rectangle){
            rightX,
            panelY,
            panelW,
            panelH},

        3,

        GOLD);

    DrawText(
        "FASTEST GOAL",

        rightX + 25,
        panelY + 20,

        30,

        GOLD);

    DrawText(
        "TEAM",
        rightX + 35,
        panelY + 75,
        17,
        LIGHTGRAY);

    DrawText(
        "OPPONENT",
        rightX + 210,
        panelY + 75,
        17,
        LIGHTGRAY);

    DrawText(
        "TIME",
        rightX + 400,
        panelY + 75,
        17,
        LIGHTGRAY);

    DrawText(
        "MODE",
        rightX + 480,
        panelY + 75,
        17,
        LIGHTGRAY);

    for (
        int i = 0;
        i < MAX_LEADERBOARD_RECORDS;
        i++)
    {
        int y =
            panelY +
            110 +
            i * 42;

        DrawLine(
            rightX + 20,
            y - 8,
            rightX + panelW - 20,
            y - 8,
            DARKGRAY);

        if (i < fastestCount)
        {
            char rank[8];

            snprintf(
                rank,
                sizeof(rank),
                "%d.",
                i + 1);

            DrawText(
                rank,
                rightX + 5,
                y,
                18,
                GOLD);

            DrawText(
                fastestGoals[i].team,
                rightX + 35,
                y,
                17,
                WHITE);

            DrawText(
                fastestGoals[i].opponent,
                rightX + 210,
                y,
                17,
                LIGHTGRAY);

            char timeText[32];

            snprintf(
                timeText,
                sizeof(timeText),
                "%.2f s",
                fastestGoals[i].goalTime);

            DrawText(
                timeText,
                rightX + 400,
                y,
                19,
                GREEN);

            const char *modeText =
                fastestGoals[i].mode ==
                        MATCH_2_PLAYER
                    ? "2P"
                    : "AI";

            DrawText(
                modeText,
                rightX + 490,
                y,
                16,
                SKYBLUE);
        }
    }

    DrawText(
        "ESC - BACK TO MAIN MENU",

        width / 2 -
            MeasureText(
                "ESC - BACK TO MAIN MENU",
                22) /
                2,

        height - 65,

        22,

        LIGHTGRAY);
}