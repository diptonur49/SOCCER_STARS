#include "tournament.h"
#include "team_select.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "raymath.h"

static TournamentTeamStats standings[TOURNAMENT_TEAM_COUNT];
static int leagueSchedule[TOURNEY_LEAGUE_ROUNDS][5][2];
static TournamentPhase phase = TOURNEY_INACTIVE;
static int leagueRound = 0;
static int currentPlayerTeam = -1;

static int quarterTeams[4][2];
static int quarterScores[4][2];
static int semiTeams[2][2];
static int semiScores[2][2];
static int finalTeams[2] = {-1, -1};
static int finalScores[2] = {0, 0};

static int lastOpponent = -1;
static int lastPlayerGoals = 0;
static int lastOpponentGoals = 0;
static bool lastTieBreak = false;
static bool playerQualified = false;
static bool playerChampion = false;
static int playerTournamentGoals = 0;
static int playerTournamentMatches = 0;

static void ResetBracket(void)
{
    for (int i = 0; i < 4; i++)
    {
        quarterTeams[i][0] = quarterTeams[i][1] = -1;
        quarterScores[i][0] = quarterScores[i][1] = 0;
    }

    for (int i = 0; i < 2; i++)
    {
        semiTeams[i][0] = semiTeams[i][1] = -1;
        semiScores[i][0] = semiScores[i][1] = 0;
    }

    finalTeams[0] = finalTeams[1] = -1;
    finalScores[0] = finalScores[1] = 0;
}

static void BuildSchedule(void)
{
    int rotation[TOURNAMENT_TEAM_COUNT];

    for (int i = 0; i < TOURNAMENT_TEAM_COUNT; i++)
        rotation[i] = i;

    for (int round = 0; round < TOURNEY_LEAGUE_ROUNDS; round++)
    {
        for (int i = 0; i < 5; i++)
        {
            leagueSchedule[round][i][0] = rotation[i];
            leagueSchedule[round][i][1] = rotation[9 - i];
        }

        int last = rotation[9];
        for (int i = 9; i > 1; i--)
            rotation[i] = rotation[i - 1];
        rotation[1] = last;
    }
}

static void AddMatchResult(int a, int b, int goalsA, int goalsB)
{
    standings[a].played++;
    standings[b].played++;

    standings[a].goalsFor += goalsA;
    standings[a].goalsAgainst += goalsB;
    standings[b].goalsFor += goalsB;
    standings[b].goalsAgainst += goalsA;

    standings[a].goalDifference =
        standings[a].goalsFor - standings[a].goalsAgainst;
    standings[b].goalDifference =
        standings[b].goalsFor - standings[b].goalsAgainst;

    if (goalsA > goalsB)
    {
        standings[a].wins++;
        standings[b].losses++;
        standings[a].points += 3;
    }
    else if (goalsB > goalsA)
    {
        standings[b].wins++;
        standings[a].losses++;
        standings[b].points += 3;
    }
    else
    {
        standings[a].draws++;
        standings[b].draws++;
        standings[a].points++;
        standings[b].points++;
    }
}

static float TeamAttackRating(int idx)
{
    return (float)teamList[idx].attack * 0.58f +
           (float)teamList[idx].power * 0.32f +
           (float)teamList[idx].defense * 0.10f;
}

static float GetGoalChance(int teamA, int teamB)
{
    float chance =
        0.18f +
        TeamAttackRating(teamA) * 0.032f -
        (float)teamList[teamB].defense * 0.016f;

    if (chance < 0.16f) chance = 0.16f;
    if (chance > 0.58f) chance = 0.58f;

    return chance;
}

static void SimulateMatch(int teamA, int teamB, int *goalsA, int *goalsB)
{
    *goalsA = 0;
    *goalsB = 0;

    float chanceA = GetGoalChance(teamA, teamB);
    float chanceB = GetGoalChance(teamB, teamA);

    while (*goalsA < 3 && *goalsB < 3)
    {
        if ((float)GetRandomValue(0, 999) / 1000.0f < chanceA)
            (*goalsA)++;

        if (*goalsA >= 3)
            break;

        if ((float)GetRandomValue(0, 999) / 1000.0f < chanceB)
            (*goalsB)++;
    }
}
static int CompareTeams(const void *pa, const void *pb)
{
    int a = *(const int *)pa;
    int b = *(const int *)pb;

    if (standings[a].points != standings[b].points)
        return standings[b].points - standings[a].points;

    if (standings[a].goalDifference != standings[b].goalDifference)
        return standings[b].goalDifference - standings[a].goalDifference;

    if (standings[a].goalsFor != standings[b].goalsFor)
        return standings[b].goalsFor - standings[a].goalsFor;

    return standings[b].wins - standings[a].wins;
}

