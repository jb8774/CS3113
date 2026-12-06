#ifndef SCENE_H
#define SCENE_H

#include "Map.h"

enum SceneType { MENU_SCENE, HELP_SCENE, LEVEL_SCENE, WIN_SCENE, LOSE_SCENE };
enum SceneEvent { NOTHING_HAPPENED, PLAYER_DIED, ROOM_CLEARED };

struct Spell
{
    Vector2 position = { 0.0f, 0.0f };
    Vector2 direction = { 0.0f, 0.0f };
    float life = 0.0f;
    bool active = false;
};

// shared between all floors: score, three upgrades, and selection overlay.
struct GameProgress
{
    int score = 0;
    int nextMilestone = 500;
    int choicesMade = 0;
    bool unlocked[3] = { false, false, false };
    bool choosing = false;
};

class Scene
{
public:
    static const int MAX_ENEMIES = 36;
    static const int MAX_SPELLS = 36;

    Scene(SceneType type, int level = 0);
    ~Scene();

    void setProgress(GameProgress *progress) { mProgress = progress; }
    void processUpgradeInput();
    void initialiseMenu();
    void initialiseLevel();
    void processInput();
    SceneEvent update(float deltaTime);
    void render(int lives);
    void respawnPlayer();
    void setSounds(Sound *slash, Sound *spell, Sound *hit, Sound *clear,
                   Sound *footstep, Sound *enemyDown, Sound *upgrade, Sound *boss);
    bool isLevel() const { return mType == LEVEL_SCENE; }
    // Used by main.cpp to start the special music when the final boss appears.
    bool hasBossSpawned() const { return mBossSpawned; }
    void clear();
    void shutdown();

private:
    void makePlayer();
    void spawnEnemy();
    void spawnBoss();
    void damageBoss(int amount);
    bool floorCleared() const;
    void createSpell(Vector2 position, Vector2 direction, bool hostile);
    void damageEnemy(int index, int amount);
    void damagePlayer();
    void awardPoints(int points);
    bool withinRange(Vector2 first, Vector2 second, float distance) const;
    void drawCentered(const char *message, int y, int size, Color color) const;

    GameProgress *mProgress = nullptr;
    SceneType mType;
    int mLevel;
    Map mMap;
    Entity *mPlayer = nullptr;
    Entity *mEnemies[MAX_ENEMIES] = {};
    Entity *mBoss = nullptr;
    int mBossHealth = 0;
    int mBossMaxHealth = 24;
    float mBossShotTimer = 0.0f;
    bool mBossSpawned = false;
    bool mBossDefeated = false;
    int mKinds[MAX_ENEMIES] = {};
    int mEnemyHealth[MAX_ENEMIES] = {};
    float mEnemyCooldown[MAX_ENEMIES] = {};
    int mEnemyCount = 0;
    int mSpawned = 0;
    int mDefeated = 0;
    int mSpawnGoal = 0;
    float mSpawnTimer = 0.0f;
    int mSpawnIndex = 0;
    float mElapsed = 0.0f;
    float mEnemyPoisonTimer[MAX_ENEMIES] = {};
    float mEnemyPoisonTick[MAX_ENEMIES] = {};
    float mBossPoisonTimer = 0.0f;
    float mBossPoisonTick = 0.0f;

    Spell mPlayerSpells[MAX_SPELLS] = {};
    Spell mEnemySpells[MAX_SPELLS] = {};
    Texture2D mMenuBackground = {};
    Texture2D mMagicTexture = {};
    Texture2D mSlashTexture = {};
    Texture2D mPowerupIcons[3] = {}; // berserk, poison, lightning
    bool mMenuReady = false;
    bool mLevelReady = false;

    int mHealth = 5;
    float mMana = 100.0f;
    float mInvincible = 0.0f;
    float mMeleeCooldown = 0.0f;
    float mMeleeVisual = 0.0f;
    float mCastVisual = 0.0f;
    float mSpellCooldown = 0.0f;
    float mAutoCooldown = 0.0f;
    bool mMeleePending = false;
    Vector2 mFacing = { 0.0f, -1.0f };

    Sound *mSlashSound = nullptr;
    Sound *mSpellSound = nullptr;
    Sound *mHitSound = nullptr;
    Sound *mClearSound = nullptr;
    Sound *mFootstepSound = nullptr;
    Sound *mEnemyDownSound = nullptr;
    Sound *mUpgradeSound = nullptr;
    Sound *mBossSound = nullptr;
    float mFootstepTimer = 0.0f;

    // Shader effect: a low-health wizard visibly glows with the archive's curse.
    Shader mCurseShader = {};
    int mCurseLocation = -1;
    int mCurseTimeLocation = -1;
};

#endif
