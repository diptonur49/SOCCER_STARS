#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
#include "menu.h"
#include "team_select.h"
#include "leaderboard.h"
#include "tournament.h"
#include "feedback.h"

#define TEAM_SIZE 5
#define STOP_SPEED 8.0f
#define PLAYER_FRICTION 0.985f
#define BALL_FRICTION 0.985f
#define MAX_PULL 100.0f
#define SHOT_MULTIPLIER 15.0f
#define AI_SHOT_SPEED 1500.0f
#define MATCH_DURATION 180.0f

typedef struct Player
{
    Vector2 position;
    Vector2 velocity;
    float radius;
    Color color;
    Texture2D texture;
    float rotation;
} Player;

typedef enum
{
    BLUE_TURN,
    RED_TURN
} Turn;

void ResetPositions(Player teamBlue[], Player teamRed[], Player *ball, float initW, float initH)
{
    teamBlue[0].position = (Vector2){186.0f, initH / 2.0f};
    teamBlue[1].position = (Vector2){initW / 2.0f - 320, initH / 2.0f - 180};
    teamBlue[2].position = (Vector2){initW / 2.0f - 320, initH / 2.0f + 180};
    teamBlue[3].position = (Vector2){initW / 2.0f - 120, initH / 2.0f - 110};
    teamBlue[4].position = (Vector2){initW / 2.0f - 120, initH / 2.0f + 110};

    teamRed[0].position = (Vector2){initW - 186.0f, initH / 2.0f};
    teamRed[1].position = (Vector2){initW / 2.0f + 320, initH / 2.0f - 180};
    teamRed[2].position = (Vector2){initW / 2.0f + 320, initH / 2.0f + 180};
    teamRed[3].position = (Vector2){initW / 2.0f + 120, initH / 2.0f - 110};
    teamRed[4].position = (Vector2){initW / 2.0f + 120, initH / 2.0f + 110};

    for (int i = 0; i < TEAM_SIZE; i++)
    {
        teamBlue[i].velocity = (Vector2){0, 0};
        teamRed[i].velocity = (Vector2){0, 0};
    }

    ball->position = (Vector2){initW / 2.0f, initH / 2.0f};
    ball->velocity = (Vector2){0, 0};
    ball->rotation = 0.0f;
}

bool IsMoving(Vector2 velocity)
{
    return Vector2Length(velocity) > STOP_SPEED;
}

bool EverythingStopped(Player blue[], Player red[], Player *ball)
{
    if (IsMoving(ball->velocity))
        return false;

    for (int i = 0; i < TEAM_SIZE; i++)
    {
        if (IsMoving(blue[i].velocity) || IsMoving(red[i].velocity))
            return false;
    }
    return true;
}

void StopSmallVelocity(Vector2 *velocity)
{
    if (Vector2Length(*velocity) <= STOP_SPEED)
    {
        velocity->x = 0.0f;
        velocity->y = 0.0f;
    }
}

void KeepCircleInsideField(Player *p, int width, int height, float goalTop, float goalBottom)
{
    float fieldBorderX = 145.0f;
    float fieldBorderY = 62.0f;
    float leftGoalBackX = 77.0f;
    float rightGoalBackX = (float)width - 76.0f;
    bool insideGoalY = (p->position.y >= goalTop) && (p->position.y <= goalBottom);

    if (insideGoalY)
    {
        if (p->position.x <= leftGoalBackX + p->radius)
        {
            p->position.x = leftGoalBackX + p->radius;
            p->velocity.x *= -1.0f;
        }
        if (p->position.x >= rightGoalBackX - p->radius)
        {
            p->position.x = rightGoalBackX - p->radius;
            p->velocity.x *= -1.0f;
        }

        if (p->position.x < fieldBorderX || p->position.x > width - fieldBorderX)
        {
            if (p->position.y <= goalTop + p->radius)
            {
                p->position.y = goalTop + p->radius;
                p->velocity.y *= -1.0f;
            }
            if (p->position.y >= goalBottom - p->radius)
            {
                p->position.y = goalBottom - p->radius;
                p->velocity.y *= -1.0f;
            }
        }
    }
    else
    {
        if (p->position.y <= fieldBorderY + p->radius)
        {
            p->position.y = fieldBorderY + p->radius;
            p->velocity.y *= -1.0f;
        }
        if (p->position.y >= height - fieldBorderY - p->radius)
        {
            p->position.y = height - fieldBorderY - p->radius;
            p->velocity.y *= -1.0f;
        }
        if (p->position.x <= fieldBorderX + p->radius)
        {
            p->position.x = fieldBorderX + p->radius;
            p->velocity.x *= -1.0f;
        }
        if (p->position.x >= width - fieldBorderX - p->radius)
        {
            p->position.x = width - fieldBorderX - p->radius;
            p->velocity.x *= -1.0f;
        }
    }
}

void UpdateBody(Player *p, float dt, float friction, int width, int height, float goalTop, float goalBottom)
{
    p->position = Vector2Add(p->position, Vector2Scale(p->velocity, dt));
    KeepCircleInsideField(p, width, height, goalTop, goalBottom);
    p->velocity = Vector2Scale(p->velocity, friction);
    StopSmallVelocity(&p->velocity);
}

void col2bodies(Player *a, Player *b, float restitution, Sound metalSound)
{
    if (!CheckCollisionCircles(a->position, a->radius, b->position, b->radius))
        return;

    Vector2 normal = Vector2Subtract(b->position, a->position);
    float distance = Vector2Length(normal);
    if (distance < 0.001f)
    {
        normal = (Vector2){1.0f, 0.0f};
        distance = 0.001f;
    }
    else
    {
        normal = Vector2Scale(normal, 1.0f / distance);
    }

    float overlap = (a->radius + b->radius) - distance;
    a->position = Vector2Subtract(a->position, Vector2Scale(normal, overlap * 0.5f));
    b->position = Vector2Add(b->position, Vector2Scale(normal, overlap * 0.5f));

    Vector2 relativeVelocity = Vector2Subtract(b->velocity, a->velocity);
    float speedAlongNormal = Vector2DotProduct(relativeVelocity, normal);
    if (speedAlongNormal >= 0.0f)
        return;

    PlaySound(metalSound);

    float impulse = -(1.0f + restitution) * speedAlongNormal * 0.5f;
    a->velocity = Vector2Subtract(a->velocity, Vector2Scale(normal, impulse));
    b->velocity = Vector2Add(b->velocity, Vector2Scale(normal, impulse));
}

