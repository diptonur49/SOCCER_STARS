#include "menu.h"
#include "raylib.h"
#include <math.h>

/* =========================================================
   TEXTURES
   ========================================================= */

static Texture2D splashBackground;
static Texture2D menuBackground;


/* =========================================================
   MAIN MENU BUTTONS
   ========================================================= */

static Rectangle quickMatchButton;
static Rectangle tournamentButton;
static Rectangle instructionButton;
static Rectangle leaderboardButton;
static Rectangle musicButton;
static Rectangle creditsButton;
static Rectangle exitButton;


/* =========================================================
   QUICK MATCH BUTTONS
   ========================================================= */

static Rectangle onePlayerButton;
static Rectangle twoPlayerButton;


/* =========================================================
   DIFFICULTY BUTTONS
   ========================================================= */

static Rectangle easyButton;
static Rectangle normalButton;
static Rectangle hardButton;


/* =========================================================
   MUSIC
   ========================================================= */

static Music menuMusic;
static Music bgMusic;

static bool menuMusicEnabled = true;


/* =========================================================
   CREDITS
   ========================================================= */

static bool creditsScreen = false;


/* =========================================================
   BUTTON HELPER
   ========================================================= */

static bool DrawFancyButton(
    Rectangle button,
    const char *text,
    Color normalColor,
    Color hoverColor,
    Color accentColor,
    int fontSize)
{
    Vector2 mouse = GetMousePosition();

    bool hover =
        CheckCollisionPointRec(mouse, button);

    bool pressed =
        hover &&
        IsMouseButtonDown(MOUSE_BUTTON_LEFT);


    /* -----------------------------------------------------
       Shadow
       ----------------------------------------------------- */

    Rectangle shadow =
    {
        button.x + 6,
        button.y + 7,
        button.width,
        button.height
    };

    DrawRectangleRounded(
        shadow,
        0.22f,
        12,
        Fade(BLACK, 0.55f)
    );


    /* -----------------------------------------------------
       Hover glow
       ----------------------------------------------------- */

    if (hover)
    {
        Rectangle glow =
        {
            button.x - 5,
            button.y - 5,
            button.width + 10,
            button.height + 10
        };

        DrawRectangleRounded(
            glow,
            0.22f,
            12,
            Fade(hoverColor, 0.22f)
        );
    }


    /* -----------------------------------------------------
       Pressed effect
       ----------------------------------------------------- */

    Rectangle body = button;

    if (pressed)
    {
        body.y += 3;
    }


    /* -----------------------------------------------------
       Main button
       ----------------------------------------------------- */

    DrawRectangleRounded(
        body,
        0.22f,
        12,
        hover ? hoverColor : normalColor
    );


    /* -----------------------------------------------------
       Top glossy highlight
       ----------------------------------------------------- */

    Rectangle highlight =
    {
        body.x + 4,
        body.y + 4,
        body.width - 8,
        body.height * 0.30f
    };

    DrawRectangleRounded(
        highlight,
        0.25f,
        8,
        Fade(WHITE, hover ? 0.22f : 0.12f)
    );


    /* -----------------------------------------------------
       Accent strip on left
       ----------------------------------------------------- */

    Rectangle strip =
    {
        body.x,
        body.y + 7,
        6,
        body.height - 14
    };

    DrawRectangleRounded(
        strip,
        0.5f,
        6,
        accentColor
    );


    /* -----------------------------------------------------
       Border
       ----------------------------------------------------- */

    DrawRectangleLinesEx(
        body,
        hover ? 3.0f : 2.0f,
        hover ? WHITE : Fade(WHITE, 0.45f)
    );


    /* -----------------------------------------------------
       Text
       ----------------------------------------------------- */

    int textWidth =
        MeasureText(text, fontSize);

    int textX =
        (int)(
            body.x +
            body.width / 2.0f -
            textWidth / 2.0f
        );

    int textY =
        (int)(
            body.y +
            body.height / 2.0f -
            fontSize / 2.0f
        );


    /* Text shadow */

    DrawText(
        text,
        textX + 2,
        textY + 3,
        fontSize,
        Fade(BLACK, 0.60f)
    );


    /* Main text */

    DrawText(
        text,
        textX,
        textY,
        fontSize,
        WHITE
    );


    return hover &&
           IsMouseButtonPressed(
               MOUSE_BUTTON_LEFT
           );
}