void TournamentGetRankedTeams(int ranked[TOTAL_TEAMS])
{
    for (int i = 0; i < TOURNAMENT_TEAM_COUNT; i++)
        ranked[i] = i;

    qsort(ranked, TOURNAMENT_TEAM_COUNT, sizeof(int), CompareTeams);
}

static int WinnerFromScores(int aTeam, int bTeam, int aScore, int bScore);

static void BuildKnockout(void)
{
    int ranked[TOURNAMENT_TEAM_COUNT];
    TournamentGetRankedTeams(ranked);

    /* 1v8, 4v5, 2v7, 3v6 */
    quarterTeams[0][0] = ranked[0];
    quarterTeams[0][1] = ranked[7];

    quarterTeams[1][0] = ranked[3];
    quarterTeams[1][1] = ranked[4];

    quarterTeams[2][0] = ranked[1];
    quarterTeams[2][1] = ranked[6];

    quarterTeams[3][0] = ranked[2];
    quarterTeams[3][1] = ranked[5];

    for (int i = 0; i < 4; i++)
    {
        quarterScores[i][0] = 0;
        quarterScores[i][1] = 0;

        if (quarterTeams[i][0] == currentPlayerTeam ||
            quarterTeams[i][1] == currentPlayerTeam)
            continue;

        int a, b;
        SimulateMatch(quarterTeams[i][0], quarterTeams[i][1], &a, &b);

        if (a == b)
        {
            int winner = WinnerFromScores(
                quarterTeams[i][0], quarterTeams[i][1], a, b);
            if (winner == quarterTeams[i][0]) a++;
            else b++;
        }

        quarterScores[i][0] = a;
        quarterScores[i][1] = b;
    }

    phase = TOURNEY_QUARTER_FINAL;
}

static int WinnerFromScores(int aTeam, int bTeam, int aScore, int bScore)
{
    if (aScore > bScore)
        return aTeam;
    if (bScore > aScore)
        return bTeam;

    float aStrength =
        TeamAttackRating(aTeam) +
        (float)teamList[aTeam].defense * 0.25f;
    float bStrength =
        TeamAttackRating(bTeam) +
        (float)teamList[bTeam].defense * 0.25f;

    return (GetRandomValue(0, 999) / 1000.0f <
            aStrength / (aStrength + bStrength))
               ? aTeam
               : bTeam;
}

static void BuildSemifinals(void)
{
    for (int i = 0; i < 2; i++)
    {
        int q1 = i * 2;
        int q2 = q1 + 1;

        semiTeams[i][0] =
            WinnerFromScores(
                quarterTeams[q1][0],
                quarterTeams[q1][1],
                quarterScores[q1][0],
                quarterScores[q1][1]);

        semiTeams[i][1] =
            WinnerFromScores(
                quarterTeams[q2][0],
                quarterTeams[q2][1],
                quarterScores[q2][0],
                quarterScores[q2][1]);

        semiScores[i][0] = 0;
        semiScores[i][1] = 0;

        if (semiTeams[i][0] == currentPlayerTeam ||
            semiTeams[i][1] == currentPlayerTeam)
            continue;

        int a, b;
        SimulateMatch(semiTeams[i][0], semiTeams[i][1], &a, &b);

        if (a == b)
        {
            int winner =
                WinnerFromScores(
                    semiTeams[i][0],
                    semiTeams[i][1],
                    a,
                    b);
            if (winner == semiTeams[i][0]) a++;
            else b++;
        }

        semiScores[i][0] = a;
        semiScores[i][1] = b;
    }

    phase = TOURNEY_SEMI_FINAL;
}

static void BuildFinal(void)
{
    finalTeams[0] =
        WinnerFromScores(
            semiTeams[0][0],
            semiTeams[0][1],
            semiScores[0][0],
            semiScores[0][1]);

    finalTeams[1] =
        WinnerFromScores(
            semiTeams[1][0],
            semiTeams[1][1],
            semiScores[1][0],
            semiScores[1][1]);

    finalScores[0] = finalScores[1] = 0;
    phase = TOURNEY_FINAL;
}