void PlayerBallCol(Player *player, Player *ball, Sound shotSound)
{
    if (!CheckCollisionCircles(player->position, player->radius, ball->position, ball->radius))
        return;

    Vector2 normal = Vector2Subtract(ball->position, player->position);
    float distance = Vector2Length(normal);
    if (distance < 0.001f)
    {
        normal = (Vector2){1.0f, 0.0f};
        distance = 0.001f;
    }
    else
    {
        normal = Vector2Scale(normal, 1.0f / distance);
    }

    float overlap = player->radius + ball->radius - distance;
    ball->position = Vector2Add(ball->position, Vector2Scale(normal, overlap));

    Vector2 relativeVelocity = Vector2Subtract(ball->velocity, player->velocity);
    float speedAlongNormal = Vector2DotProduct(relativeVelocity, normal);
    if (speedAlongNormal >= 0.0f)
        return;

    PlaySound(shotSound);

    float impulse = -(1.0f + 1.1f) * speedAlongNormal;
    ball->velocity = Vector2Add(ball->velocity, Vector2Scale(normal, impulse * 0.82f));
    player->velocity = Vector2Subtract(player->velocity, Vector2Scale(normal, impulse * 0.18f));
}

int ChooseRedPlayer(Player red[], Player ball, float goalTop, float goalBottom)
{
    int best = 0;
    float bestScore = -999999.0f;
    Vector2 blueGoalCenter = {145.0f, (goalTop + goalBottom) / 2.0f};

    for (int i = 0; i < TEAM_SIZE; i++)
    {
        float distToBall = Vector2Distance(red[i].position, ball.position);
        Vector2 playerToBall = Vector2Normalize(Vector2Subtract(ball.position, red[i].position));
        Vector2 ballToGoal = Vector2Normalize(Vector2Subtract(blueGoalCenter, ball.position));
        float alignment = Vector2DotProduct(playerToBall, ballToGoal);
        float score = (alignment * 500.0f) - distToBall;
        if (red[i].position.x < ball.position.x - 20.0f)
        {
            score -= 1000.0f;
        }

        if (score > bestScore)
        {
            bestScore = score;
            best = i;
        }
    }
    return best;
}

void TakeRedAITurn(Player red[], Player ball, int height,
                   float goalTop, float goalBottom,
                   Difficulty difficulty,
                   int teamAttack,
                   int teamPower)
{
    int chosen = ChooseRedPlayer(red, ball, goalTop, goalBottom);
    Player *aiPlayer = &red[chosen];

    Vector2 targets[3] = {
        {145.0f, goalTop + 25.0f},
        {145.0f, (goalTop + goalBottom) / 2.0f},
        {145.0f, goalBottom - 25.0f}};

    Vector2 bestAimDirection = {-1.0f, 0.0f};
    float bestShotQuality = -99999.0f;

    for (int t = 0; t < 3; t++)
    {
        Vector2 targetGoalPos = targets[t];

        Vector2 ballToGoalDir =
            Vector2Normalize(
                Vector2Subtract(targetGoalPos, ball.position));

        float hitDistance = aiPlayer->radius + ball.radius;

        Vector2 idealHitPos =
            Vector2Subtract(
                ball.position,
                Vector2Scale(ballToGoalDir, hitDistance));

        Vector2 aimDir =
            Vector2Normalize(
                Vector2Subtract(idealHitPos, aiPlayer->position));

        float quality =
            Vector2DotProduct(aimDir, ballToGoalDir);

        if (quality > bestShotQuality)
        {
            bestShotQuality = quality;
            bestAimDirection = aimDir;
        }
    }

    if (bestShotQuality < 0.2f)
    {
        Vector2 wallTarget = {
            (145.0f + ball.position.x) / 2.0f,
            62.0f};

        Vector2 ballToWallDir =
            Vector2Normalize(
                Vector2Subtract(wallTarget, ball.position));

        Vector2 idealHitPos =
            Vector2Subtract(
                ball.position,
                Vector2Scale(
                    ballToWallDir,
                    aiPlayer->radius + ball.radius));

        bestAimDirection =
            Vector2Normalize(
                Vector2Subtract(
                    idealHitPos,
                    aiPlayer->position));
    }

    float aiPower;
    float aimError = 0.0f;

    switch (difficulty)
    {
    case DIFFICULTY_EASY:
        aiPower = 1050.0f;
        aimError = GetRandomValue(-12, 12) * DEG2RAD;
        break;

    case DIFFICULTY_NORMAL:

        aiPower = 1500.0f;
        aimError = GetRandomValue(-5, 5) * DEG2RAD;
        break;

    case DIFFICULTY_HARD:

        aiPower = 1750.0f;
        aimError = 0.0f;
        break;

    default:
        aiPower = 1750.0f;
        aimError = 0.0f;
        break;
    }

    float attackAccuracy =
        ((float)teamAttack - 8.0f) * 0.45f * DEG2RAD;
    aimError -= attackAccuracy;
    if (teamAttack >= 9)
        aimError *= 0.80f;

    aiPower *= 0.94f + (float)teamPower * 0.012f;

    float angle =
        atan2f(
            bestAimDirection.y,
            bestAimDirection.x);

    angle += aimError;

    Vector2 finalAimDirection = {
        cosf(angle),
        sinf(angle)};

    aiPlayer->velocity =
        Vector2Scale(
            finalAimDirection,
            aiPower);
}
void Draw3DPlayer(Player p)
{
    Vector2 pos = p.position;
    float r = p.radius;

    DrawCircleV((Vector2){pos.x + 4, pos.y + 5}, r, ColorAlpha(BLACK, 0.35f));
    Color darkColor = ColorTint(p.color, (Color){130, 130, 130, 255});
    DrawCircleV(pos, r, darkColor);
    DrawCircleV(pos, r - 3.0f, p.color);

    if (p.texture.id > 0)
    {
        float flagSize = (r - 4.0f) * 2.0f;
        Rectangle src = {0.0f, 0.0f, (float)p.texture.width, (float)p.texture.height};
        Rectangle dest = {pos.x, pos.y, flagSize, flagSize};
        Vector2 origin = {flagSize / 2.0f, flagSize / 2.0f};

        DrawTexturePro(p.texture, src, dest, origin, 0.0f, WHITE);
    }

    Vector2 lightPos = {pos.x - r * 0.22f, pos.y - r * 0.22f};
    DrawCircleV(lightPos, r * 0.50f, ColorAlpha(WHITE, 0.20f));
    Vector2 glossPos = {pos.x - r * 0.35f, pos.y - r * 0.35f};
    DrawCircleV(glossPos, r * 0.18f, ColorAlpha(WHITE, 0.55f));
}

