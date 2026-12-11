#include "feedback.h"
#include <math.h>
#include "raymath.h"

static Sound feedbackShotSound = {0};
static Sound feedbackGoalSound = {0};
static Sound feedbackRewardSound = {0};

static ShotStats stats = {0};

static Vector2 shotStart = {0};
static Vector2 shotAim = {0};
static float shotPower = 0.0f;
static int shotTeam = 0;

static bool feedbackActive = false;
static ShotQuality activeQuality = SHOT_BAD;
static float feedbackTimer = 0.0f;
static float feedbackScale = 1.0f;

static bool activeGoal = false;
static int activeGoalTeam = 0;
static const char *activeGoalName = "";

static float shakeTimer = 0.0f;
static float shakeStrength = 0.0f;


/* ---------------------------------------------------------
   Utility
   --------------------------------------------------------- */

static float Clamp01(float v)
{
    if (v < 0.0f)
        return 0.0f;

    if (v > 1.0f)
        return 1.0f;

    return v;
}


/* ---------------------------------------------------------
   Initialization
   --------------------------------------------------------- */

void FeedbackInit(
    Sound shotSound,
    Sound goalSound,
    Sound rewardSound)
{
    feedbackShotSound = shotSound;
    feedbackGoalSound = goalSound;
    feedbackRewardSound = rewardSound;

    stats = (ShotStats){0};
}


/* ---------------------------------------------------------
   Cleanup
   --------------------------------------------------------- */

void FeedbackUnload(void)
{
    /*
       Sounds are owned and unloaded by the main game/audio
       system, so nothing is unloaded here.
    */
}


/* ---------------------------------------------------------
   Reset match statistics
   --------------------------------------------------------- */

void FeedbackResetMatch(void)
{
    stats = (ShotStats){0};

    feedbackActive = false;
    activeGoal = false;

    feedbackTimer = 0.0f;
    feedbackScale = 1.0f;

    shakeTimer = 0.0f;
    shakeStrength = 0.0f;
}


/* ---------------------------------------------------------
   Begin tracking a shot
   --------------------------------------------------------- */

void FeedbackBeginShot(
    Vector2 shooterPosition,
    Vector2 aimDirection,
    float pullPower,
    int shooterTeam)
{
    shotStart = shooterPosition;

    if (Vector2Length(aimDirection) > 0.001f)
        shotAim = Vector2Normalize(aimDirection);
    else
        shotAim = (Vector2){0.0f, 0.0f};

    shotPower = Clamp01(pullPower);
    shotTeam = shooterTeam;

    /*
       The actual shooting sound remains controlled by the
       original gameplay system.

       This function only stores information about the shot.
    */
    (void)feedbackShotSound;
}


/* ---------------------------------------------------------
   Shot quality text
   --------------------------------------------------------- */

const char *FeedbackQualityText(ShotQuality quality)
{
    switch (quality)
    {
        case SHOT_PERFECT:
            return "PERFECT SHOT!";

        case SHOT_GREAT:
            return "GREAT SHOT!";

        case SHOT_GOOD:
            return "GOOD SHOT";

        default:
            return "BAD SHOT";
    }
}


/* ---------------------------------------------------------
   Resolve shot quality

   IMPORTANT:
   No score is displayed to the player.

   The calculated value is ONLY used internally to decide
   whether the shot is BAD / GOOD / GREAT / PERFECT.
   --------------------------------------------------------- */

ShotQuality FeedbackResolveShot(
    bool wasGoal,
    bool hitPost,
    Vector2 ballPosition,
    int shooterTeam)
{
    Vector2 target;

    /*
       Existing goal positions are used only for evaluating
       shot accuracy. This does NOT modify the shooting physics.
    */

    if (shooterTeam == 1)
    {
        target = (Vector2){
            (float)GetScreenWidth() - 145.0f,
            GetScreenHeight() / 2.0f
        };
    }
    else
    {
        target = (Vector2){
            145.0f,
            GetScreenHeight() / 2.0f
        };
    }

    Vector2 toGoal =
        Vector2Subtract(target, shotStart);

    float accuracy = 0.0f;

    if (Vector2Length(toGoal) > 0.001f &&
        Vector2Length(shotAim) > 0.001f)
    {
        toGoal = Vector2Normalize(toGoal);

        accuracy =
            Vector2DotProduct(shotAim, toGoal);

        accuracy =
            Clamp01(accuracy);
    }

    float distance =
        Vector2Distance(shotStart, target);

    float travel =
        Vector2Distance(shotStart, ballPosition);

    float distanceScore =
        Clamp01(travel / (distance + 1.0f));


    /*
       Internal quality calculation.

       This is NOT a player score.

       It is simply a normalized value used to determine
       the quality label.
    */

    float qualityValue =
        shotPower * 0.38f +
        accuracy * 0.44f +
        distanceScore * 0.08f +
        (wasGoal ? 0.10f : 0.0f);

    if (hitPost)
        qualityValue += 0.04f;

    qualityValue = Clamp01(qualityValue);


    ShotQuality quality;

    if (qualityValue >= 0.86f)
    {
        quality = SHOT_PERFECT;
    }
    else if (qualityValue >= 0.68f)
    {
        quality = SHOT_GREAT;
    }
    else if (qualityValue >= 0.48f)
    {
        quality = SHOT_GOOD;
    }
    else
    {
        quality = SHOT_BAD;
    }


    /* -----------------------------------------------------
       Match statistics

       These are kept internally and can be shown on the
       final result screen.
       ----------------------------------------------------- */

    stats.shots++;

    if (quality == SHOT_PERFECT)
        stats.perfect++;
    else if (quality == SHOT_GREAT)
        stats.great++;
    else if (quality == SHOT_GOOD)
        stats.good++;
    else
        stats.bad++;


    /* -----------------------------------------------------
       Activate feedback
       ----------------------------------------------------- */

    activeQuality = quality;

    /*
       Only show feedback for the player/team that fired
       the shot.
    */
    feedbackActive =
        (shooterTeam == shotTeam);

    /*
       Slightly longer feedback for goals.
    */
    feedbackTimer =
        wasGoal ? 1.8f : 1.15f;


    /*
       Text starts large and smoothly shrinks.
    */
    if (quality == SHOT_PERFECT)
    {
        feedbackScale = 1.55f;
    }
    else if (quality == SHOT_GREAT)
    {
        feedbackScale = 1.40f;
    }
    else
    {
        feedbackScale = 1.25f;
    }


    /* -----------------------------------------------------
       Goal effects
       ----------------------------------------------------- */

    if (wasGoal)
    {
        activeGoal = true;

        if (quality == SHOT_PERFECT)
        {
            shakeTimer = 0.22f;
            shakeStrength = 10.0f;

            if (feedbackRewardSound.frameCount > 0)
                PlaySound(feedbackRewardSound);
        }
        else
        {
            shakeTimer = 0.12f;
            shakeStrength = 5.0f;
        }

        /*
           Goal sound can still be controlled by the original
           gameplay/audio system.
        */
        (void)feedbackGoalSound;
    }

    return quality;
}


