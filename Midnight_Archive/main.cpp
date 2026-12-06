/**
 * Author: Janee Bovell
 * Assignment: Dark Academia Hack and Slash
 * Date due: 12/7/2026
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


Music gMusic[5] = {};
int gPlayingMusic = -1;
bool gBossMusicAvailable = false;
Sound gSlashSound = {}, gSpellSound = {}, gHitSound = {}, gClearSound = {};
Sound gFootstepSound = {}, gEnemyDownSound = {}, gPlayerDownSound = {};
Sound gUpgradeSound = {}, gBossSound = {}, gPortalSound = {};

void initialise();
void processInput();
void update();
void render();
void shutdown();
void playTrack(int track);


void playTrack(int track)
{
    if (track == gPlayingMusic) return;
    if (gPlayingMusic >= 0) StopMusicStream(gMusic[gPlayingMusic]);
    gPlayingMusic = track;
    PlayMusicStream(gMusic[gPlayingMusic]);
}

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Midnight Archive - Overhead Survivor");
    InitAudioDevice();

    gMenu.initialiseMenu();
    gHelp.initialiseMenu();


    const char *featuredSong = FileExists("assets/audio/featured_song.mp3") ?
        "assets/audio/featured_song.mp3" :
        (FileExists("assets/audio/featured_song.ogg") ?
         "assets/audio/featured_song.ogg" : "assets/audio/brown_library_loop.wav");

    const char *musicPaths[4] = {
        "assets/audio/arcane_theme.wav",
        featuredSong,
        "assets/audio/moonlit_library_loop.wav",
        "assets/audio/cursed_library_loop.wav"
    };
    for (int i = 0; i < 4; i++)
    {
        gMusic[i] = LoadMusicStream(musicPaths[i]);
        gMusic[i].looping = true;
        SetMusicVolume(gMusic[i], i == 0 ? 0.24f : 0.38f);
    }

    const char *bossMusicPath = nullptr;
    if (FileExists("assets/audio/rpd_main_hall.mp3"))
        bossMusicPath = "assets/audio/rpd_main_hall.mp3";
    else if (FileExists("assets/audio/rpd_main_hall.ogg"))
        bossMusicPath = "assets/audio/rpd_main_hall.ogg";
    else if (FileExists("assets/audio/rpd_main_hall.wav"))
        bossMusicPath = "assets/audio/rpd_main_hall.wav";

    if (bossMusicPath != nullptr)
    {
        gMusic[4] = LoadMusicStream(bossMusicPath);
        gBossMusicAvailable = true; // FileExists confirmed the optional track path.
        if (gBossMusicAvailable)
        {
            gMusic[4].looping = true;
            SetMusicVolume(gMusic[4], 0.38f);
        }
    }
    playTrack(0);

    gSlashSound = LoadSound("assets/audio/slash.wav");
    gSpellSound = LoadSound("assets/audio/spell.wav");
    gHitSound = LoadSound("assets/audio/hit.wav");
    gClearSound = LoadSound("assets/audio/clear.wav");
    gFootstepSound = LoadSound("assets/audio/footstep.wav");
    gEnemyDownSound = LoadSound("assets/audio/enemy_down.wav");
    gPlayerDownSound = LoadSound("assets/audio/player_down.wav");
    gUpgradeSound = LoadSound("assets/audio/upgrade.wav");
    gBossSound = LoadSound("assets/audio/boss_appear.wav");
    gPortalSound = LoadSound("assets/audio/portal.wav");
    SetSoundVolume(gFootstepSound, 0.24f);
    SetSoundVolume(gEnemyDownSound, 0.30f);

    gLevel1.setProgress(&gProgress);
    gLevel2.setProgress(&gProgress);
    gLevel3.setProgress(&gProgress);
    gLevel1.setSounds(&gSlashSound, &gSpellSound, &gHitSound, &gClearSound,
                      &gFootstepSound, &gEnemyDownSound, &gUpgradeSound, &gBossSound);
    gLevel2.setSounds(&gSlashSound, &gSpellSound, &gHitSound, &gClearSound,
                      &gFootstepSound, &gEnemyDownSound, &gUpgradeSound, &gBossSound);
    gLevel3.setSounds(&gSlashSound, &gSpellSound, &gHitSound, &gClearSound,
                      &gFootstepSound, &gEnemyDownSound, &gUpgradeSound, &gBossSound);

    SetTargetFPS(FPS);
    gPreviousTicks = (float)GetTime();
}

void processInput()
{
    if (IsKeyPressed(KEY_Q) || WindowShouldClose()) gAppStatus = TERMINATED;

    if (gCurrentScene == &gMenu)
    {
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
            playTrack(1);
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
        playTrack(0);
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
            playTrack(1);
        }
        else gCurrentScene->processInput();
    }
}

void update()
{
    float ticks = (float)GetTime();
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks = ticks;
    if (gPlayingMusic >= 0) UpdateMusicStream(gMusic[gPlayingMusic]);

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


        if (gCurrentScene == &gLevel3 && gLevel3.hasBossSpawned() &&
            gBossMusicAvailable && gPlayingMusic != 4)
            playTrack(4);

        if (gProgress.choosing)
        {
            deltaTime = 0.0f;
            break;
        }
        if (event == PLAYER_DIED)
        {
            gLives--;
            PlaySound(gPlayerDownSound);
            if (gLives <= 0)
            {
                gCurrentScene = &gLose;
                playTrack(0);
            }
            else
            {
                gCurrentScene->respawnPlayer();
                // The floor's song restarts when the wizard loses a life.
                StopMusicStream(gMusic[gPlayingMusic]);
                PlayMusicStream(gMusic[gPlayingMusic]);
            }
            deltaTime = 0.0f;
            break;
        }
        else if (event == ROOM_CLEARED)
        {
            PlaySound(gPortalSound);
            if (gCurrentScene == &gLevel1)
            {
                gLevel2.initialiseLevel();
                gCurrentScene = &gLevel2;
                playTrack(2);
            }
            else if (gCurrentScene == &gLevel2)
            {
                gLevel3.initialiseLevel();
                gCurrentScene = &gLevel3;
                playTrack(3);
            }
            else
            {
                gCurrentScene = &gWin;
                playTrack(0);
            }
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
    UnloadSound(gFootstepSound);
    UnloadSound(gEnemyDownSound);
    UnloadSound(gPlayerDownSound);
    UnloadSound(gUpgradeSound);
    UnloadSound(gBossSound);
    UnloadSound(gPortalSound);
    for (int i = 0; i < 4; i++) UnloadMusicStream(gMusic[i]);
    if (gBossMusicAvailable) UnloadMusicStream(gMusic[4]);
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