void TournamentReset(void)
{
    for (int i = 0; i < TOURNAMENT_TEAM_COUNT; i++)
        standings[i] = (TournamentTeamStats){0};

    BuildSchedule();
    ResetBracket();

    phase = TOURNEY_INACTIVE;
    leagueRound = 0;
    currentPlayerTeam = -1;
    lastOpponent = -1;
    lastPlayerGoals = 0;
    lastOpponentGoals = 0;
    lastTieBreak = false;
    playerQualified = false;
    playerChampion = false;
    playerTournamentGoals = 0;
    playerTournamentMatches = 0;
}

void TournamentStart(int playerTeamIdx)
{
    TournamentReset();
    currentPlayerTeam = playerTeamIdx;
    phase = TOURNEY_LEAGUE;
}

int TournamentGetCurrentOpponent(int playerTeamIdx)
{
    if (phase == TOURNEY_LEAGUE && leagueRound < TOURNEY_LEAGUE_ROUNDS)
    {
        for (int i = 0; i < 5; i++)
        {
            int a = leagueSchedule[leagueRound][i][0];
            int b = leagueSchedule[leagueRound][i][1];

            if (a == playerTeamIdx) return b;
            if (b == playerTeamIdx) return a;
        }
    }

    if (phase == TOURNEY_QUARTER_FINAL)
    {
        for (int i = 0; i < 4; i++)
            if (quarterTeams[i][0] == playerTeamIdx)
                return quarterTeams[i][1];
            else if (quarterTeams[i][1] == playerTeamIdx)
                return quarterTeams[i][0];
    }

    if (phase == TOURNEY_SEMI_FINAL)
    {
        for (int i = 0; i < 2; i++)
            if (semiTeams[i][0] == playerTeamIdx)
                return semiTeams[i][1];
            else if (semiTeams[i][1] == playerTeamIdx)
                return semiTeams[i][0];
    }

    if (phase == TOURNEY_FINAL)
    {
        if (finalTeams[0] == playerTeamIdx) return finalTeams[1];
        if (finalTeams[1] == playerTeamIdx) return finalTeams[0];
    }

    return -1;
}

int TournamentGetLeagueRound(void) { return leagueRound; }
TournamentPhase TournamentGetPhase(void) { return phase; }

void TournamentFinishLeagueMatch(
    int playerTeamIdx,
    int opponentTeamIdx,
    int playerGoals,
    int opponentGoals)
{
    if (phase != TOURNEY_LEAGUE)
        return;

    lastOpponent = opponentTeamIdx;
    lastPlayerGoals = playerGoals;
    lastOpponentGoals = opponentGoals;
    lastTieBreak = false;
    playerTournamentGoals += playerGoals;
    playerTournamentMatches++;

    AddMatchResult(playerTeamIdx, opponentTeamIdx,
                   playerGoals, opponentGoals);

    for (int i = 0; i < 5; i++)
    {
        int a = leagueSchedule[leagueRound][i][0];
        int b = leagueSchedule[leagueRound][i][1];

        if ((a == playerTeamIdx && b == opponentTeamIdx) ||
            (a == opponentTeamIdx && b == playerTeamIdx))
            continue;

        int ga, gb;
        SimulateMatch(a, b, &ga, &gb);
        AddMatchResult(a, b, ga, gb);
    }

    leagueRound++;

    if (leagueRound >= TOURNEY_LEAGUE_ROUNDS)
    {
        int ranked[TOURNAMENT_TEAM_COUNT];
        TournamentGetRankedTeams(ranked);

        playerQualified = false;
        for (int i = 0; i < TOURNAMENT_TOP_TEAMS; i++)
            if (ranked[i] == playerTeamIdx)
                playerQualified = true;

        if (playerQualified)
        {
            BuildKnockout();
        }
        else
        {
            phase = TOURNEY_ELIMINATED;
        }
    }
}