/* ---------------------------------------------------------
   Goal celebration
   --------------------------------------------------------- */

void FeedbackTriggerGoalCelebration(
    int scoringTeam,
    const char *teamName)
{
    activeGoalTeam = scoringTeam;

    activeGoalName =
        teamName ? teamName : "";

    activeGoal = true;

    shakeTimer = 0.18f;
    shakeStrength = 7.0f;
}


/* ---------------------------------------------------------
   Update feedback animations
   --------------------------------------------------------- */

void FeedbackUpdate(float dt)
{
    if (feedbackTimer > 0.0f)
    {
        feedbackTimer -= dt;
    }
    else
    {
        feedbackActive = false;
    }


    /*
       Smooth text scale-down.
    */
    if (feedbackScale > 1.0f)
    {
        feedbackScale -= dt * 1.5f;

        if (feedbackScale < 1.0f)
            feedbackScale = 1.0f;
    }


    /*
       Camera shake timer.
    */
    if (shakeTimer > 0.0f)
    {
        shakeTimer -= dt;
    }
    else
    {
        shakeStrength = 0.0f;
    }


    /*
       End goal celebration after feedback finishes.
    */
    if (activeGoal && feedbackTimer <= 0.0f)
    {
        activeGoal = false;
    }
}


/* ---------------------------------------------------------
   Camera shake
   --------------------------------------------------------- */

float FeedbackGetShake(void)
{
    if (shakeTimer <= 0.0f)
        return 0.0f;

    return sinf(
        (float)GetTime() * 85.0f
    ) * shakeStrength;
}


/* ---------------------------------------------------------
   Statistics
   --------------------------------------------------------- */

ShotStats FeedbackGetStats(void)
{
    return stats;
}


/* ---------------------------------------------------------
   Current shot quality
   --------------------------------------------------------- */

ShotQuality FeedbackGetActiveQuality(void)
{
    return activeQuality;
}


/* ---------------------------------------------------------
   Draw shot feedback
   --------------------------------------------------------- */

void FeedbackDraw(int width, int height)
{
    if (!feedbackActive)
        return;


    /*
       ONLY the quality text is displayed.

       There is NO:
       +100
       +75
       +50
       score popup
       numerical reward
    */

    const char *text =
        FeedbackQualityText(activeQuality);


    int fontSize =
        (int)(34.0f * feedbackScale);


    if (fontSize < 28)
        fontSize = 28;

    if (fontSize > 56)
        fontSize = 56;


    /*
       Fade out during the last 0.25 seconds.
    */

    float alpha;

    if (feedbackTimer < 0.25f)
    {
        alpha =
            Clamp01(feedbackTimer / 0.25f);
    }
    else
    {
        alpha = 1.0f;
    }


    /*
       Different visual color for each quality.
    */

    Color color;

    if (activeQuality == SHOT_PERFECT)
    {
        color = GOLD;
    }
    else if (activeQuality == SHOT_GREAT)
    {
        color = SKYBLUE;
    }
    else if (activeQuality == SHOT_GOOD)
    {
        color = GREEN;
    }
    else
    {
        color = ORANGE;
    }


    color.a =
        (unsigned char)(255.0f * alpha);


    /*
       Center the feedback text.
    */

    int textWidth =
        MeasureText(text, fontSize);


    int x =
        width / 2 - textWidth / 2;


    int y;

    if (activeGoal)
    {
        y = height / 2 - 115;
    }
    else
    {
        y = 120;
    }


    /*
       Small shadow for a more polished game UI.
    */

    DrawText(
        text,
        x + 3,
        y + 3,
        fontSize,
        Fade(BLACK, alpha * 0.45f)
    );


    /*
       Main quality text.
    */

    DrawText(
        text,
        x,
        y,
        fontSize,
        color
    );
}


/* ---------------------------------------------------------
   Goal celebration state
   --------------------------------------------------------- */

bool FeedbackHasActiveGoalCelebration(void)
{
    return activeGoal;
}