int main(void)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1920, 1080, "SOCCER STARS");
    ChangeDirectory(GetApplicationDirectory());
    SetExitKey(KEY_NULL);
    InitAudioDevice();
    SetWindowMinSize(800, 450);
    SetTargetFPS(100);

    float initW = (float)GetScreenWidth();
    float initH = (float)GetScreenHeight();

    Texture2D fieldTex = LoadTexture("assets/sprites/field.png");
    Texture2D ballTex = LoadTexture("assets/sprites/soccer-ball.png");

    Music crowdMusic = LoadMusicStream("assets/audio/crowd.mp3");
    crowdMusic.looping = true;
    SetMusicVolume(crowdMusic, 0.05f);

    Sound goalSound = LoadSound("assets/audio/goal.mp3");
    SetSoundVolume(goalSound, 0.5f);

    Sound metalSound = LoadSound("assets/audio/metal.mp3");
    SetSoundVolume(metalSound, 1.0f);

    Sound shotSound = LoadSound("assets/audio/shot.mp3");
    SetSoundVolume(shotSound, 1.0f);

    Sound rewardSound = LoadSound("assets/audio/jump.wav");
    SetSoundVolume(rewardSound, 0.55f);

    FeedbackInit(shotSound, goalSound, rewardSound);

    InitTeamSelect();
    InitLeaderboard();

    int scoreBlue = 0;
    int scoreRed = 0;

    float aiDelayTimer = 0.0f;
    float matchTimer = MATCH_DURATION;

    float fastestGoalTime = -1.0f;
    int fastestGoalTeam = 0;

    bool gameOver = false;
    bool leaderboardSaved = false;

    int winner = 0;
    bool isGoalScored = false;
    float goalTimer = 0.0f;
    int lastGoalTeam = 0;
    Player teamBlue[TEAM_SIZE] = {
        {{186.0f, initH / 2.0f}, {0, 0}, 30, BLUE, {0}, 0.0f},
        {{initW / 2.0f - 320, initH / 2.0f - 180}, {0, 0}, 30, BLUE, {0}, 0.0f},
        {{initW / 2.0f - 320, initH / 2.0f + 180}, {0, 0}, 30, BLUE, {0}, 0.0f},
        {{initW / 2.0f - 120, initH / 2.0f - 110}, {0, 0}, 30, BLUE, {0}, 0.0f},
        {{initW / 2.0f - 120, initH / 2.0f + 110}, {0, 0}, 30, BLUE, {0}, 0.0f}};

    Player teamRed[TEAM_SIZE] = {
        {{initW - 186.0f, initH / 2.0f}, {0, 0}, 30, RED, {0}, 0.0f},
        {{initW / 2.0f + 320, initH / 2.0f - 180}, {0, 0}, 30, RED, {0}, 0.0f},
        {{initW / 2.0f + 320, initH / 2.0f + 180}, {0, 0}, 30, RED, {0}, 0.0f},
        {{initW / 2.0f + 120, initH / 2.0f - 110}, {0, 0}, 30, RED, {0}, 0.0f},
        {{initW / 2.0f + 120, initH / 2.0f + 110}, {0, 0}, 30, RED, {0}, 0.0f}};

    Player ball = {{initW / 2.0f, initH / 2.0f}, {0, 0}, 18, WHITE, ballTex, 0.0f};

    Turn currentTurn = BLUE_TURN;
    bool shotInProgress = false;
    bool aiShotTaken = false;
    bool dragging = false;
    int selectedPlayer = -1;
    Vector2 mouse = {0};
    Vector2 range = {0};
    MatchType currentMatchType = MATCH_1_PLAYER;

    Difficulty currentDifficulty =
        DIFFICULTY_NORMAL;
    GameState gameState = SPLASH;
    GameMode currentMode = MODE_QUICK;
    LoadMenuAssets();

    int playerTeamIdx = 0;
    int opponentTeamIdx = 1;
    bool teamsInitialized = false;
    bool teamSelectResetDone = false;

    Vector2 lastShotOrigin = {0};
    Vector2 lastShotAim = {1, 0};
    float lastShotPullPower = 0.0f;
    int lastShotTeam = 0;
    bool shotFeedbackPending = false;
    bool lastGoalWasPlayerShot = false;
    ShotQuality lastShotQuality = SHOT_BAD;
    while (!WindowShouldClose())
    {
        if (gameState != TEAM_SELECT)
        {
            teamSelectResetDone = false;
        }

        if (gameState == TEAM_SELECT && !teamSelectResetDone)
        {
            ResetTeamSelection();
            teamSelectResetDone = true;
        }
        float dt = GetFrameTime();
        int width = GetScreenWidth();
        int height = GetScreenHeight();
        float goalTop = height / 2.0f - 80.0f;
        float goalBottom = height / 2.0f + 80.0f;

        if (gameState == EXIT)
        {
            break;
        }
        if (IsKeyPressed(KEY_ESCAPE))
        {
            if (gameState == PLAYING)
            {

                gameState =
                    (currentMode == MODE_TOURNAMENT)
                        ? TOURNAMENT_TABLE
                        : TEAM_SELECT;
                teamsInitialized = false;
                ResetTeamSelection();
                continue;
            }
            else if (gameState == TEAM_SELECT)
            {

                if (currentMatchType == MATCH_1_PLAYER)
                {
                    gameState = DIFFICULTY_SELECT;
                }
                else
                {
                    gameState = QUICK_MATCH_MODE;
                }
            }
            else if (gameState == DIFFICULTY_SELECT)
            {
                gameState = QUICK_MATCH_MODE;
            }
            else if (gameState == QUICK_MATCH_MODE)
            {
                gameState = MENU;
            }
            else if (gameState == INSTRUCTIONS)
            {
                
                gameState = MENU;
            }
            else if (gameState == LEADERBOARD)
            {
                
                gameState = MENU;
            }
        }
        if (gameState == SPLASH)
        {
            UpdateSplash(&gameState);
            UpdateMenuMusic();

            BeginDrawing();
            ClearBackground(BLACK);
            DrawSplash(width, height);
            EndDrawing();

            continue;
        }

        if (gameState == MENU)
        {
            UpdateMenu(
                &gameState,
                &currentMode);

            UpdateMenuMusic();

            BeginDrawing();

            DrawMenu(
                width,
                height);

            EndDrawing();

            continue;
        }
        if (gameState == QUICK_MATCH_MODE)
        {
            UpdateQuickMatchMode(
                &gameState,
                &currentMatchType);

            UpdateMenuMusic();

            BeginDrawing();

            DrawQuickMatchMode(
                width,
                height);

            EndDrawing();

            continue;
        }
        if (gameState == DIFFICULTY_SELECT)
        {
            UpdateDifficultySelect(
                &gameState,
                &currentDifficulty);

            UpdateMenuMusic();

            BeginDrawing();

            DrawDifficultySelect(
                width,
                height);

            EndDrawing();

            continue;
        }
        if (gameState == TOURNAMENT_TABLE)
        {
            UpdateTournamentTable(&gameState);

            if (gameState == PLAYING)
                opponentTeamIdx =
                    TournamentGetCurrentOpponent(playerTeamIdx);

            UpdateMenuMusic();

            BeginDrawing();
            DrawTournamentTable(width, height, playerTeamIdx);
            EndDrawing();

            continue;
        }

        if (gameState == TOURNAMENT_BRACKET)
        {
            UpdateTournamentBracket(&gameState);

            if (gameState == PLAYING)
                opponentTeamIdx =
                    TournamentGetCurrentOpponent(playerTeamIdx);

            UpdateMenuMusic();

            BeginDrawing();
            DrawTournamentBracket(width, height, playerTeamIdx);
            EndDrawing();

            continue;
        }

        if (gameState == TOURNAMENT_CHAMPION)
        {
            UpdateTournamentChampion(&gameState);
            UpdateMenuMusic();

            BeginDrawing();
            DrawTournamentChampion(width, height, playerTeamIdx);
            EndDrawing();

            continue;
        }

        if (gameState == TOURNAMENT_ELIMINATED)
        {
            UpdateTournamentEliminated(&gameState);
            UpdateMenuMusic();

            BeginDrawing();
            DrawTournamentEliminated(width, height, playerTeamIdx);
            EndDrawing();

            continue;
        }

        if (gameState == LEADERBOARD)
        {
            UpdateLeaderboardScreen(
                &gameState);

            UpdateMenuMusic();

            BeginDrawing();

            DrawLeaderboard(
                width,
                height);

            EndDrawing();

            continue;
        }
        if (gameState == INSTRUCTIONS)
        {
            UpdateInstructions(&gameState);
            UpdateMenuMusic();

            BeginDrawing();
            DrawInstructions(width, height);
            EndDrawing();

            continue;
        }

        if (gameState == TEAM_SELECT)
        {
            UpdateTeamSelect(
                &gameState,
                currentMode,
                currentMatchType,

                &playerTeamIdx,
                &opponentTeamIdx);

            UpdateMenuMusic();

            BeginDrawing();

            DrawTeamSelect(
                width,
                height,

                currentMode,
                currentMatchType);

            EndDrawing();

            continue;
        }

        if (gameState == PLAYING)
        {

            if (!teamsInitialized)
            {
                Team team1Data = teamList[playerTeamIdx];
                Team team2Data = teamList[opponentTeamIdx];

                for (int i = 0; i < TEAM_SIZE; i++)
                {
                    teamBlue[i].color = team1Data.primaryColor;
                    teamBlue[i].texture = team1Data.circleFlag;

                    teamRed[i].color = team2Data.primaryColor;
                    teamRed[i].texture = team2Data.circleFlag;
                }

                scoreBlue = 0;
                scoreRed = 0;

                leaderboardSaved = false;
                fastestGoalTime = -1.0f;
                fastestGoalTeam = 0;
                matchTimer = MATCH_DURATION;
                gameOver = false;
                winner = 0;
                isGoalScored = false;
                currentTurn = BLUE_TURN;
                shotInProgress = false;
                aiShotTaken = false;
                ResetPositions(teamBlue, teamRed, &ball, (float)width, (float)height);

                FeedbackResetMatch();
                lastShotTeam = 0;
                shotFeedbackPending = false;
                lastGoalWasPlayerShot = false;
                lastShotQuality = SHOT_BAD;

                teamsInitialized = true;
            }

            if (!IsMusicStreamPlaying(crowdMusic))
            {
                PlayMusicStream(crowdMusic);
            }
            UpdateMusicStream(crowdMusic);

            if (!gameOver)
            {
                matchTimer -= dt;
                if (matchTimer <= 0.0f)
                {
                    matchTimer = 0.0f;
                    gameOver = true;
                    if (scoreBlue > scoreRed)
                        winner = 1;
                    else if (scoreRed > scoreBlue)
                        winner = 2;
                    else
                        winner = 0;
                }
            }
            else
            {
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
                {
                    if (currentMode == MODE_TOURNAMENT)
                    {
                        if (TournamentGetPhase() == TOURNEY_LEAGUE)
                        {
                            TournamentFinishLeagueMatch(
                                playerTeamIdx,
                                opponentTeamIdx,
                                scoreBlue,
                                scoreRed);
                        }
                        else
                        {
                            TournamentFinishKnockoutMatch(
                                playerTeamIdx,
                                opponentTeamIdx,
                                scoreBlue,
                                scoreRed);
                        }

                        TournamentPhase nextPhase =
                            TournamentGetPhase();

                        if (nextPhase == TOURNEY_CHAMPION)
                            gameState = TOURNAMENT_CHAMPION;
                        else if (nextPhase == TOURNEY_ELIMINATED)
                            gameState = TOURNAMENT_ELIMINATED;
                        else if (nextPhase == TOURNEY_LEAGUE)
                            gameState = TOURNAMENT_TABLE;
                        else
                            gameState = TOURNAMENT_BRACKET;
                    }
                    else
                    {
                        gameState = MENU;
                    }

                    teamsInitialized = false;
                }
            }

            mouse = GetMousePosition();
            bool stoppedAtFrameStart = EverythingStopped(teamBlue, teamRed, &ball);
            if (!gameOver && !isGoalScored)
            {

                if (currentTurn == BLUE_TURN && !shotInProgress && stoppedAtFrameStart)
                {
                    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                    {
                        for (int i = 0; i < TEAM_SIZE; i++)
                        {
                            if (CheckCollisionPointCircle(mouse, teamBlue[i].position, teamBlue[i].radius))
                            {
                                dragging = true;
                                selectedPlayer = i;
                                range = mouse;
                                break;
                            }
                        }
                    }

                    if (dragging && selectedPlayer != -1)
                    {
                        range = mouse;
                        Vector2 pull = Vector2Subtract(range, teamBlue[selectedPlayer].position);
                        if (Vector2Length(pull) > MAX_PULL)
                        {
                            pull = Vector2Scale(Vector2Normalize(pull), MAX_PULL);
                            range = Vector2Add(teamBlue[selectedPlayer].position, pull);
                        }
                    }

                    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && dragging)
                    {
                        Vector2 pull = Vector2Subtract(teamBlue[selectedPlayer].position, range);
                        dragging = false;

                        if (Vector2Length(pull) > 5.0f)
                        {
                            lastShotOrigin = teamBlue[selectedPlayer].position;
                            lastShotAim = Vector2Normalize(pull);
                            lastShotPullPower = Clamp(
                                Vector2Length(pull) / MAX_PULL,
                                0.0f, 1.0f);
                            lastShotTeam = 1;
                            FeedbackBeginShot(
                                lastShotOrigin,
                                lastShotAim,
                                lastShotPullPower,
                                1);

                            float bluePowerMultiplier =
                                0.94f + teamList[playerTeamIdx].power * 0.012f;

                            teamBlue[selectedPlayer].velocity =
                                Vector2Scale(
                                    pull,
                                    SHOT_MULTIPLIER * bluePowerMultiplier);

                            shotFeedbackPending = true;
                            shotInProgress = true;
                        }
                        selectedPlayer = -1;
                    }
                }
                else if (
                    currentTurn == RED_TURN &&
                    currentMatchType == MATCH_2_PLAYER &&
                    !shotInProgress &&
                    stoppedAtFrameStart)
                {
                    if (
                        IsMouseButtonPressed(
                            MOUSE_BUTTON_LEFT))
                    {
                        for (
                            int i = 0;
                            i < TEAM_SIZE;
                            i++)
                        {
                            if (
                                CheckCollisionPointCircle(
                                    mouse,
                                    teamRed[i].position,
                                    teamRed[i].radius))
                            {
                                dragging = true;

                                selectedPlayer = i;

                                range = mouse;

                                break;
                            }
                        }
                    }

                    if (
                        dragging &&
                        selectedPlayer != -1)
                    {
                        range = mouse;

                        Vector2 pull =
                            Vector2Subtract(
                                range,
                                teamRed[selectedPlayer]
                                    .position);

                        if (
                            Vector2Length(pull) >
                            MAX_PULL)
                        {
                            pull =
                                Vector2Scale(
                                    Vector2Normalize(pull),
                                    MAX_PULL);

                            range =
                                Vector2Add(
                                    teamRed[selectedPlayer]
                                        .position,

                                    pull);
                        }
                    }

                    if (
                        IsMouseButtonReleased(
                            MOUSE_BUTTON_LEFT) &&
                        dragging)
                    {
                        Vector2 pull =
                            Vector2Subtract(
                                teamRed[selectedPlayer]
                                    .position,

                                range);

                        dragging = false;

                        if (
                            Vector2Length(pull) >
                            5.0f)
                        {
                            lastShotOrigin =
                                teamRed[selectedPlayer].position;
                            lastShotAim =
                                Vector2Normalize(pull);
                            lastShotPullPower =
                                Clamp(
                                    Vector2Length(pull) / MAX_PULL,
                                    0.0f, 1.0f);
                            lastShotTeam = 2;

                            FeedbackBeginShot(
                                lastShotOrigin,
                                lastShotAim,
                                lastShotPullPower,
                                2);

                            float redPowerMultiplier =
                                0.94f + teamList[opponentTeamIdx].power * 0.012f;

                            teamRed[selectedPlayer]
                                .velocity =
                                Vector2Scale(
                                    pull,
                                    SHOT_MULTIPLIER *
                                        redPowerMultiplier);

                            shotFeedbackPending = true;
                            shotInProgress = true;
                        }

                        selectedPlayer = -1;
                    }
                }
                else if (
                    currentTurn != BLUE_TURN)
                {
                    dragging = false;

                    selectedPlayer = -1;
                }
                if (currentMatchType == MATCH_1_PLAYER &&
                    currentTurn == RED_TURN &&
                    !shotInProgress &&
                    !aiShotTaken &&
                    stoppedAtFrameStart)
                {
                    aiDelayTimer -= dt;
                    if (aiDelayTimer <= 0.0f)
                    {
                        TakeRedAITurn(
                            teamRed,
                            ball,
                            height,
                            goalTop,
                            goalBottom,
                            currentDifficulty,
                            teamList[opponentTeamIdx].attack,
                            teamList[opponentTeamIdx].power);
                        aiShotTaken = true;
                        shotInProgress = true;
                    }
                }
            }

            if (!gameOver)
            {
                for (int i = 0; i < TEAM_SIZE; i++)
                {
                    UpdateBody(&teamBlue[i], dt, PLAYER_FRICTION, width, height, goalTop, goalBottom);
                    UpdateBody(&teamRed[i], dt, PLAYER_FRICTION, width, height, goalTop, goalBottom);
                }
                UpdateBody(&ball, dt, BALL_FRICTION, width, height, goalTop, goalBottom);

                float ballSpeed = Vector2Length(ball.velocity);
                if (ballSpeed > STOP_SPEED)
                {
                    float direction = (ball.velocity.x >= 0) ? 1.0f : -1.0f;
                    ball.rotation += direction * ballSpeed * dt * 5.0f;
                }

                for (int i = 0; i < TEAM_SIZE; i++)
                {
                    for (int j = i + 1; j < TEAM_SIZE; j++)
                    {
                        col2bodies(&teamBlue[i], &teamBlue[j], 0.82f, metalSound);
                        col2bodies(&teamRed[i], &teamRed[j], 0.82f, metalSound);
                    }
                    for (int j = 0; j < TEAM_SIZE; j++)
                    {
                        col2bodies(&teamBlue[i], &teamRed[j], 0.82f, metalSound);
                    }
                }

                for (int i = 0; i < TEAM_SIZE; i++)
                {
                    PlayerBallCol(&teamBlue[i], &ball, shotSound);
                    PlayerBallCol(&teamRed[i], &ball, shotSound);
                }

                bool isInsideGoalHeight = (ball.position.y >= goalTop) && (ball.position.y <= goalBottom);

                if (!isGoalScored)
                {
                    if (ball.position.x <= 135.0f && isInsideGoalHeight)
                    {
                        scoreRed++;
                        isGoalScored = true;
                        goalTimer = 2.5f;
                        lastGoalTeam = 2;
                        PlaySound(goalSound);
                        if (fastestGoalTime < 0.0f)
                        {
                            fastestGoalTime =
                                MATCH_DURATION -
                                matchTimer;

                            fastestGoalTeam = 2;
                        }

                        lastGoalWasPlayerShot = false;
                        if (shotFeedbackPending)
                        {
                            lastGoalWasPlayerShot = true;
                            lastShotQuality =
                                FeedbackResolveShot(
                                    true,
                                    false,
                                    ball.position,
                                    lastShotTeam);
                            shotFeedbackPending = false;
                        }

                        if (scoreRed >= 3)
                        {
                            gameOver = true;
                            winner = 2;
                        }
                    }
                    else if (ball.position.x >= (float)width - 135.0f && isInsideGoalHeight)
                    {
                        scoreBlue++;
                        isGoalScored = true;
                        goalTimer = 2.5f;
                        lastGoalTeam = 1;
                        PlaySound(goalSound);
                        if (fastestGoalTime < 0.0f)
                        {
                            fastestGoalTime =
                                MATCH_DURATION -
                                matchTimer;

                            fastestGoalTeam = 1;
                        }

                        lastGoalWasPlayerShot = false;
                        if (shotFeedbackPending)
                        {
                            lastGoalWasPlayerShot = true;
                            lastShotQuality =
                                FeedbackResolveShot(
                                    true,
                                    false,
                                    ball.position,
                                    lastShotTeam);
                            shotFeedbackPending = false;
                        }

                        if (scoreBlue >= 3)
                        {
                            gameOver = true;
                            winner = 1;
                        }
                    }
                }
                else
                {
                    goalTimer -= dt;
                    if (goalTimer <= 0.0f)
                    {
                        isGoalScored = false;
                        if (!gameOver)
                        {
                            ResetPositions(teamBlue, teamRed, &ball, (float)width, (float)height);
                            shotInProgress = false;
                            currentTurn = (lastGoalTeam == 1) ? RED_TURN : BLUE_TURN;
                            aiShotTaken = false;
                            aiDelayTimer = 1.0f;
                        }
                    }
                }

                if (shotInProgress && EverythingStopped(teamBlue, teamRed, &ball))
                {
                    if (shotFeedbackPending)
                    {
                        lastShotQuality =
                            FeedbackResolveShot(
                                false,
                                false,
                                ball.position,
                                lastShotTeam);
                        shotFeedbackPending = false;
                    }

                    shotInProgress = false;
                    if (currentTurn == BLUE_TURN)
                    {
                        currentTurn = RED_TURN;
                        aiShotTaken = false;
                        aiDelayTimer = 1.0f;
                    }
                    else
                    {
                        currentTurn = BLUE_TURN;
                        aiShotTaken = false;
                    }
                }
            }

            FeedbackUpdate(dt);

            BeginDrawing();
            ClearBackground(DARKGREEN);
            Rectangle srcRect = {0.0f, 0.0f, (float)fieldTex.width, (float)fieldTex.height};
            Rectangle destRect = {0.0f, 0.0f, (float)width, (float)height};
            DrawTexturePro(fieldTex, srcRect, destRect, (Vector2){0, 0}, 0.0f, WHITE);

            if (
                dragging &&
                selectedPlayer != -1 &&
                !isGoalScored)
            {
                Vector2 pPos;

                if (currentTurn == BLUE_TURN)
                {
                    pPos =
                        teamBlue[selectedPlayer].position;
                }
                else
                {
                    pPos =
                        teamRed[selectedPlayer].position;
                }

                float Radius =
                    Vector2Distance(
                        range,
                        pPos);

                DrawCircleV(
                    pPos,
                    Radius,
                    ColorAlpha(
                        BLACK,
                        0.1f));

                int dots = 7;

                for (
                    int i = 0;
                    i <= dots;
                    i++)
                {
                    float t =
                        (float)i /
                        dots;

                    float dotX =
                        pPos.x +
                        t *
                            (range.x - pPos.x);

                    float dotY =
                        pPos.y +
                        t *
                            (range.y - pPos.y);

                    DrawCircle(
                        (int)dotX,
                        (int)dotY,
                        3,
                        RED);
                }

                Vector2 shoot =
                    Vector2Subtract(
                        pPos,
                        range);

                shoot =
                    Vector2Normalize(shoot);

                float pull =
                    Vector2Distance(
                        pPos,
                        range);

                float arrowLength =
                    pull * 0.75f;

                Vector2 arrowTip =
                    Vector2Add(
                        pPos,
                        Vector2Scale(
                            shoot,
                            arrowLength));

                if (pull > 5.0f)
                {
                    DrawLineEx(
                        pPos,
                        arrowTip,
                        6.0f,
                        YELLOW);

                    float angle =
                        atan2f(
                            shoot.y,
                            shoot.x);

                    float headSize = 10.0f;

                    Vector2 p1 =
                        {
                            arrowTip.x -
                                headSize *
                                    cosf(angle - 0.5f),

                            arrowTip.y -
                                headSize *
                                    sinf(angle - 0.5f)};

                    Vector2 p2 =
                        {
                            arrowTip.x -
                                headSize *
                                    cosf(angle + 0.5f),

                            arrowTip.y -
                                headSize *
                                    sinf(angle + 0.5f)};

                    DrawLineEx(
                        arrowTip,
                        p1,
                        4.0f,
                        YELLOW);

                    DrawLineEx(
                        arrowTip,
                        p2,
                        4.0f,
                        YELLOW);
                }
            }

            for (int i = 0; i < TEAM_SIZE; i++)
            {
                Draw3DPlayer(teamBlue[i]);
                Draw3DPlayer(teamRed[i]);
            }
            DrawCircleV(ball.position, ball.radius, WHITE);

            Rectangle ballSource = {0.0f, 0.0f, (float)ball.texture.width, (float)ball.texture.height};
            Rectangle ballDest = {ball.position.x, ball.position.y, ball.radius * 2, ball.radius * 2};
            Vector2 ballOrigin = {ball.radius, ball.radius};
            DrawTexturePro(ball.texture, ballSource, ballDest, ballOrigin, ball.rotation, WHITE);

            
            Team t1 = teamList[playerTeamIdx];
            Team t2 = teamList[opponentTeamIdx];

            int boardY = 15;
            int boardHeight = 40;
            int centerWidth = 100;
            int sideWidth = 140;

            int centerX = width / 2;
            int leftBoxX = centerX - (centerWidth / 2) - sideWidth;
            int rightBoxX = centerX + (centerWidth / 2);
            int centerBoxX = centerX - (centerWidth / 2);

            Color bgRed = (Color){175, 20, 30, 255};
            Color bgBlue = (Color){15, 25, 55, 255};
            Color gold = (Color){210, 180, 100, 255};

            DrawRectangle(leftBoxX, boardY, sideWidth, boardHeight, bgBlue);
            DrawRectangle(rightBoxX, boardY, sideWidth, boardHeight, bgRed);
            DrawRectangle(centerBoxX, boardY, centerWidth, boardHeight, DARKGRAY);

            Rectangle fullBoard = {(float)leftBoxX, (float)boardY, (float)(sideWidth * 2 + centerWidth), (float)boardHeight};
            DrawRectangleLinesEx(fullBoard, 2.0f, gold);
            DrawLineEx((Vector2){(float)centerBoxX, (float)boardY}, (Vector2){(float)centerBoxX, (float)(boardY + boardHeight)}, 2.0f, gold);
            DrawLineEx((Vector2){(float)rightBoxX, (float)boardY}, (Vector2){(float)rightBoxX, (float)(boardY + boardHeight)}, 2.0f, gold);

            int fontSize = 28;
            DrawText(t1.code, leftBoxX + 60, boardY + 6, fontSize, WHITE);
            DrawText(t2.code, rightBoxX + 15, boardY + 6, fontSize, WHITE);

            char scoreText[10];
            snprintf(scoreText, sizeof(scoreText), "%d  -  %d", scoreBlue, scoreRed);
            int scoreWidth = MeasureText(scoreText, fontSize);
            DrawText(scoreText, centerX - (scoreWidth / 2), boardY + 6, fontSize, WHITE);

            if (t1.flag.id > 0)
            {
                Rectangle flag1Src = {0.0f, 0.0f, (float)t1.flag.width, (float)t1.flag.height};
                Rectangle flag1Dest = {(float)(leftBoxX + 8), (float)(boardY + 6), 40.0f, 28.0f};
                DrawTexturePro(t1.flag, flag1Src, flag1Dest, (Vector2){0, 0}, 0.0f, WHITE);
                DrawRectangleLines(leftBoxX + 8, boardY + 6, 40, 28, gold);
            }

            if (t2.flag.id > 0)
            {
                Rectangle flag2Src = {0.0f, 0.0f, (float)t2.flag.width, (float)t2.flag.height};
                Rectangle flag2Dest = {(float)(rightBoxX + sideWidth - 48), (float)(boardY + 6), 40.0f, 28.0f};
                DrawTexturePro(t2.flag, flag2Src, flag2Dest, (Vector2){0, 0}, 0.0f, WHITE);
                DrawRectangleLines(rightBoxX + sideWidth - 48, boardY + 6, 40, 28, gold);
            }

            int mins = (int)matchTimer / 60;
            int secs = (int)matchTimer % 60;
            char timerText[10];
            snprintf(timerText, sizeof(timerText), "%02d:%02d", mins, secs);

            DrawRectangle(centerBoxX, boardY + boardHeight, centerWidth, 22, bgBlue);
            DrawRectangleLinesEx((Rectangle){(float)centerBoxX, (float)(boardY + boardHeight), (float)centerWidth, 22.0f}, 2.0f, gold);
            int timerWidth = MeasureText(timerText, 16);
            DrawText(timerText, centerX - (timerWidth / 2), boardY + boardHeight + 3, 16, YELLOW);

            if (isGoalScored && !gameOver)
            {
                float pulse =
                    (sinf((float)GetTime() * 8.0f) + 1.0f) * 0.5f;
                float alpha =
                    0.82f + pulse * 0.12f;

                DrawRectangle(
                    0, 0, width, height,
                    Fade(BLACK, 0.28f));

                int boxW = 650;
                int boxH = 190;
                int boxX = centerX - boxW / 2;
                int boxY = height / 2 - boxH / 2;

                DrawRectangleRounded(
                    (Rectangle){
                        boxX + 6, boxY + 8,
                        boxW, boxH},
                    0.06f, 12,
                    Fade(BLACK, 0.65f));

                Color teamColor =
                    (lastGoalTeam == 1)
                        ? t1.primaryColor
                        : t2.primaryColor;

                DrawRectangleRounded(
                    (Rectangle){
                        boxX, boxY,
                        boxW, boxH},
                    0.06f, 12,
                    Fade((Color){16, 22, 30, 255}, 0.96f));

                DrawRectangleLinesEx(
                    (Rectangle){
                        boxX, boxY,
                        boxW, boxH},
                    4.0f,
                    Fade(teamColor, alpha));

                const char *goalTitle = "GOAL!";
                int titleSize = 54;
                DrawText(
                    goalTitle,
                    centerX - MeasureText(goalTitle, titleSize) / 2,
                    boxY + 20,
                    titleSize,
                    Fade(GOLD, alpha));

                const char *teamText =
                    lastGoalTeam == 1 ? t1.name : t2.name;

                DrawText(
                    teamText,
                    centerX - MeasureText(teamText, 24) / 2,
                    boxY + 82,
                    24,
                    WHITE);

                if (lastGoalWasPlayerShot)
                {
                    const char *quality =
                        FeedbackQualityText(lastShotQuality);

                    DrawText(
                        quality,
                        centerX - MeasureText(quality, 28) / 2,
                        boxY + 116,
                        28,
                        lastShotQuality == SHOT_PERFECT
                            ? GOLD
                        : lastShotQuality == SHOT_GREAT
                            ? SKYBLUE
                        : lastShotQuality == SHOT_GOOD
                            ? GREEN
                            : ORANGE);
                }

                DrawText(
                    "RESETTING PLAY...",
                    centerX - MeasureText("RESETTING PLAY...", 16) / 2,
                    boxY + 157,
                    16,
                    LIGHTGRAY);
            }

            if (gameOver)
            {
                if (!leaderboardSaved)
                {
                    UpdateLeaderboardAfterMatch(
                        t1.name,
                        t2.name,
                        scoreBlue,
                        scoreRed,
                        fastestGoalTime,
                        fastestGoalTeam,
                        currentMatchType);

                    leaderboardSaved = true;
                }

                DrawRectangle(
                    0, 0, width, height,
                    ColorAlpha(BLACK, 0.82f));

                int panelW = 760;
                int panelH = 480;
                int panelX = centerX - panelW / 2;
                int panelY = height / 2 - panelH / 2;

                DrawRectangleRounded(
                    (Rectangle){
                        panelX + 6, panelY + 8,
                        panelW, panelH},
                    0.05f, 12,
                    Fade(BLACK, 0.55f));

                DrawRectangleRounded(
                    (Rectangle){
                        panelX, panelY,
                        panelW, panelH},
                    0.05f, 12,
                    (Color){17, 24, 34, 252});

                DrawRectangleLinesEx(
                    (Rectangle){
                        panelX, panelY,
                        panelW, panelH},
                    3.0f,
                    GOLD);

                const char *fullTime = "FULL TIME";
                DrawText(
                    fullTime,
                    centerX - MeasureText(fullTime, 34) / 2,
                    panelY + 28,
                    34,
                    GOLD);

                const char *resultText =
                    winner == 1 ? "YOU WIN!" : winner == 2 ? "MATCH LOST"
                                                           : "MATCH DRAW";

                Color resultColor =
                    winner == 1 ? GREEN : winner == 2 ? RED
                                                      : YELLOW;

                DrawText(
                    resultText,
                    centerX - MeasureText(resultText, 42) / 2,
                    panelY + 72,
                    42,
                    resultColor);

                DrawText(
                    t1.code,
                    panelX + 110,
                    panelY + 145,
                    30,
                    WHITE);

                DrawText(
                    TextFormat("%d", scoreBlue),
                    panelX + 230,
                    panelY + 135,
                    54,
                    t1.primaryColor);

                DrawText(
                    "-",
                    centerX - MeasureText("-", 36) / 2,
                    panelY + 147,
                    36,
                    LIGHTGRAY);

                DrawText(
                    TextFormat("%d", scoreRed),
                    panelX + panelW - 280,
                    panelY + 135,
                    54,
                    t2.primaryColor);

                DrawText(
                    t2.code,
                    panelX + panelW - 170,
                    panelY + 145,
                    30,
                    WHITE);

                ShotStats shotStats = FeedbackGetStats();

                DrawText(
                    TextFormat("SHOTS  %d", shotStats.shots),
                    panelX + 70,
                    panelY + 235,
                    20,
                    LIGHTGRAY);

                DrawText(
                    TextFormat("PERFECT  %d", shotStats.perfect),
                    panelX + 250,
                    panelY + 235,
                    20,
                    GOLD);

                DrawText(
                    TextFormat("GREAT  %d", shotStats.great),
                    panelX + 445,
                    panelY + 235,
                    20,
                    SKYBLUE);

                DrawText(
                    TextFormat("GOOD  %d", shotStats.good),
                    panelX + 70,
                    panelY + 275,
                    20,
                    GREEN);

                DrawText(
                    TextFormat("BAD  %d", shotStats.bad),
                    panelX + 250,
                    panelY + 275,
                    20,
                    ORANGE);

                const char *continueText =
                    currentMode == MODE_TOURNAMENT
                        ? "ENTER / SPACE  •  CONTINUE TOURNAMENT"
                        : "ENTER / SPACE  •  MAIN MENU";

                DrawRectangleRounded(
                    (Rectangle){
                        centerX - 270,
                        panelY + 340,
                        540, 58},
                    0.18f, 10,
                    (Color){30, 91, 63, 255});

                DrawRectangleLinesEx(
                    (Rectangle){
                        centerX - 270,
                        panelY + 340,
                        540, 58},
                    2.0f,
                    GOLD);

                DrawText(
                    continueText,
                    centerX -
                        MeasureText(continueText, 17) / 2,
                    panelY + 360,
                    17,
                    WHITE);
            }

            FeedbackDraw(width, height);
            EndDrawing();
        }
    }

    UnloadMusicStream(crowdMusic);
    UnloadSound(goalSound);
    UnloadSound(metalSound);
    UnloadSound(shotSound);
    UnloadSound(rewardSound);

    FeedbackUnload();

    UnloadTexture(fieldTex);
    UnloadTexture(ballTex);

    UnloadTeamAssets();
    UnloadMenuAssets();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}