void TournamentFinishKnockoutMatch(
    int playerTeamIdx,
    int opponentTeamIdx,
    int playerGoals,
    int opponentGoals)
{
    lastOpponent = opponentTeamIdx;
    lastPlayerGoals = playerGoals;
    lastOpponentGoals = opponentGoals;
    lastTieBreak = false;
    playerTournamentGoals += playerGoals;
    playerTournamentMatches++;

    if (phase == TOURNEY_QUARTER_FINAL)
    {
        int q = -1;
        for (int i = 0; i < 4; i++)
            if (quarterTeams[i][0] == playerTeamIdx ||
                quarterTeams[i][1] == playerTeamIdx)
                q = i;

        if (q >= 0)
        {
            if (quarterTeams[q][0] == playerTeamIdx)
            {
                quarterScores[q][0] = playerGoals;
                quarterScores[q][1] = opponentGoals;
            }
            else
            {
                quarterScores[q][1] = playerGoals;
                quarterScores[q][0] = opponentGoals;
            }

            if (playerGoals == opponentGoals)
            {
                lastTieBreak = true;
                float p =
                    TeamAttackRating(playerTeamIdx) +
                    (float)teamList[playerTeamIdx].defense * 0.25f;
                float o =
                    TeamAttackRating(opponentTeamIdx) +
                    (float)teamList[opponentTeamIdx].defense * 0.25f;

                if (GetRandomValue(0, 999) / 1000.0f < p / (p + o))
                    playerGoals++;
                else
                    opponentGoals++;

                if (quarterTeams[q][0] == playerTeamIdx)
                {
                    quarterScores[q][0] = playerGoals;
                    quarterScores[q][1] = opponentGoals;
                }
                else
                {
                    quarterScores[q][1] = playerGoals;
                    quarterScores[q][0] = opponentGoals;
                }
            }

            int winner =
                WinnerFromScores(
                    playerTeamIdx,
                    opponentTeamIdx,
                    playerGoals,
                    opponentGoals);

            if (winner != playerTeamIdx)
            {
                phase = TOURNEY_ELIMINATED;
                playerQualified = false;
                return;
            }

            BuildSemifinals();
        }
    }
    else if (phase == TOURNEY_SEMI_FINAL)
    {
        int s = -1;
        for (int i = 0; i < 2; i++)
            if (semiTeams[i][0] == playerTeamIdx ||
                semiTeams[i][1] == playerTeamIdx)
                s = i;

        if (s >= 0)
        {
            if (semiTeams[s][0] == playerTeamIdx)
            {
                semiScores[s][0] = playerGoals;
                semiScores[s][1] = opponentGoals;
            }
            else
            {
                semiScores[s][1] = playerGoals;
                semiScores[s][0] = opponentGoals;
            }

            if (playerGoals == opponentGoals)
            {
                lastTieBreak = true;
                float p =
                    TeamAttackRating(playerTeamIdx) +
                    (float)teamList[playerTeamIdx].defense * 0.25f;
                float o =
                    TeamAttackRating(opponentTeamIdx) +
                    (float)teamList[opponentTeamIdx].defense * 0.25f;

                if (GetRandomValue(0, 999) / 1000.0f < p / (p + o))
                    playerGoals++;
                else
                    opponentGoals++;

                if (semiTeams[s][0] == playerTeamIdx)
                {
                    semiScores[s][0] = playerGoals;
                    semiScores[s][1] = opponentGoals;
                }
                else
                {
                    semiScores[s][1] = playerGoals;
                    semiScores[s][0] = opponentGoals;
                }
            }

            int winner =
                WinnerFromScores(
                    playerTeamIdx,
                    opponentTeamIdx,
                    playerGoals,
                    opponentGoals);

            if (winner != playerTeamIdx)
            {
                phase = TOURNEY_ELIMINATED;
                return;
            }

            BuildFinal();
        }
    }
    else if (phase == TOURNEY_FINAL)
    {
        if (finalTeams[0] == playerTeamIdx)
        {
            finalScores[0] = playerGoals;
            finalScores[1] = opponentGoals;
        }
        else
        {
            finalScores[1] = playerGoals;
            finalScores[0] = opponentGoals;
        }

        if (playerGoals == opponentGoals)
        {
            lastTieBreak = true;
            float p =
                TeamAttackRating(playerTeamIdx) +
                (float)teamList[playerTeamIdx].defense * 0.25f;
            float o =
                TeamAttackRating(opponentTeamIdx) +
                (float)teamList[opponentTeamIdx].defense * 0.25f;

            if (GetRandomValue(0, 999) / 1000.0f < p / (p + o))
                playerGoals++;
            else
                opponentGoals++;

            if (finalTeams[0] == playerTeamIdx)
            {
                finalScores[0] = playerGoals;
                finalScores[1] = opponentGoals;
            }
            else
            {
                finalScores[1] = playerGoals;
                finalScores[0] = opponentGoals;
            }
        }

        int winner =
            WinnerFromScores(
                playerTeamIdx,
                opponentTeamIdx,
                playerGoals,
                opponentGoals);

        if (winner == playerTeamIdx)
        {
            playerChampion = true;
            phase = TOURNEY_CHAMPION;
        }
        else
        {
            playerChampion = false;
            phase = TOURNEY_ELIMINATED;
        }
    }
}

