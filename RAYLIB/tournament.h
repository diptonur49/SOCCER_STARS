#ifndef TOURNAMENT_H
#define TOURNAMENT_H

#include "raylib.h"
#include "menu.h"
#include "team_select.h"

#define TOURNAMENT_TEAM_COUNT 10
#define TOURNEY_LEAGUE_ROUNDS 9
#define TOURNAMENT_TOP_TEAMS 8

typedef enum TournamentPhase
{
    TOURNEY_INACTIVE,
    TOURNEY_LEAGUE,
    TOURNEY_QUARTER_FINAL,
    TOURNEY_SEMI_FINAL,
    TOURNEY_FINAL,
    TOURNEY_CHAMPION,
    TOURNEY_ELIMINATED
} TournamentPhase;

typedef struct TournamentTeamStats
{
    int played;
    int wins;
    int draws;
    int losses;
    int goalsFor;
    int goalsAgainst;
    int goalDifference;
    int points;
} TournamentTeamStats;

void TournamentStart(int playerTeamIdx);
void TournamentReset(void);

int TournamentGetCurrentOpponent(int playerTeamIdx);
int TournamentGetLeagueRound(void);
TournamentPhase TournamentGetPhase(void);

void TournamentFinishLeagueMatch(
    int playerTeamIdx,
    int opponentTeamIdx,
    int playerGoals,
    int opponentGoals);

void TournamentFinishKnockoutMatch(
    int playerTeamIdx,
    int opponentTeamIdx,
    int playerGoals,
    int opponentGoals);

void TournamentGetRankedTeams(int ranked[TOTAL_TEAMS]);
TournamentTeamStats TournamentGetTeamStats(int teamIdx);

int TournamentGetQuarterFinalTeam(int matchIndex, bool firstTeam);
int TournamentGetSemiFinalTeam(int matchIndex, bool firstTeam);
int TournamentGetFinalTeam(bool firstTeam);

int TournamentGetQuarterFinalScore(int matchIndex, bool firstTeam);
int TournamentGetSemiFinalScore(int matchIndex, bool firstTeam);
int TournamentGetFinalScore(bool firstTeam);

int TournamentGetLastOpponent(void);
int TournamentGetLastPlayerGoals(void);
int TournamentGetLastOpponentGoals(void);
bool TournamentLastMatchWasTieBreak(void);

bool TournamentPlayerQualified(void);
bool TournamentPlayerChampion(void);

void UpdateTournamentTable(GameState *state);
void DrawTournamentTable(int width, int height, int playerTeamIdx);

void UpdateTournamentBracket(GameState *state);
void DrawTournamentBracket(int width, int height, int playerTeamIdx);

void UpdateTournamentChampion(GameState *state);
void DrawTournamentChampion(int width, int height, int playerTeamIdx);

void UpdateTournamentEliminated(GameState *state);
void DrawTournamentEliminated(int width, int height, int playerTeamIdx);

#endif
