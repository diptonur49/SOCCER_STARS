#ifndef FEEDBACK_H
#define FEEDBACK_H

#include "raylib.h"

typedef enum ShotQuality
{
    SHOT_BAD,
    SHOT_GOOD,
    SHOT_GREAT,
    SHOT_PERFECT
} ShotQuality;

typedef struct ShotStats
{
    int shots;
    int bad;
    int good;
    int great;
    int perfect;
} ShotStats;

void FeedbackInit(Sound shotSound, Sound goalSound, Sound rewardSound);
void FeedbackUnload(void);
void FeedbackResetMatch(void);

void FeedbackBeginShot(
    Vector2 shooterPosition,
    Vector2 aimDirection,
    float pullPower,
    int shooterTeam);

ShotQuality FeedbackResolveShot(
    bool wasGoal,
    bool hitPost,
    Vector2 ballPosition,
    int shooterTeam);

void FeedbackUpdate(float dt);
void FeedbackDraw(int width, int height);

ShotStats FeedbackGetStats(void);
ShotQuality FeedbackGetActiveQuality(void);
const char *FeedbackQualityText(ShotQuality quality);

bool FeedbackHasActiveGoalCelebration(void);
void FeedbackTriggerGoalCelebration(int scoringTeam, const char *teamName);

float FeedbackGetShake(void);

#endif