TournamentTeamStats TournamentGetTeamStats(int teamIdx)
{
    if (teamIdx < 0 || teamIdx >= TOURNAMENT_TEAM_COUNT)
        return (TournamentTeamStats){0};
    return standings[teamIdx];
}

int TournamentGetQuarterFinalTeam(int matchIndex, bool firstTeam)
{
    if (matchIndex < 0 || matchIndex >= 4) return -1;
    return quarterTeams[matchIndex][firstTeam ? 0 : 1];
}

int TournamentGetSemiFinalTeam(int matchIndex, bool firstTeam)
{
    if (matchIndex < 0 || matchIndex >= 2) return -1;
    return semiTeams[matchIndex][firstTeam ? 0 : 1];
}

int TournamentGetFinalTeam(bool firstTeam)
{
    return finalTeams[firstTeam ? 0 : 1];
}

int TournamentGetQuarterFinalScore(int matchIndex, bool firstTeam)
{
    if (matchIndex < 0 || matchIndex >= 4) return 0;
    return quarterScores[matchIndex][firstTeam ? 0 : 1];
}

int TournamentGetSemiFinalScore(int matchIndex, bool firstTeam)
{
    if (matchIndex < 0 || matchIndex >= 2) return 0;
    return semiScores[matchIndex][firstTeam ? 0 : 1];
}

int TournamentGetFinalScore(bool firstTeam)
{
    return finalScores[firstTeam ? 0 : 1];
}

int TournamentGetLastOpponent(void) { return lastOpponent; }
int TournamentGetLastPlayerGoals(void) { return lastPlayerGoals; }
int TournamentGetLastOpponentGoals(void) { return lastOpponentGoals; }
bool TournamentLastMatchWasTieBreak(void) { return lastTieBreak; }
bool TournamentPlayerQualified(void) { return playerQualified; }
bool TournamentPlayerChampion(void) { return playerChampion; }

static void DrawPanel(Rectangle r, Color accent)
{
    DrawRectangleRounded(r, 0.04f, 10, Fade((Color){15, 20, 28, 255}, 0.96f));
    DrawRectangleLinesEx(r, 2.0f, Fade(accent, 0.75f));
}

static void DrawHeader(int width, const char *title, const char *subtitle)
{
    DrawRectangle(0, 0, width, 92, (Color){12, 17, 25, 245});
    DrawText(title, width / 2 - MeasureText(title, 44) / 2, 22, 44, GOLD);
    DrawText(subtitle, width / 2 - MeasureText(subtitle, 18) / 2, 67, 18, LIGHTGRAY);
}

static void DrawSmallButton(Rectangle r, const char *label, bool hover)
{
    DrawRectangleRounded(
        (Rectangle){r.x + 3, r.y + 5, r.width, r.height},
        0.18f, 10, Fade(BLACK, 0.45f));

    DrawRectangleRounded(
        r, 0.18f, 10,
        hover ? (Color){42, 126, 82, 255} : (Color){28, 82, 58, 255});

    DrawRectangleLinesEx(r, 2.0f, hover ? GOLD : (Color){100, 135, 120, 255});

    int fs = 20;
    DrawText(label,
             (int)(r.x + r.width / 2 - MeasureText(label, fs) / 2),
             (int)(r.y + r.height / 2 - fs / 2),
             fs, WHITE);
}

void UpdateTournamentTable(GameState *state)
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        *state = MENU;
        return;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
    {
        if (phase == TOURNEY_LEAGUE &&
            leagueRound < TOURNEY_LEAGUE_ROUNDS)
            *state = PLAYING;
        else if (phase == TOURNEY_QUARTER_FINAL ||
                 phase == TOURNEY_SEMI_FINAL ||
                 phase == TOURNEY_FINAL)
            *state = TOURNAMENT_BRACKET;
    }
}

