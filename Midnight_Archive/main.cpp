/**
 * Author: [your name here]
 * Assignment: Dark Academia Hack and Slash
 * Date due: [add your course due date]
 * Based on the CS-UY 3113 Entity, Map, and Scene layout.
 * Complete any academic integrity declaration required by your course.
 **/

#include "CS3113/Scene.h"

// global constants
constexpr int SCREEN_WIDTH = 1200,
              SCREEN_HEIGHT = 675,
              FPS = 120;
constexpr float FIXED_TIMESTEP = 1.0f / 60.0f;

// global variables
AppStatus gAppStatus = RUNNING;
float gPreviousTicks = 0.0f,
      gTimeAccumulator = 0.0f;
int gLives = 3;
GameProgress gProgress;

Scene gMenu(MENU_SCENE);
Scene gHelp(HELP_SCENE);
Scene gLevel1(LEVEL_SCENE, 1);
Scene gLevel2(LEVEL_SCENE, 2);
Scene gLevel3(LEVEL_SCENE, 3);
Scene gLose(LOSE_SCENE);
Scene gWin(WIN_SCENE);
Scene *gCurrentScene = &gMenu;

Music gMusic = {};
Sound gSlashSound = {}, gSpellSound = {}, gHitSound = {}, gClearSound = {};

void initialise();
void processInput();
void update();
void render();
void shutdown();

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Midnight Archive - Overhead Survivor");
    InitAudioDevice();

    gMenu.initialiseMenu();
    gHelp.initialiseMenu();
    gMusic = LoadMusicStream("assets/audio/arcane_theme.wav");
    gMusic.looping = true;
    SetMusicVolume(gMusic, 0.24f);
    PlayMusicStream(gMusic);

    gSlashSound = LoadSound("assets/audio/slash.wav");
    gSpellSound = LoadSound("assets/audio/spell.wav");
    gHitSound = LoadSound("assets/audio/hit.wav");
    gClearSound = LoadSound("assets/audio/clear.wav");

    gLevel1.setProgress(&gProgress);
    gLevel2.setProgress(&gProgress);
    gLevel3.setProgress(&gProgress);
    gLevel1.setSounds(&gSlashSound, &gSpellSound, &gHitSound, &gClearSound);
    gLevel2.setSounds(&gSlashSound, &gSpellSound, &gHitSound, &gClearSound);
    gLevel3.setSounds(&gSlashSound, &gSpellSound, &gHitSound, &gClearSound);

    SetTargetFPS(FPS);
    gPreviousTicks = (float)GetTime();
}

void processInput()
{
    if (IsKeyPressed(KEY_Q) || WindowShouldClose()) gAppStatus = TERMINATED;

    if (gCurrentScene == &gMenu)
    {
        // The menu has two options: Play and How to Play.
        Vector2 mouse = GetMousePosition();
        bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool playClicked = clicked && CheckCollisionPointRec(mouse,
            { 430.0f, 360.0f, 340.0f, 60.0f });
        bool helpClicked = clicked && CheckCollisionPointRec(mouse,
            { 430.0f, 438.0f, 340.0f, 60.0f });

        if (IsKeyPressed(KEY_ENTER) || playClicked)
        {
            gLives = 3;
            gProgress = GameProgress();
            gLevel1.initialiseLevel();
            gCurrentScene = &gLevel1;
        }
        else if (IsKeyPressed(KEY_H) || helpClicked)
            gCurrentScene = &gHelp;
    }
    else if (gCurrentScene == &gHelp)
    {
        bool backClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(GetMousePosition(),
                { 430.0f, 587.0f, 340.0f, 54.0f });
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_BACKSPACE) || backClicked)
            gCurrentScene = &gMenu;
    }
    else if ((gCurrentScene == &gLose || gCurrentScene == &gWin) &&
             IsKeyPressed(KEY_ENTER))
    {
        gCurrentScene = &gMenu;
    }
    else if (gCurrentScene->isLevel())
    {
        if (gProgress.choosing)
        {
            gCurrentScene->processUpgradeInput();
            return;
        }
        if (IsKeyPressed(KEY_R))
        {
            gLives = 3;
            gProgress = GameProgress();
            gLevel1.initialiseLevel();
            gCurrentScene = &gLevel1;
        }
        else gCurrentScene->processInput();
    }
}

void update()
{
    float ticks = (float)GetTime();
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks = ticks;
    UpdateMusicStream(gMusic);

    // selecting an upgrade freezes movement, collisions and spawn timers.
    if (gProgress.choosing)
    {
        gTimeAccumulator = 0.0f;
        return;
    }
    if (!gCurrentScene->isLevel())
    {
        gTimeAccumulator = 0.0f;
        return;
    }
    if (deltaTime > 0.15f) deltaTime = 0.15f;
    deltaTime += gTimeAccumulator;

    while (deltaTime >= FIXED_TIMESTEP)
    {
        SceneEvent event = gCurrentScene->update(FIXED_TIMESTEP);
        if (gProgress.choosing)
        {
            deltaTime = 0.0f;
            break;
        }
        if (event == PLAYER_DIED)
        {
            gLives--;
            if (gLives <= 0) gCurrentScene = &gLose;
            else gCurrentScene->respawnPlayer();
            deltaTime = 0.0f;
            break;
        }
        else if (event == ROOM_CLEARED)
        {
            if (gCurrentScene == &gLevel1)
            {
                gLevel2.initialiseLevel();
                gCurrentScene = &gLevel2;
            }
            else if (gCurrentScene == &gLevel2)
            {
                gLevel3.initialiseLevel();
                gCurrentScene = &gLevel3;
            }
            else
                gCurrentScene = &gWin;
            deltaTime = 0.0f;
            break;
        }
        deltaTime -= FIXED_TIMESTEP;
    }
    gTimeAccumulator = deltaTime;
}

void render()
{
    BeginDrawing();
    ClearBackground(BLACK);
    gCurrentScene->render(gLives);
    EndDrawing();
}

void shutdown()
{
    // textures are unloaded while the window is still open.
    gMenu.shutdown();
    gHelp.shutdown();
    gLevel1.shutdown();
    gLevel2.shutdown();
    gLevel3.shutdown();
    gLose.shutdown();
    gWin.shutdown();

    UnloadSound(gSlashSound);
    UnloadSound(gSpellSound);
    UnloadSound(gHitSound);
    UnloadSound(gClearSound);
    UnloadMusicStream(gMusic);
    CloseAudioDevice();
    CloseWindow();
}

int main(void)
{
    initialise();
    while (gAppStatus == RUNNING)
    {
        processInput();
        update();
        render();
    }
    shutdown();
    return 0;
}