/* =========================================================
   BACKGROUND DRAW HELPER
   ========================================================= */

static void DrawMenuBackground(
    int width,
    int height,
    float darkness)
{
    DrawTexturePro(
        menuBackground,
        (Rectangle){
            0,
            0,
            (float)menuBackground.width,
            (float)menuBackground.height
        },
        (Rectangle){
            0,
            0,
            (float)width,
            (float)height
        },
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    DrawRectangle(
        0,
        0,
        width,
        height,
        Fade(BLACK, darkness)
    );
}


/* =========================================================
   MAIN MENU BUTTON POSITIONS
   ========================================================= */

static void UpdateMainMenuButtonPositions(
    int width,
    int height)
{
    /*
       Responsive sizing.

       On smaller screens the buttons become slightly
       smaller so that all seven buttons remain visible.
    */

    int buttonWidth =
        height < 700 ? 300 : 380;

    int buttonHeight =
        height < 700 ? 47 : 54;

    int gap =
        height < 700 ? 6 : 8;

    int totalHeight =
        buttonHeight * 7 +
        gap * 6;

    int startY =
        height / 2 -
        totalHeight / 2 +
        28;

    int x =
        width / 2 -
        buttonWidth / 2;


    quickMatchButton =
        (Rectangle){
            x,
            startY,
            buttonWidth,
            buttonHeight
        };


    tournamentButton =
        (Rectangle){
            x,
            startY +
                (buttonHeight + gap),
            buttonWidth,
            buttonHeight
        };


    instructionButton =
        (Rectangle){
            x,
            startY +
                2 * (buttonHeight + gap),
            buttonWidth,
            buttonHeight
        };


    leaderboardButton =
        (Rectangle){
            x,
            startY +
                3 * (buttonHeight + gap),
            buttonWidth,
            buttonHeight
        };


    musicButton =
        (Rectangle){
            x,
            startY +
                4 * (buttonHeight + gap),
            buttonWidth,
            buttonHeight
        };


    creditsButton =
        (Rectangle){
            x,
            startY +
                5 * (buttonHeight + gap),
            buttonWidth,
            buttonHeight
        };


    exitButton =
        (Rectangle){
            x,
            startY +
                6 * (buttonHeight + gap),
            buttonWidth,
            buttonHeight
        };
}


/* =========================================================
   QUICK MATCH BUTTON POSITIONS
   ========================================================= */

static void UpdateQuickMatchButtonPositions(
    int width,
    int height)
{
    int buttonWidth =
        height < 700 ? 300 : 360;

    int buttonHeight =
        height < 700 ? 58 : 66;

    int gap =
        height < 700 ? 18 : 24;

    int x =
        width / 2 -
        buttonWidth / 2;

    int startY =
        height / 2 -
        buttonHeight -
        gap / 2 +
        10;


    onePlayerButton =
        (Rectangle){
            x,
            startY,
            buttonWidth,
            buttonHeight
        };


    twoPlayerButton =
        (Rectangle){
            x,
            startY +
                buttonHeight +
                gap,
            buttonWidth,
            buttonHeight
        };
}


/* =========================================================
   DIFFICULTY BUTTON POSITIONS
   ========================================================= */

static void UpdateDifficultyButtonPositions(
    int width,
    int height)
{
    int buttonWidth =
        height < 700 ? 300 : 360;

    int buttonHeight =
        height < 700 ? 54 : 62;

    int gap =
        height < 700 ? 15 : 20;

    int x =
        width / 2 -
        buttonWidth / 2;

    int totalHeight =
        buttonHeight * 3 +
        gap * 2;

    int startY =
        height / 2 -
        totalHeight / 2 +
        15;


    easyButton =
        (Rectangle){
            x,
            startY,
            buttonWidth,
            buttonHeight
        };


    normalButton =
        (Rectangle){
            x,
            startY +
                buttonHeight +
                gap,
            buttonWidth,
            buttonHeight
        };


    hardButton =
        (Rectangle){
            x,
            startY +
                2 * (buttonHeight + gap),
            buttonWidth,
            buttonHeight
        };
}


/* =========================================================
   LOAD MENU ASSETS
   ========================================================= */

void LoadMenuAssets(void)
{
    splashBackground =
        LoadTexture(
            "assets/sprites/splash.png"
        );

    menuBackground =
        LoadTexture(
            "assets/sprites/menu.png"
        );


    menuMusic =
        LoadMusicStream(
            "assets/audio/music_menu.mp3"
        );

    menuMusic.looping = true;

    SetMusicVolume(
        menuMusic,
        0.4f
    );


    bgMusic =
        LoadMusicStream(
            "assets/audio/background.mp3"
        );

    bgMusic.looping = true;

    SetMusicVolume(
        bgMusic,
        0.4f
    );


    PlayMusicStream(
        menuMusic
    );
}


/* =========================================================
   UNLOAD MENU ASSETS
   ========================================================= */

void UnloadMenuAssets(void)
{
    UnloadMusicStream(
        menuMusic
    );

    UnloadMusicStream(
        bgMusic
    );


    UnloadTexture(
        splashBackground
    );

    UnloadTexture(
        menuBackground
    );
}


/* =========================================================
   MUSIC
   ========================================================= */

bool IsMenuMusicEnabled(void)
{
    return menuMusicEnabled;
}


void ToggleMenuMusic(void)
{
    menuMusicEnabled =
        !menuMusicEnabled;


    if (menuMusicEnabled)
    {
        SetMusicVolume(
            menuMusic,
            0.4f
        );

        SetMusicVolume(
            bgMusic,
            0.4f
        );
    }
    else
    {
        SetMusicVolume(
            menuMusic,
            0.0f
        );

        SetMusicVolume(
            bgMusic,
            0.0f
        );
    }
}


void UpdateMenuMusic(void)
{
    UpdateMusicStream(
        menuMusic
    );

    UpdateMusicStream(
        bgMusic
    );
}


/* =========================================================
   SPLASH UPDATE
   ========================================================= */

void UpdateSplash(
    GameState *state)
{
    if (
        GetKeyPressed() != 0 ||
        IsMouseButtonPressed(
            MOUSE_BUTTON_LEFT
        )
    )
    {
        StopMusicStream(
            menuMusic
        );

        PlayMusicStream(
            bgMusic
        );

        *state = MENU;
    }
}


/* =========================================================
   SPLASH DRAW
   ========================================================= */

void DrawSplash(
    int width,
    int height)
{
    DrawTexturePro(
        splashBackground,
        (Rectangle){
            0,
            0,
            (float)splashBackground.width,
            (float)splashBackground.height
        },
        (Rectangle){
            0,
            0,
            (float)width,
            (float)height
        },
        (Vector2){0, 0},
        0.0f,
        WHITE
    );


    DrawRectangle(
        0,
        0,
        width,
        height,
        Fade(
            BLACK,
            0.25f
        )
    );


    float alpha =
        (sinf(
            GetTime() * 4.0f
        ) + 1.0f) / 2.0f;


    const char *message =
        "PRESS ANY KEY TO CONTINUE";


    DrawText(
        message,
        width / 2 -
            MeasureText(
                message,
                40
            ) / 2,
        height - 150,
        40,
        Fade(
            WHITE,
            alpha
        )
    );
}


/* =========================================================
   MAIN MENU UPDATE
   ========================================================= */

void UpdateMenu(
    GameState *state,
    GameMode *mode)
{
    int width =
        GetScreenWidth();

    int height =
        GetScreenHeight();


    /* -----------------------------------------------------
       Credits screen
       ----------------------------------------------------- */

    if (creditsScreen)
    {
        if (
            IsKeyPressed(
                KEY_ESCAPE
            )
        )
        {
            creditsScreen = false;
        }

        return;
    }


    /* -----------------------------------------------------
       Button positions
       ----------------------------------------------------- */

    UpdateMainMenuButtonPositions(
        width,
        height
    );


    /* -----------------------------------------------------
       Mouse
       ----------------------------------------------------- */

    if (
        !IsMouseButtonPressed(
            MOUSE_BUTTON_LEFT
        )
    )
    {
        return;
    }


    Vector2 mouse =
        GetMousePosition();


    /* -----------------------------------------------------
       Quick Match
       ----------------------------------------------------- */

    if (
        CheckCollisionPointRec(
            mouse,
            quickMatchButton
        )
    )
    {
        *mode =
            MODE_QUICK;

        *state =
            QUICK_MATCH_MODE;

        return;
    }


    /* -----------------------------------------------------
       Tournament
       ----------------------------------------------------- */

    if (
        CheckCollisionPointRec(
            mouse,
            tournamentButton
        )
    )
    {
        *mode =
            MODE_TOURNAMENT;

        *state =
            TEAM_SELECT;

        return;
    }


    /* -----------------------------------------------------
       Instructions
       ----------------------------------------------------- */

    if (
        CheckCollisionPointRec(
            mouse,
            instructionButton
        )
    )
    {
        *state =
            INSTRUCTIONS;

        return;
    }


    /* -----------------------------------------------------
       Leaderboard
       ----------------------------------------------------- */

    if (
        CheckCollisionPointRec(
            mouse,
            leaderboardButton
        )
    )
    {
        *state =
            LEADERBOARD;

        return;
    }


    /* -----------------------------------------------------
       Music
       ----------------------------------------------------- */

    if (
        CheckCollisionPointRec(
            mouse,
            musicButton
        )
    )
    {
        ToggleMenuMusic();

        return;
    }


    /* -----------------------------------------------------
       Credits
       ----------------------------------------------------- */

    if (
        CheckCollisionPointRec(
            mouse,
            creditsButton
        )
    )
    {
        creditsScreen = true;

        return;
    }


    /* -----------------------------------------------------
       Exit
       ----------------------------------------------------- */

    if (
        CheckCollisionPointRec(
            mouse,
            exitButton
        )
    )
    {
        StopMusicStream(
            bgMusic
        );

        *state =
            EXIT;
    }
}


/* =========================================================
   MAIN MENU DRAW
   ========================================================= */

void DrawMenu(
    int width,
    int height)
{
    /* -----------------------------------------------------
       Credits screen
       ----------------------------------------------------- */

    if (creditsScreen)
    {
        DrawMenuBackground(
            width,
            height,
            0.75f
        );


        DrawText(
            "CREDITS",
            width / 2 -
                MeasureText(
                    "CREDITS",
                    55
                ) / 2,
            55,
            55,
            GOLD
        );


        DrawText(
            "GAME CREATED BY",
            width / 2 -
                MeasureText(
                    "GAME CREATED BY",
                    25
                ) / 2,
            145,
            25,
            WHITE
        );


        DrawText(
            "Ruhmin & Dip",
            width / 2 -
                MeasureText(
                    "Ruhmin & Dip",
                    34
                ) / 2,
            185,
            34,
            GOLD
        );


        DrawText(
            "ASSET CREDITS",
            width / 2 -
                MeasureText(
                    "ASSET CREDITS",
                    35
                ) / 2,
            260,
            35,
            GOLD
        );


        DrawText(
            "Round/Circular Country Flags - PNGTree",
            250,
            325,
            22,
            WHITE
        );


        DrawText(
            "Direct/Rectangular Country Flags - Wikipedia",
            250,
            365,
            22,
            WHITE
        );


        DrawText(
            "Audio / Sound Effects - Pixabay",
            250,
            405,
            22,
            WHITE
        );


        DrawText(
            "Menu Music - Pixabay",
            250,
            445,
            22,
            WHITE
        );


        DrawText(
            "GTA: San Andreas Theme - MP3.pm",
            250,
            485,
            22,
            WHITE
        );


        DrawText(
            "Splash Screen Image - Adobe Stock",
            250,
            525,
            22,
            WHITE
        );


        DrawText(
            "Menu Background - WallpaperFlare",
            250,
            565,
            22,
            WHITE
        );


        DrawText(
            "ESC - BACK",
            width / 2 -
                MeasureText(
                    "ESC - BACK",
                    20
                ) / 2,
            height - 65,
            20,
            LIGHTGRAY
        );

        return;
    }


    /* -----------------------------------------------------
       Background
       ----------------------------------------------------- */

    DrawMenuBackground(
        width,
        height,
        0.42f
    );


    /* -----------------------------------------------------
       Title
       ----------------------------------------------------- */

    const char *title =
        "SOCCER STARS";

    DrawText(
        title,
        width / 2 -
            MeasureText(
                title,
                72
            ) / 2,
        38,
        72,
        GOLD
    );


    DrawText(
        "TURN-BASED FOOTBALL GAME",
        width / 2 -
            MeasureText(
                "TURN-BASED FOOTBALL GAME",
                23
            ) / 2,
        112,
        23,
        WHITE
    );


    /* -----------------------------------------------------
       Button positions
       ----------------------------------------------------- */

    UpdateMainMenuButtonPositions(
        width,
        height
    );


    int fontSize =
        height < 700 ? 20 : 23;


    /* -----------------------------------------------------
       Buttons
       ----------------------------------------------------- */

    DrawFancyButton(
        quickMatchButton,
        "QUICK MATCH",
        (Color){25, 105, 205, 255},
        (Color){40, 170, 255, 255},
        (Color){120, 220, 255, 255},
        fontSize
    );


    DrawFancyButton(
        tournamentButton,
        "TOURNAMENT",
        (Color){20, 145, 75, 255},
        (Color){35, 205, 105, 255},
        (Color){135, 255, 175, 255},
        fontSize
    );


    DrawFancyButton(
        instructionButton,
        "HOW TO PLAY",
        (Color){130, 55, 175, 255},
        (Color){190, 80, 240, 255},
        (Color){240, 160, 255, 255},
        fontSize
    );


    DrawFancyButton(
        leaderboardButton,
        "LEADERBOARD",
        (Color){185, 120, 20, 255},
        (Color){245, 175, 35, 255},
        (Color){255, 225, 105, 255},
        fontSize
    );


    const char *musicText =
        menuMusicEnabled
        ? "MUSIC: ON"
        : "MUSIC: OFF";


    DrawFancyButton(
        musicButton,
        musicText,
        (Color){25, 135, 135, 255},
        (Color){35, 205, 200, 255},
        (Color){145, 255, 250, 255},
        fontSize
    );


    DrawFancyButton(
        creditsButton,
        "CREDITS",
        (Color){75, 80, 100, 255},
        (Color){125, 135, 165, 255},
        (Color){220, 225, 240, 255},
        fontSize
    );


    DrawFancyButton(
        exitButton,
        "EXIT",
        (Color){165, 35, 45, 255},
        (Color){235, 55, 65, 255},
        (Color){255, 150, 155, 255},
        fontSize
    );


    /* -----------------------------------------------------
       Footer
       ----------------------------------------------------- */

    const char *credits =
        "Created by Ruhmin & Dip";


    DrawText(
        credits,
        width / 2 -
            MeasureText(
                credits,
                18
            ) / 2,
        height - 30,
        18,
        LIGHTGRAY
    );
}


/* =========================================================
   QUICK MATCH UPDATE
   ========================================================= */

void UpdateQuickMatchMode(
    GameState *state,
    MatchType *matchType)
{
    int width =
        GetScreenWidth();

    int height =
        GetScreenHeight();


    UpdateQuickMatchButtonPositions(
        width,
        height
    );


    if (
        IsKeyPressed(
            KEY_ESCAPE
        )
    )
    {
        *state =
            MENU;

        return;
    }


    if (
        !IsMouseButtonPressed(
            MOUSE_BUTTON_LEFT
        )
    )
    {
        return;
    }


    Vector2 mouse =
        GetMousePosition();


    if (
        CheckCollisionPointRec(
            mouse,
            onePlayerButton
        )
    )
    {
        *matchType =
            MATCH_1_PLAYER;

        *state =
            DIFFICULTY_SELECT;

        return;
    }


    if (
        CheckCollisionPointRec(
            mouse,
            twoPlayerButton
        )
    )
    {
        *matchType =
            MATCH_2_PLAYER;

        *state =
            TEAM_SELECT;
    }
}


/* =========================================================
   QUICK MATCH DRAW
   ========================================================= */

void DrawQuickMatchMode(
    int width,
    int height)
{
    DrawMenuBackground(
        width,
        height,
        0.64f
    );


    DrawText(
        "QUICK MATCH",
        width / 2 -
            MeasureText(
                "QUICK MATCH",
                50
            ) / 2,
        95,
        50,
        GOLD
    );


    UpdateQuickMatchButtonPositions(
        width,
        height
    );


    int fontSize =
        height < 700 ? 22 : 26;


    DrawFancyButton(
        onePlayerButton,
        "1 PLAYER",
        (Color){25, 95, 190, 255},
        (Color){45, 155, 245, 255},
        (Color){125, 215, 255, 255},
        fontSize
    );


    DrawFancyButton(
        twoPlayerButton,
        "2 PLAYER",
        (Color){25, 135, 70, 255},
        (Color){40, 205, 100, 255},
        (Color){140, 255, 175, 255},
        fontSize
    );


    DrawText(
        "ESC - BACK",
        width / 2 -
            MeasureText(
                "ESC - BACK",
                18
            ) / 2,
        height - 65,
        18,
        LIGHTGRAY
    );
}


/* =========================================================
   DIFFICULTY UPDATE
   ========================================================= */

void UpdateDifficultySelect(
    GameState *state,
    Difficulty *difficulty)
{
    int width =
        GetScreenWidth();

    int height =
        GetScreenHeight();


    UpdateDifficultyButtonPositions(
        width,
        height
    );


    if (
        IsKeyPressed(
            KEY_ESCAPE
        )
    )
    {
        *state =
            QUICK_MATCH_MODE;

        return;
    }


    if (
        !IsMouseButtonPressed(
            MOUSE_BUTTON_LEFT
        )
    )
    {
        return;
    }


    Vector2 mouse =
        GetMousePosition();


    if (
        CheckCollisionPointRec(
            mouse,
            easyButton
        )
    )
    {
        *difficulty =
            DIFFICULTY_EASY;

        *state =
            TEAM_SELECT;

        return;
    }


    if (
        CheckCollisionPointRec(
            mouse,
            normalButton
        )
    )
    {
        *difficulty =
            DIFFICULTY_NORMAL;

        *state =
            TEAM_SELECT;

        return;
    }


    if (
        CheckCollisionPointRec(
            mouse,
            hardButton
        )
    )
    {
        *difficulty =
            DIFFICULTY_HARD;

        *state =
            TEAM_SELECT;
    }
}


/* =========================================================
   DIFFICULTY DRAW
   ========================================================= */

void DrawDifficultySelect(
    int width,
    int height)
{
    DrawMenuBackground(
        width,
        height,
        0.64f
    );


    DrawText(
        "SELECT DIFFICULTY",
        width / 2 -
            MeasureText(
                "SELECT DIFFICULTY",
                45
            ) / 2,
        90,
        45,
        GOLD
    );


    UpdateDifficultyButtonPositions(
        width,
        height
    );


    int fontSize =
        height < 700 ? 21 : 25;


    DrawFancyButton(
        easyButton,
        "EASY",
        (Color){25, 145, 70, 255},
        (Color){45, 215, 105, 255},
        (Color){150, 255, 180, 255},
        fontSize
    );


    DrawFancyButton(
        normalButton,
        "NORMAL",
        (Color){190, 105, 25, 255},
        (Color){245, 155, 40, 255},
        (Color){255, 225, 110, 255},
        fontSize
    );


    DrawFancyButton(
        hardButton,
        "HARD",
        (Color){170, 35, 45, 255},
        (Color){235, 55, 65, 255},
        (Color){255, 155, 160, 255},
        fontSize
    );


    DrawText(
        "ESC - BACK",
        width / 2 -
            MeasureText(
                "ESC - BACK",
                18
            ) / 2,
        height - 65,
        18,
        LIGHTGRAY
    );
}


/* =========================================================
   INSTRUCTIONS UPDATE
   ========================================================= */

void UpdateInstructions(
    GameState *state)
{
    if (
        IsKeyPressed(
            KEY_ESCAPE
        )
    )
    {
        *state =
            MENU;
    }
}


/* =========================================================
   INSTRUCTIONS DRAW
   ========================================================= */

void DrawInstructions(
    int width,
    int height)
{
    DrawMenuBackground(
        width,
        height,
        0.60f
    );


    DrawText(
        "HOW TO PLAY",
        width / 2 -
            MeasureText(
                "HOW TO PLAY",
                50
            ) / 2,
        70,
        50,
        GOLD
    );


    /* -----------------------------------------------------
       Instruction cards
       ----------------------------------------------------- */

    Rectangle cards[5] =
    {
        {120, 175, width - 240.0f, 50},
        {120, 240, width - 240.0f, 50},
        {120, 305, width - 240.0f, 50},
        {120, 370, width - 240.0f, 50},
        {120, 435, width - 240.0f, 50}
    };


    const char *instructions[5] =
    {
        "1. Click a player",
        "2. Drag backwards",
        "3. Release to shoot",
        "4. Score more goals",
        "5. First to 3 wins"
    };


    Color cardColors[5] =
    {
        (Color){25, 105, 205, 255},
        (Color){25, 145, 75, 255},
        (Color){130, 55, 175, 255},
        (Color){185, 120, 20, 255},
        (Color){165, 35, 45, 255}
    };


    for (int i = 0; i < 5; i++)
    {
        DrawRectangleRounded(
            (Rectangle){
                cards[i].x + 5,
                cards[i].y + 6,
                cards[i].width,
                cards[i].height
            },
            0.20f,
            10,
            Fade(BLACK, 0.50f)
        );


        DrawRectangleRounded(
            cards[i],
            0.20f,
            10,
            Fade(cardColors[i], 0.90f)
        );


        DrawRectangleLinesEx(
            cards[i],
            2,
            Fade(WHITE, 0.40f)
        );


        DrawText(
            instructions[i],
            cards[i].x + 20,
            cards[i].y + 12,
            24,
            WHITE
        );
    }


    DrawText(
        "PRESS ESC TO RETURN",
        width / 2 -
            MeasureText(
                "PRESS ESC TO RETURN",
                24
            ) / 2,
        height - 75,
        24,
        GREEN
    );
}