void DrawTournamentTable(int width, int height, int playerTeamIdx)
{
    ClearBackground((Color){9, 13, 19, 255});
    DrawHeader(width, "TOURNAMENT", "LEAGUE TABLE  •  TOP 8 QUALIFY");

    Rectangle panel = {width / 2 - 560, 118, 1120, height - 185};
    DrawPanel(panel, GOLD);

    int xPos[] = {panel.x + 18, panel.x + 58, panel.x + 300,
                  panel.x + 385, panel.x + 455, panel.x + 525,
                  panel.x + 595, panel.x + 665, panel.x + 735,
                  panel.x + 805};
    const char *heads[] = {
        "POS", "TEAM", "P", "W", "D", "L", "GF", "GA", "GD", "PTS"
    };

    for (int i = 0; i < 10; i++)
        DrawText(heads[i], xPos[i], panel.y + 18, 16, LIGHTGRAY);

    int ranked[TOURNAMENT_TEAM_COUNT];
    TournamentGetRankedTeams(ranked);

    for (int row = 0; row < TOURNAMENT_TEAM_COUNT; row++)
    {
        int team = ranked[row];
        TournamentTeamStats s = standings[team];
        int y = (int)panel.y + 48 + row * 43;

        Color rowColor =
            team == playerTeamIdx ? Fade(GOLD, 0.20f) :
            row < 8 ? Fade(GREEN, 0.07f) :
            Fade(RED, 0.07f);

        DrawRectangle((int)panel.x + 8, y - 5, (int)panel.width - 16, 36, rowColor);
        DrawText(TextFormat("%d", row + 1), xPos[0], y, 17, row < 8 ? WHITE : LIGHTGRAY);

        if (teamList[team].flag.id > 0)
        {
            DrawTexturePro(
                teamList[team].flag,
                (Rectangle){0, 0, (float)teamList[team].flag.width, (float)teamList[team].flag.height},
                (Rectangle){xPos[1] - 34, y - 3, 28, 20},
                (Vector2){0, 0}, 0, WHITE);
        }

        DrawText(teamList[team].name, xPos[1], y, 17,
                 team == playerTeamIdx ? GOLD : WHITE);
        DrawText(TextFormat("%d", s.played), xPos[2], y, 17, WHITE);
        DrawText(TextFormat("%d", s.wins), xPos[3], y, 17, GREEN);
        DrawText(TextFormat("%d", s.draws), xPos[4], y, 17, YELLOW);
        DrawText(TextFormat("%d", s.losses), xPos[5], y, 17, RED);
        DrawText(TextFormat("%d", s.goalsFor), xPos[6], y, 17, WHITE);
        DrawText(TextFormat("%d", s.goalsAgainst), xPos[7], y, 17, WHITE);
        DrawText(TextFormat("%+d", s.goalDifference), xPos[8], y, 17,
                 s.goalDifference >= 0 ? GREEN : RED);
        DrawText(TextFormat("%d", s.points), xPos[9], y, 17, GOLD);
    }

    const char *prompt =
        phase == TOURNEY_LEAGUE && leagueRound < TOURNEY_LEAGUE_ROUNDS
            ? TextFormat("ENTER  •  NEXT MATCH  (%d/9)", leagueRound + 1)
            : "ENTER  •  VIEW KNOCKOUT BRACKET";

    DrawText(prompt,
             width / 2 - MeasureText(prompt, 18) / 2,
             height - 50, 18, LIGHTGRAY);
}

static void DrawBracketMatch(
    int x, int y, int w, int h,
    int teamA, int teamB, int scoreA, int scoreB,
    int playerTeamIdx)
{
    DrawRectangleRounded((Rectangle){x, y, w, h}, 0.08f, 8, (Color){22, 29, 39, 255});
    DrawRectangleLinesEx((Rectangle){x, y, w, h}, 2,
                         (teamA == playerTeamIdx || teamB == playerTeamIdx)
                             ? GOLD : DARKGRAY);

    const char *a = teamA >= 0 ? teamList[teamA].code : "---";
    const char *b = teamB >= 0 ? teamList[teamB].code : "---";

    DrawText(TextFormat("%s  %d", a, scoreA), x + 14, y + 13, 18,
             teamA == playerTeamIdx ? GOLD : WHITE);
    DrawText(TextFormat("%s  %d", b, scoreB), x + 14, y + 43, 18,
             teamB == playerTeamIdx ? GOLD : WHITE);
}

void UpdateTournamentBracket(GameState *state)
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        *state = MENU;
        return;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
    {
        if (phase == TOURNEY_QUARTER_FINAL ||
            phase == TOURNEY_SEMI_FINAL ||
            phase == TOURNEY_FINAL)
            *state = PLAYING;
        else if (phase == TOURNEY_CHAMPION)
            *state = TOURNAMENT_CHAMPION;
    }
}

void DrawTournamentBracket(int width, int height, int playerTeamIdx)
{
    ClearBackground((Color){9, 13, 19, 255});

    const char *title =
        phase == TOURNEY_QUARTER_FINAL ? "QUARTER-FINALS" :
        phase == TOURNEY_SEMI_FINAL ? "SEMI-FINALS" :
        "THE FINAL";

    DrawHeader(width, "TOURNAMENT BRACKET", title);

    if (phase == TOURNEY_QUARTER_FINAL)
    {
        int y = 140;
        for (int i = 0; i < 4; i++)
        {
            DrawBracketMatch(
                90 + (i % 2) * 470,
                y + (i / 2) * 220,
                350, 82,
                quarterTeams[i][0], quarterTeams[i][1],
                quarterScores[i][0], quarterScores[i][1],
                playerTeamIdx);
        }
    }
    else if (phase == TOURNEY_SEMI_FINAL)
    {
        DrawBracketMatch(120, 230, 350, 82,
                         semiTeams[0][0], semiTeams[0][1],
                         semiScores[0][0], semiScores[0][1], playerTeamIdx);
        DrawBracketMatch(width - 470, 230, 350, 82,
                         semiTeams[1][0], semiTeams[1][1],
                         semiScores[1][0], semiScores[1][1], playerTeamIdx);
    }
    else
    {
        DrawBracketMatch(width / 2 - 175, 255, 350, 82,
                         finalTeams[0], finalTeams[1],
                         finalScores[0], finalScores[1], playerTeamIdx);
    }

    const char *next = TextFormat(
        "NEXT: %s",
        TournamentGetCurrentOpponent(playerTeamIdx) >= 0
            ? teamList[TournamentGetCurrentOpponent(playerTeamIdx)].name
            : "COMPLETE");

    DrawText(next, width / 2 - MeasureText(next, 22) / 2,
             height - 95, 22, GOLD);
    DrawText("ENTER  •  PLAY MATCH     ESC  •  MAIN MENU",
             width / 2 - MeasureText("ENTER  •  PLAY MATCH     ESC  •  MAIN MENU", 17) / 2,
             height - 55, 17, LIGHTGRAY);
}

void UpdateTournamentChampion(GameState *state)
{
    if (IsKeyPressed(KEY_ESCAPE) ||
        IsKeyPressed(KEY_ENTER) ||
        IsKeyPressed(KEY_SPACE))
        *state = MENU;
}

void DrawTournamentChampion(int width, int height, int playerTeamIdx)
{
    ClearBackground((Color){8, 18, 14, 255});

    float pulse = (sinf((float)GetTime() * 3.0f) + 1.0f) * 0.5f;
    DrawCircle(width / 2, 230, 105 + pulse * 10, Fade(GOLD, 0.10f));

    DrawText("CHAMPIONS!",
             width / 2 - MeasureText("CHAMPIONS!", 62) / 2,
             70, 62, GOLD);

    DrawText("TOURNAMENT WINNER",
             width / 2 - MeasureText("TOURNAMENT WINNER", 24) / 2,
             145, 24, WHITE);

    int trophyX = width / 2;
    DrawRectangle(trophyX - 42, 220, 84, 58, GOLD);
    DrawRectangle(trophyX - 30, 274, 60, 10, GOLD);
    DrawRectangle(trophyX - 48, 284, 96, 12, GOLD);
    DrawRectangleLinesEx(
        (Rectangle){trophyX - 42, 220, 84, 58},
        4, Fade(WHITE, 0.65f));
    DrawLineEx(
        (Vector2){(float)trophyX - 42, 232},
        (Vector2){(float)trophyX - 68, 232},
        6, GOLD);
    DrawLineEx(
        (Vector2){(float)trophyX - 68, 232},
        (Vector2){(float)trophyX - 68, 262},
        6, GOLD);
    DrawLineEx(
        (Vector2){(float)trophyX + 42, 232},
        (Vector2){(float)trophyX + 68, 232},
        6, GOLD);
    DrawLineEx(
        (Vector2){(float)trophyX + 68, 232},
        (Vector2){(float)trophyX + 68, 262},
        6, GOLD);

    if (teamList[playerTeamIdx].flag.id > 0)
    {
        DrawTexturePro(
            teamList[playerTeamIdx].flag,
            (Rectangle){0, 0, (float)teamList[playerTeamIdx].flag.width,
                        (float)teamList[playerTeamIdx].flag.height},
            (Rectangle){(float)width / 2 - 65, 295, 130, 80},
            (Vector2){0, 0}, 0, WHITE);
    }

    DrawText(teamList[playerTeamIdx].name,
             width / 2 - MeasureText(teamList[playerTeamIdx].name, 40) / 2,
             395, 40, WHITE);

    TournamentTeamStats s = standings[playerTeamIdx];
    DrawText(TextFormat("Matches Won: %d", s.wins + 3),
             width / 2 - MeasureText(TextFormat("Matches Won: %d", s.wins + 3), 22) / 2,
             470, 22, LIGHTGRAY);
    DrawText(TextFormat("Tournament Matches: %d", playerTournamentMatches),
             width / 2 - MeasureText(TextFormat("Tournament Matches: %d", playerTournamentMatches), 22) / 2,
             505, 22, LIGHTGRAY);
    DrawText(TextFormat("Tournament Goals: %d", playerTournamentGoals),
             width / 2 - MeasureText(TextFormat("Tournament Goals: %d", playerTournamentGoals), 22) / 2,
             540, 22, LIGHTGRAY);

    DrawSmallButton(
        (Rectangle){width / 2 - 145, 565, 290, 58},
        "CONTINUE",
        true);
}

void UpdateTournamentEliminated(GameState *state)
{
    if (IsKeyPressed(KEY_ESCAPE) ||
        IsKeyPressed(KEY_ENTER) ||
        IsKeyPressed(KEY_SPACE))
        *state = MENU;
}

void DrawTournamentEliminated(int width, int height, int playerTeamIdx)
{
    ClearBackground((Color){20, 10, 12, 255});

    const char *title =
        phase == TOURNEY_ELIMINATED &&
        leagueRound >= TOURNEY_LEAGUE_ROUNDS &&
        !playerQualified
            ? "LEAGUE ELIMINATED"
            : "TOURNAMENT OVER";

    DrawText(title, width / 2 - MeasureText(title, 52) / 2,
             110, 52, RED);

    TournamentTeamStats s = standings[playerTeamIdx];

    DrawText(teamList[playerTeamIdx].name,
             width / 2 - MeasureText(teamList[playerTeamIdx].name, 34) / 2,
             200, 34, WHITE);

    DrawText(TextFormat("Record  %dW  %dD  %dL", s.wins, s.draws, s.losses),
             width / 2 - MeasureText(TextFormat("Record  %dW  %dD  %dL", s.wins, s.draws, s.losses), 22) / 2,
             270, 22, LIGHTGRAY);
    DrawText(TextFormat("Points  %d    GD  %+d", s.points, s.goalDifference),
             width / 2 - MeasureText(TextFormat("Points  %d    GD  %+d", s.points, s.goalDifference), 22) / 2,
             310, 22, LIGHTGRAY);
    DrawText(TextFormat("Tournament Matches  %d    Goals  %d",
                        playerTournamentMatches, playerTournamentGoals),
             width / 2 - MeasureText(TextFormat("Tournament Matches  %d    Goals  %d",
                        playerTournamentMatches, playerTournamentGoals), 20) / 2,
             350, 20, LIGHTGRAY);

    DrawSmallButton(
        (Rectangle){width / 2 - 145, 400, 290, 58},
        "MAIN MENU",
        true);

    DrawText("ENTER / SPACE  •  CONTINUE",
             width / 2 - MeasureText("ENTER / SPACE  •  CONTINUE", 18) / 2,
             height - 70, 18, LIGHTGRAY);
}
