#include "Scene.h"

// same Scene + Entity approach as the professor's Project 4.
constexpr int SCENE_WIDTH = 1200;
constexpr int SCENE_HEIGHT = 675;

Scene::Scene(SceneType type, int level) : mType(type), mLevel(level) {}
Scene::~Scene() { clear(); }

void Scene::setSounds(Sound *slash, Sound *spell, Sound *hit, Sound *clear,
                      Sound *footstep, Sound *enemyDown, Sound *upgrade, Sound *boss)
{
    mSlashSound = slash;
    mSpellSound = spell;
    mHitSound = hit;
    mClearSound = clear;
    mFootstepSound = footstep;
    mEnemyDownSound = enemyDown;
    mUpgradeSound = upgrade;
    mBossSound = boss;
}

void Scene::clear()
{
    delete mPlayer;
    mPlayer = nullptr;
    delete mBoss;
    mBoss = nullptr;
    mBossHealth = 0;
    mBossSpawned = false;
    mBossDefeated = false;
    mBossPoisonTimer = 0.0f;
    mBossPoisonTick = 0.0f;
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        delete mEnemies[i];
        mEnemies[i] = nullptr;
        mEnemyPoisonTimer[i] = 0.0f;
        mEnemyPoisonTick[i] = 0.0f;
    }
    mEnemyCount = 0;
    mSpawned = 0;
    mDefeated = 0;
    for (int i = 0; i < MAX_SPELLS; i++)
    {
        mPlayerSpells[i].active = false;
        mEnemySpells[i].active = false;
    }
    if (mLevelReady)
    {
        UnloadTexture(mMagicTexture);
        UnloadTexture(mSlashTexture);
        if (mCurseShader.id != 0) UnloadShader(mCurseShader);
        mCurseShader = {};
        mCurseLocation = -1;
        mCurseTimeLocation = -1;
        for (int i = 0; i < 3; i++)
            if (mPowerupIcons[i].id != 0) UnloadTexture(mPowerupIcons[i]);
    }
    mLevelReady = false;
    mMap.clear();
}

void Scene::shutdown()
{
    clear();
    if (mMenuReady)
    {
        UnloadTexture(mMenuBackground);
        mMenuReady = false;
    }
}

void Scene::initialiseMenu()
{
    if ((mType != MENU_SCENE && mType != HELP_SCENE) || mMenuReady) return;
    mMenuBackground = LoadTexture("assets/game/menu_background.png");
    mMenuReady = true;
}

void Scene::makePlayer()
{
    delete mPlayer;
    // Wizard Pack: 8 frames per row. Direction slots represent animation states:
    // UP = idle, RIGHT = run, DOWN = melee, LEFT = spell cast.
    // The facing direction for combat is still tracked separately with mFacing.
    std::map<Direction, std::vector<int>> animation = {
        { UP,    { 0, 1, 2, 3, 4, 5, 6, 7 } },
        { RIGHT, { 8, 9, 10, 11, 12, 13, 14, 15 } },
        { DOWN,  { 16, 17, 18, 19, 20, 21, 22, 23 } },
        { LEFT,  { 24, 25, 26, 27, 28, 29, 30, 31 } }
    };
    mPlayer = new Entity(mMap.getSpawn(), { 100.0f, 100.0f },
                         "assets/game/wizard_pack_atlas.png", ATLAS, { 4, 8 }, animation, PLAYER);
    mPlayer->setColliderDimensions({ 29.0f, 30.0f });
    mPlayer->setSpeed(270);
    mPlayer->setFrameSpeed(11);
    mPlayer->setTopDown(true);
    mPlayer->setDirection(UP);
    mPlayer->setFlipX(false);
    mFacing = { 0.0f, -1.0f };
}

void Scene::spawnEnemy()
{
    if (mType != LEVEL_SCENE || mPlayer == nullptr || mSpawned >= mSpawnGoal ||
        mEnemyCount >= MAX_ENEMIES) return;

    int index = mEnemyCount;
    int kind = mSpawned % 4;
    // Actual enemy sprites from the supplied NightBorne, Evil Wizard 2,
    // Necromancer and Skeleton packs. The final boss is unchanged.
    const char *path = kind == 0 ? "assets/game/nightborne_enemy_atlas.png" :
                       kind == 1 ? "assets/game/evil_wizard_enemy_atlas.png" :
                       kind == 2 ? "assets/game/necromancer_enemy_atlas.png" :
                                   "assets/game/skeleton_enemy_atlas.png";
    // These sprite sheets have animation ACTIONS per row (run, attack, etc.),
    // not four camera-facing directions. Use the same six WALK frames for
    // every direction. Facing left is handled with setFlipX() below.
    // In particular, row 2 contains attack frames and should not be played
    // just because an enemy moves down the screen.
    std::map<Direction, std::vector<int>> atlas = {
        { UP,    { 0, 1, 2, 3, 4, 5 } },
        { RIGHT, { 0, 1, 2, 3, 4, 5 } },
        { DOWN,  { 0, 1, 2, 3, 4, 5 } },
        { LEFT,  { 0, 1, 2, 3, 4, 5 } }
    };

    // choose an open space around the player. Never spawn on a shelf or table.
    Vector2 p = mPlayer->getPosition();
    Vector2 location = mMap.getExit();
    for (int attempt = 0; attempt < 40; attempt++)
    {
        float angle = (float)(mSpawnIndex * 2.39996323f + attempt * 0.785398f);
        float radius = 360.0f + (float)((attempt % 4) * 105);
        Vector2 tryPosition = { p.x + cosf(angle) * radius,
                                p.y + sinf(angle) * radius };
        if (!mMap.pointBlocked(tryPosition, 37.0f) &&
            GetLength({ tryPosition.x-p.x, tryPosition.y-p.y }) > 290.0f)
        {
            location = tryPosition;
            break;
        }
    }
    // an open part of the central carpet, used when no ring point is free.
    if (mMap.pointBlocked(location, 37.0f))
        location = { 1254.0f, 695.0f };
    mEnemies[index] = new Entity(location, { 74.0f, 74.0f },
                                 path, ATLAS, { 4, 6 }, atlas, NONE);
    mEnemies[index]->setTopDown(true);
    mEnemies[index]->setColliderDimensions({ 29.0f, 29.0f });
    mEnemies[index]->setFrameSpeed(kind == 3 ? 10 : 8);
    mEnemies[index]->setSpeed((kind == 0 ? 155 : (kind == 1 ? 145 :
                                 (kind == 2 ? 105 : 180))) + mLevel * 9);
    mKinds[index] = kind;
    mEnemyHealth[index] = kind == 1 ? 3 : (kind == 3 ? 1 : 2);
    mEnemyPoisonTimer[index] = 0.0f;
    mEnemyPoisonTick[index] = 0.0f;
    mEnemyCooldown[index] = 1.2f + (index % 3) * 0.4f;
    mEnemyCount++;
    mSpawned++;
    mSpawnIndex++;
}

// Final red library boss starts after the regular waves.
void Scene::spawnBoss()
{
    if (mLevel != 3 || mBossSpawned || mDefeated < mSpawnGoal) return;
    std::map<Direction, std::vector<int>> atlas = {
        { UP, { 0, 1, 2, 3, 4, 5 } },
        { RIGHT, { 6, 7, 8, 9, 10, 11 } },
        { DOWN, { 12, 13, 14, 15, 16, 17 } },
        { LEFT, { 18, 19, 20, 21, 22, 23 } }
    };
    mBoss = new Entity({ 1254.0f, 537.0f }, { 124.0f, 124.0f },
                       "assets/game/boss_enemy.png", ATLAS, { 4, 6 }, atlas, NONE);
    mBoss->setTopDown(true);
    mBoss->setColliderDimensions({ 59.0f, 54.0f });
    mBoss->setFrameSpeed(7);
    mBoss->setSpeed(120);
    mBossMaxHealth = 24;
    mBossHealth = mBossMaxHealth;
    mBossShotTimer = 1.0f;
    mBossPoisonTimer = 0.0f;
    mBossPoisonTick = 0.0f;
    mBossSpawned = true;
    if (mBossSound != nullptr) PlaySound(*mBossSound);
}

void Scene::damageBoss(int amount)
{
    if (!mBoss || !mBoss->isActive()) return;
    mBossHealth -= amount;
    if (mBossHealth <= 0)
    {
        mBossHealth = 0;
        mBoss->deactivate();
        mBossDefeated = true;
        awardPoints(500);
        if (mClearSound != nullptr) PlaySound(*mClearSound);
    }
}

bool Scene::floorCleared() const
{
    return mDefeated >= mSpawnGoal && (mLevel != 3 || mBossDefeated);
}

void Scene::initialiseLevel()
{
    if (mType != LEVEL_SCENE) return;
    clear();
    mMap.initialise(mLevel);
    makePlayer();
    mMagicTexture = LoadTexture("assets/game/magic.png");
    mSlashTexture = LoadTexture("assets/game/slash.png");
    mCurseShader = LoadShader(nullptr, "assets/shaders/curse_warning.fs");
    mCurseLocation = GetShaderLocation(mCurseShader, "curseLevel");
    mCurseTimeLocation = GetShaderLocation(mCurseShader, "time");
    // artwork for the three score-based upgrade cards
    mPowerupIcons[0] = LoadTexture("assets/game/powerup_berserk.png");
    mPowerupIcons[1] = LoadTexture("assets/game/powerup_poison.png");
    mPowerupIcons[2] = LoadTexture("assets/game/powerup_lightning.png");
    mLevelReady = true;
    mHealth = 5;
    mMana = 100.0f;
    mInvincible = 0.0f;
    mMeleeCooldown = 0.0f;
    mMeleeVisual = 0.0f;
    mCastVisual = 0.0f;
    mSpellCooldown = 0.0f;
    mAutoCooldown = 0.75f;
    mMeleePending = false;
    mFootstepTimer = 0.0f;
    // Wave spawning lasts > 2 minutes across three floors, even if the
    // player defeats each enemy immediately. Enemies remain active throughout.
    mSpawnGoal = mLevel == 1 ? 28 : (mLevel == 2 ? 32 : 36);
    mSpawnTimer = 1.5f;
    mSpawnIndex = 0;
    mElapsed = 0.0f;
    for (int i = 0; i < 4; i++) spawnEnemy();
}

void Scene::respawnPlayer()
{
    makePlayer();
    mHealth = 5;
    mMana = 100.0f;
    mInvincible = 2.0f;
    mMeleeCooldown = 0.0f;
    mMeleeVisual = 0.0f;
    mCastVisual = 0.0f;
    mSpellCooldown = 0.0f;
    mAutoCooldown = 0.8f;
    mMeleePending = false;
    mFootstepTimer = 0.0f;
    for (int i = 0; i < MAX_SPELLS; i++)
    {
        mPlayerSpells[i].active = false;
        mEnemySpells[i].active = false;
    }
}

bool Scene::withinRange(Vector2 a, Vector2 b, float radius) const
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx * dx + dy * dy < radius * radius;
}

void Scene::createSpell(Vector2 position, Vector2 direction, bool hostile)
{
    Spell *list = hostile ? mEnemySpells : mPlayerSpells;
    for (int i = 0; i < MAX_SPELLS; i++)
    {
        if (!list[i].active)
        {
            list[i].active = true;
            list[i].position = position;
            list[i].direction = direction;
            list[i].life = 2.2f;
            return;
        }
    }
}

void Scene::damageEnemy(int index, int amount)
{
    if (index < 0 || index >= mEnemyCount || !mEnemies[index]->isActive()) return;
    mEnemyHealth[index] -= amount;
    if (mEnemyHealth[index] <= 0)
    {
        mEnemies[index]->deactivate();
        mEnemyPoisonTimer[index] = 0.0f;
        mDefeated++;
        if (mEnemyDownSound != nullptr) PlaySound(*mEnemyDownSound);
        awardPoints(100);
        if (mDefeated == mSpawnGoal && mLevel != 3 && mClearSound != nullptr)
            PlaySound(*mClearSound);
    }
}

void Scene::awardPoints(int amount)
{
    if (mProgress == nullptr) return;
    mProgress->score += amount;
    if (mProgress->choicesMade < 3 &&
        mProgress->score >= mProgress->nextMilestone)
        mProgress->choosing = true;
}

// UI selection pauses gameplay: one choice each time a point milestone is reached.
void Scene::processUpgradeInput()
{
    if (!mProgress || !mProgress->choosing) return;
    int picked = -1;
    if (IsKeyPressed(KEY_ONE)) picked = 0;
    if (IsKeyPressed(KEY_TWO)) picked = 1;
    if (IsKeyPressed(KEY_THREE)) picked = 2;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        Vector2 cursor = GetMousePosition();
        for (int i = 0; i < 3; i++)
        {
            Rectangle card = { 187.0f + i * 282.0f, 221.0f, 260.0f, 281.0f };
            if (CheckCollisionPointRec(cursor, card)) picked = i;
        }
    }
    if (picked < 0 || mProgress->unlocked[picked]) return;
    mProgress->unlocked[picked] = true;
    if (mUpgradeSound != nullptr) PlaySound(*mUpgradeSound);
    mProgress->choosing = false;
    mProgress->choicesMade++;
    const int thresholds[3] = { 500, 1500, 2700 };
    mProgress->nextMilestone = mProgress->choicesMade < 3 ?
        thresholds[mProgress->choicesMade] : 999999;
}

void Scene::damagePlayer()
{
    if (mInvincible > 0.0f) return;
    mHealth--;
    mInvincible = 1.4f;
    if (mHitSound != nullptr) PlaySound(*mHitSound);
}

void Scene::processInput()
{
    if (mType != LEVEL_SCENE || mPlayer == nullptr) return;
    if (mProgress && mProgress->choosing) return;
    mPlayer->resetMovement();
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) mPlayer->moveLeft();
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) mPlayer->moveRight();
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) mPlayer->moveUp();
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) mPlayer->moveDown();

    Vector2 move = mPlayer->getMovement();
    if (GetLength(move) > 1.0f) mPlayer->normaliseMovement();
    if (GetLength(move) > 0.0f)
    {
        if (fabs(move.x) > fabs(move.y))
        {
            mFacing = move.x > 0 ? Vector2{ 1.0f, 0.0f } : Vector2{ -1.0f, 0.0f };

        }
        else
        {
            mFacing = move.y > 0 ? Vector2{ 0.0f, 1.0f } : Vector2{ 0.0f, -1.0f };

        }
    }
    mPlayer->setFlipX(mFacing.x < 0.0f);
    if (IsKeyPressed(KEY_SPACE) && mMeleeCooldown <= 0.0f)
    {
        mMeleePending = true;
        mMeleeCooldown = (mProgress && mProgress->unlocked[0]) ? 0.25f : 0.34f;
        mMeleeVisual = 0.14f;
        if (mSlashSound != nullptr) PlaySound(*mSlashSound);
    }
    if (IsKeyPressed(KEY_E) && mSpellCooldown <= 0.0f && mMana >= 15.0f)
    {
        mMana -= 15.0f;
        mSpellCooldown = 0.22f;
        mCastVisual = 0.26f;
        Vector2 p = mPlayer->getPosition();
        createSpell({ p.x + mFacing.x * 36.0f, p.y + mFacing.y * 36.0f }, mFacing, false);
        if (mSpellSound != nullptr) PlaySound(*mSpellSound);
    }
}

SceneEvent Scene::update(float dt)
{
    if (mType != LEVEL_SCENE || mPlayer == nullptr) return NOTHING_HAPPENED;
    if (mProgress && mProgress->choosing) return NOTHING_HAPPENED;

    mElapsed += dt;
    if (mFootstepTimer > 0.0f) mFootstepTimer -= dt;
    if (mInvincible > 0.0f) mInvincible -= dt;
    if (mMeleeCooldown > 0.0f) mMeleeCooldown -= dt;
    if (mSpellCooldown > 0.0f) mSpellCooldown -= dt;
    if (mMeleeVisual > 0.0f) mMeleeVisual -= dt;
    if (mCastVisual > 0.0f) mCastVisual -= dt;
    if (mAutoCooldown > 0.0f) mAutoCooldown -= dt;
    mMana += 12.0f * dt;
    if (mMana > 100.0f) mMana = 100.0f;

    // reuse Entity's atlas direction slots to play idle/run/attack/cast animations.
    if (mMeleeVisual > 0.0f) mPlayer->setDirection(DOWN);
    else if (mCastVisual > 0.0f) mPlayer->setDirection(LEFT);
    else if (GetLength(mPlayer->getMovement()) > 0.0f) mPlayer->setDirection(RIGHT);
    else mPlayer->setDirection(UP);
    if (GetLength(mPlayer->getMovement()) > 0.1f && mFootstepTimer <= 0.0f)
    {
        if (mFootstepSound != nullptr) PlaySound(*mFootstepSound);
        mFootstepTimer = 0.30f;
    }
    mPlayer->update(dt, nullptr, mMap.getColliders(), mMap.getCount(), nullptr, 0);
    Vector2 player = mPlayer->getPosition();
    if (player.x < 40.0f) player.x = 40.0f;
    if (player.x > Map::WORLD_WIDTH - 40.0f) player.x = Map::WORLD_WIDTH - 40.0f;
    if (player.y < 40.0f) player.y = 40.0f;
    if (player.y > Map::WORLD_HEIGHT - 40.0f) player.y = Map::WORLD_HEIGHT - 40.0f;
    mPlayer->setPosition(player);

    // new shadows enter from outside the player's view over time.
    mSpawnTimer -= dt;
    if (mSpawnTimer <= 0.0f && mSpawned < mSpawnGoal)
    {
        spawnEnemy();
        mSpawnTimer = (mLevel == 1 ? 1.9f : (mLevel == 2 ? 1.8f : 1.65f));
    }

    // short staff arc damages enemies in the direction the wizard faces.
    if (mMeleePending)
    {
        mMeleePending = false;
        for (int i = 0; i < mEnemyCount; i++)
        {
            if (!mEnemies[i]->isActive()) continue;
            Vector2 e = mEnemies[i]->getPosition();
            float dx = e.x - player.x, dy = e.y - player.y;
            float forward = dx * mFacing.x + dy * mFacing.y;
            float across = fabs(dx * mFacing.y - dy * mFacing.x);
            if (forward > 0.0f && forward < 100.0f && across < 70.0f)
                damageEnemy(i, (mProgress && mProgress->unlocked[0]) ? 3 : 2);
        }
        if (mBoss && mBoss->isActive())
        {
            Vector2 b = mBoss->getPosition();
            float dx = b.x - player.x, dy = b.y - player.y;
            float forward = dx * mFacing.x + dy * mFacing.y;
            float across = fabs(dx * mFacing.y - dy * mFacing.x);
            if (forward > 0.0f && forward < 130.0f && across < 86.0f)
                damageBoss((mProgress && mProgress->unlocked[0]) ? 3 : 2);
        }
    }

    // like a survivor arena, the wizard periodically auto-casts at the nearest shadow.
    if (mAutoCooldown <= 0.0f)
    {
        int nearest = -1;
        float bestDistance = 490.0f;
        for (int i = 0; i < mEnemyCount; i++)
        {
            if (!mEnemies[i]->isActive()) continue;
            Vector2 e = mEnemies[i]->getPosition();
            float dist = GetLength({ e.x - player.x, e.y - player.y });
            if (dist < bestDistance) { nearest = i; bestDistance = dist; }
        }
        Vector2 target = { 0.0f, 0.0f };
        bool hasTarget = false;
        if (nearest >= 0 && bestDistance > 0.01f)
        {
            target = mEnemies[nearest]->getPosition();
            hasTarget = true;
        }
        if (mBoss && mBoss->isActive())
        {
            Vector2 b = mBoss->getPosition();
            float distance = GetLength({ b.x - player.x, b.y - player.y });
            if (distance < bestDistance && distance > 0.01f)
            {
                target = b;
                hasTarget = true;
            }
        }
        if (hasTarget)
        {
            Vector2 direction = { target.x - player.x, target.y - player.y };
            Normalise(&direction);
            createSpell(player, direction, false);
            if (mSpellSound != nullptr) PlaySound(*mSpellSound);
            // Lightning sends one additional arc at the target.
            if (mProgress && mProgress->unlocked[2])
            {
                Vector2 extra = { direction.x * 0.985f - direction.y * 0.17f,
                                  direction.y * 0.985f + direction.x * 0.17f };
                createSpell(player, extra, false);
            }
            mAutoCooldown = 0.85f - 0.08f * mLevel;
        }
        else mAutoCooldown = 0.15f;
    }

    // Poison: three seconds of damage over time after spells connect.
    for (int i = 0; i < mEnemyCount; i++)
    {
        if (mEnemyPoisonTimer[i] > 0.0f && mEnemies[i]->isActive())
        {
            mEnemyPoisonTimer[i] -= dt;
            mEnemyPoisonTick[i] -= dt;
            if (mEnemyPoisonTick[i] <= 0.0f)
            {
                damageEnemy(i, 1);
                mEnemyPoisonTick[i] += 1.0f;
            }
        }
    }
    if (mBoss && mBoss->isActive() && mBossPoisonTimer > 0.0f)
    {
        mBossPoisonTimer -= dt;
        mBossPoisonTick -= dt;
        if (mBossPoisonTick <= 0.0f)
        {
            damageBoss(1);
            mBossPoisonTick += 1.0f;
        }
    }

    for (int i = 0; i < mEnemyCount; i++)
    {
        Entity *enemy = mEnemies[i];
        if (!enemy->isActive()) continue;
        Vector2 e = enemy->getPosition();
        Vector2 toward = { player.x - e.x, player.y - e.y };
        float distance = GetLength(toward);
        Vector2 movement = { 0.0f, 0.0f };
        int kind = mKinds[i];
        if ((kind == 0 || kind == 3) && distance > 0.01f)
        {
            movement = toward;
            Normalise(&movement);
        }
        else if (kind == 1 && distance > 0.01f)
        {
            // evil wizards circle the player while approaching.
            movement = { toward.x * 0.86f - toward.y * 0.5f,
                         toward.y * 0.86f + toward.x * 0.5f };
            Normalise(&movement);
        }
        else if (kind == 2 && distance > 0.01f)
        {
            // necromancers keep their distance and launch their own magic.
            if (distance > 310.0f) movement = toward;
            else if (distance < 170.0f) movement = { -toward.x, -toward.y };
            if (GetLength(movement) > 0.01f) Normalise(&movement);
            mEnemyCooldown[i] -= dt;
            if (mEnemyCooldown[i] <= 0.0f && distance < 560.0f)
            {
                Vector2 direction = toward;
                Normalise(&direction);
                createSpell(e, direction, true);
                mEnemyCooldown[i] = 1.8f - 0.12f * mLevel;
            }
        }
        // try walking around a bookcase instead of walking through it.
        if (GetLength(movement) > 0.01f)
        {
            Vector2 ahead = { e.x + movement.x * 58.0f,
                              e.y + movement.y * 58.0f };
            if (mMap.pointBlocked(ahead, 20.0f))
            {
                Vector2 side = { -movement.y, movement.x };
                if (!mMap.pointBlocked({ e.x + side.x * 60.0f,
                                         e.y + side.y * 60.0f }, 20.0f))
                    movement = side;
                else
                {
                    side = { movement.y, -movement.x };
                    if (!mMap.pointBlocked({ e.x + side.x * 60.0f,
                                             e.y + side.y * 60.0f }, 20.0f))
                        movement = side;
                }
            }
        }
        enemy->setMovement(movement);
        if (GetLength(movement) > 0.01f)
        {
            // Keep the walk animation while moving vertically. The source
            // packs are side-view sprites, so mirror for leftward movement
            // instead of selecting attack/damage animation rows.
            if (movement.x < -0.05f) enemy->setFlipX(true);
            else if (movement.x > 0.05f) enemy->setFlipX(false);
            enemy->setDirection(RIGHT);
        }
        enemy->update(dt, nullptr, mMap.getColliders(), mMap.getCount(), nullptr, 0);
        Vector2 bounded = enemy->getPosition();
        if (bounded.x < 42.0f) bounded.x = 42.0f;
        if (bounded.x > Map::WORLD_WIDTH - 42.0f) bounded.x = Map::WORLD_WIDTH - 42.0f;
        if (bounded.y < 42.0f) bounded.y = 42.0f;
        if (bounded.y > Map::WORLD_HEIGHT - 42.0f) bounded.y = Map::WORLD_HEIGHT - 42.0f;
        enemy->setPosition(bounded);
        if (mInvincible <= 0.0f && withinRange(bounded, player, 39.0f)) damagePlayer();
    }

    // final-level boss: follows the wizard around furniture and launches magic.
    if (mLevel == 3 && mDefeated >= mSpawnGoal && !mBossSpawned)
        spawnBoss();
    if (mBoss && mBoss->isActive())
    {
        Vector2 b = mBoss->getPosition();
        Vector2 toward = { player.x - b.x, player.y - b.y };
        float distance = GetLength(toward);
        if (distance > 0.01f) Normalise(&toward);
        if (mMap.pointBlocked({ b.x + toward.x * 80.0f,
                                b.y + toward.y * 80.0f }, 35.0f))
        {
            Vector2 side = { -toward.y, toward.x };
            if (!mMap.pointBlocked({ b.x + side.x * 90.0f,
                                     b.y + side.y * 90.0f }, 35.0f))
                toward = side;
            else toward = { toward.y, -toward.x };
        }
        mBoss->setMovement(toward);
        if (fabs(toward.x) > fabs(toward.y))
            mBoss->setDirection(toward.x > 0.0f ? RIGHT : LEFT);
        else mBoss->setDirection(toward.y > 0.0f ? DOWN : UP);
        mBoss->update(dt, nullptr, mMap.getColliders(), mMap.getCount(), nullptr, 0);
        if (mInvincible <= 0.0f && withinRange(mBoss->getPosition(), player, 72.0f))
            damagePlayer();
        mBossShotTimer -= dt;
        if (mBossShotTimer <= 0.0f && distance < 670.0f)
        {
            Vector2 pos = mBoss->getPosition();
            Vector2 d = { player.x - pos.x, player.y - pos.y };
            if (GetLength(d) > 0.001f) Normalise(&d);
            createSpell(pos, d, true);
            // two diagonal spells create the boss's distinctive attack pattern
            createSpell(pos, { d.x * 0.87f - d.y * 0.49f,
                               d.y * 0.87f + d.x * 0.49f }, true);
            createSpell(pos, { d.x * 0.87f + d.y * 0.49f,
                               d.y * 0.87f - d.x * 0.49f }, true);
            mBossShotTimer = mBossHealth < 12 ? 0.85f : 1.35f;
        }
    }

    // same fixed-size projectile arrays as the class project.
    for (int i = 0; i < MAX_SPELLS; i++)
    {
        Spell &shot = mPlayerSpells[i];
        if (shot.active)
        {
            shot.position.x += shot.direction.x * 570.0f * dt;
            shot.position.y += shot.direction.y * 570.0f * dt;
            shot.life -= dt;
            if (shot.life <= 0.0f || mMap.pointBlocked(shot.position, 8.0f)) shot.active = false;
            if (shot.active)
            {
                for (int j = 0; j < mEnemyCount; j++)
                {
                    if (mEnemies[j]->isActive() && withinRange(shot.position, mEnemies[j]->getPosition(), 34.0f))
                    {
                        damageEnemy(j, 1);
                        if (mProgress && mProgress->unlocked[1] && mEnemies[j]->isActive())
                        {
                            mEnemyPoisonTimer[j] = 3.0f;
                            mEnemyPoisonTick[j] = 1.0f;
                        }
                        shot.active = false;
                        break;
                    }
                }
            }
            if (shot.active && mBoss && mBoss->isActive() &&
                withinRange(shot.position, mBoss->getPosition(), 63.0f))
            {
                damageBoss(1);
                if (mProgress && mProgress->unlocked[1] && mBoss->isActive())
                {
                    mBossPoisonTimer = 3.0f;
                    mBossPoisonTick = 1.0f;
                }
                shot.active = false;
            }
        }
        Spell &hostile = mEnemySpells[i];
        if (hostile.active)
        {
            hostile.position.x += hostile.direction.x * 285.0f * dt;
            hostile.position.y += hostile.direction.y * 285.0f * dt;
            hostile.life -= dt;
            if (hostile.life <= 0.0f || mMap.pointBlocked(hostile.position, 8.0f)) hostile.active = false;
            if (hostile.active && withinRange(hostile.position, player, 24.0f))
            {
                damagePlayer();
                hostile.active = false;
            }
        }
    }

    if (mHealth <= 0) return PLAYER_DIED;
    if (floorCleared() && withinRange(player, mMap.getExit(), 72.0f))
        return ROOM_CLEARED;
    return NOTHING_HAPPENED;
}

void Scene::drawCentered(const char *s, int y, int size, Color color) const
{
    DrawText(s, (SCENE_WIDTH - MeasureText(s, size)) / 2, y, size, color);
}

void Scene::render(int lives)
{
    if (mType == MENU_SCENE || mType == HELP_SCENE)
    {
        ClearBackground(ColorFromHex("#111724"));
        if (mMenuReady && mMenuBackground.id != 0 &&
            mMenuBackground.width > 0 && mMenuBackground.height > 0)
        {
            // Keep the original purple library image at the right aspect ratio.
            float sourceWidth = (float)mMenuBackground.width;
            float sourceHeight = sourceWidth * (float)SCENE_HEIGHT / (float)SCENE_WIDTH;
            if (sourceHeight > mMenuBackground.height)
            {
                sourceHeight = (float)mMenuBackground.height;
                sourceWidth = sourceHeight * (float)SCENE_WIDTH / (float)SCENE_HEIGHT;
            }
            DrawTexturePro(mMenuBackground,
                { ((float)mMenuBackground.width - sourceWidth) / 2.0f,
                  ((float)mMenuBackground.height - sourceHeight) / 2.0f,
                  sourceWidth, sourceHeight },
                { 0, 0, (float)SCENE_WIDTH, (float)SCENE_HEIGHT },
                { 0, 0 }, 0, WHITE);
        }
        DrawRectangle(0, 0, SCENE_WIDTH, SCENE_HEIGHT, Color{ 5, 8, 18, 125 });

        if (mType == MENU_SCENE)
        {
            drawCentered("MIDNIGHT ARCHIVE", 117, 65, ColorFromHex("#f0d6a6"));
            drawCentered("OVERHEAD WIZARD SURVIVOR", 217, 27, ColorFromHex("#bce3d6"));

            Rectangle play = { 430, 360, 340, 60 };
            Rectangle howToPlay = { 430, 438, 340, 60 };
            bool hoverPlay = CheckCollisionPointRec(GetMousePosition(), play);
            bool hoverHelp = CheckCollisionPointRec(GetMousePosition(), howToPlay);

            DrawRectangleRec(play, hoverPlay ? ColorFromHex("#47345c") : ColorFromHex("#251b38"));
            DrawRectangleLines(430, 360, 340, 60, GOLD);
            drawCentered("PLAY", 371, 36, GOLD);

            DrawRectangleRec(howToPlay, hoverHelp ? ColorFromHex("#47345c") : ColorFromHex("#251b38"));
            DrawRectangleLines(430, 438, 340, 60, ColorFromHex("#cbb4e7"));
            drawCentered("HOW TO PLAY", 450, 31, WHITE);

            drawCentered("ENTER: PLAY      H: HOW TO PLAY      Q: QUIT", 580, 21, WHITE);
        }
        else
        {
            // A separate instructions page, not gameplay and not a pause overlay.
            DrawRectangle(135, 116, 930, 448, Color{ 12, 12, 29, 225 });
            DrawRectangleLines(135, 116, 930, 448, ColorFromHex("#be9dca"));
            drawCentered("HOW TO PLAY", 51, 53, ColorFromHex("#f0d6a6"));

            DrawText("W / A / S / D", 180, 157, 24, GOLD);
            DrawText("Move the wizard around the library", 429, 157, 22, WHITE);
            DrawText("SPACE", 180, 202, 24, GOLD);
            DrawText("Slash enemies with your staff", 429, 202, 22, WHITE);
            DrawText("E", 180, 247, 24, GOLD);
            DrawText("Cast a magic spell (costs mana)", 429, 247, 22, WHITE);
            DrawText("AUTO ATTACK", 180, 292, 24, GOLD);
            DrawText("Magic automatically targets enemies", 429, 292, 22, WHITE);
            DrawText("POWER-UPS", 180, 337, 24, GOLD);
            DrawText("Earn points, then choose 1, 2, or 3", 429, 337, 22, WHITE);
            DrawText("NEXT FLOOR", 180, 382, 24, GOLD);
            DrawText("Defeat enemies, enter the green rune", 429, 382, 22, WHITE);
            DrawText("FINAL GOAL", 180, 427, 24, GOLD);
            DrawText("Survive 3 floors and defeat the boss", 429, 427, 22, WHITE);
            DrawText("R: RESTART                     Q: QUIT", 310, 504, 20, ColorFromHex("#bce3d6"));

            Rectangle back = { 430, 587, 340, 54 };
            bool hoverBack = CheckCollisionPointRec(GetMousePosition(), back);
            DrawRectangleRec(back, hoverBack ? ColorFromHex("#47345c") : ColorFromHex("#251b38"));
            DrawRectangleLines(430, 587, 340, 54, ColorFromHex("#cbb4e7"));
            drawCentered("BACK TO MENU", 600, 26, WHITE);
        }
        return;
    }
    if (mType == WIN_SCENE || mType == LOSE_SCENE)
    {
        ClearBackground(ColorFromHex("#171b2b"));
        DrawRectangle(85, 120, 1030, 425, ColorFromHex("#252c42"));
        if (mType == WIN_SCENE)
        {
            drawCentered("THE ARCHIVE IS RESTORED", 198, 52, ColorFromHex("#f0d6a6"));
            drawCentered("ALL THREE FLOORS CLEARED", 300, 29, WHITE);
        }
        else
        {
            drawCentered("THE SHADOWS CLAIM THE ARCHIVE", 197, 45, ColorFromHex("#eb9eaa"));
            drawCentered("NO LIVES REMAIN", 300, 30, WHITE);
        }
        drawCentered("PRESS ENTER TO RETURN TO MENU", 423, 26, ColorFromHex("#bce3d6"));
        return;
    }
    if (!mLevelReady) return;

    // a scrolling overhead camera follows the wizard around the large map.
    Vector2 p = mPlayer->getPosition();
    Camera2D camera = {};
    camera.offset = { SCENE_WIDTH / 2.0f, SCENE_HEIGHT / 2.0f };
    camera.target = p;
    if (camera.target.x < SCENE_WIDTH / 2.0f) camera.target.x = SCENE_WIDTH / 2.0f;
    if (camera.target.x > Map::WORLD_WIDTH - SCENE_WIDTH / 2.0f)
        camera.target.x = Map::WORLD_WIDTH - SCENE_WIDTH / 2.0f;
    if (camera.target.y < SCENE_HEIGHT / 2.0f) camera.target.y = SCENE_HEIGHT / 2.0f;
    if (camera.target.y > Map::WORLD_HEIGHT - SCENE_HEIGHT / 2.0f)
        camera.target.y = Map::WORLD_HEIGHT - SCENE_HEIGHT / 2.0f;
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    BeginMode2D(camera);
    mMap.render();
    Vector2 gate = mMap.getExit();
    DrawCircleLines((int)gate.x, (int)gate.y, 66.0f,
                    floorCleared() ? GREEN : RED);

    for (int i = 0; i < mEnemyCount; i++)
    {
        if (mEnemies[i]->isActive())
        {
            Vector2 e = mEnemies[i]->getPosition();
            if (mEnemyPoisonTimer[i] > 0.0f) DrawCircleLines((int)e.x, (int)e.y, 36, GREEN);
            DrawEllipse((int)e.x, (int)e.y + 19, 24, 9, Color{ 8, 8, 19, 90 });
            mEnemies[i]->render();
        }
    }
    if (mBoss && mBoss->isActive())
    {
        Vector2 b = mBoss->getPosition();
        DrawEllipse((int)b.x, (int)b.y + 31, 44, 15, Color{ 0, 0, 0, 120 });
        mBoss->render();
    }
    for (int i = 0; i < MAX_SPELLS; i++)
    {
        if (mPlayerSpells[i].active)
        {
            Vector2 x = mPlayerSpells[i].position;
            DrawTexturePro(mMagicTexture,
                { 0, 0, (float)mMagicTexture.width, (float)mMagicTexture.height },
                { x.x, x.y, 28, 28 }, { 14, 14 }, 0, WHITE);
        }
        if (mEnemySpells[i].active)
        {
            Vector2 x = mEnemySpells[i].position;
            DrawTexturePro(mMagicTexture,
                { 0, 0, (float)mMagicTexture.width, (float)mMagicTexture.height },
                { x.x, x.y, 24, 24 }, { 12, 12 }, 0, ColorFromHex("#f19cc8"));
        }
    }
    DrawEllipse((int)p.x, (int)p.y + 19, 24, 9, Color{ 9, 9, 17, 90 });
    if (mInvincible <= 0.0f || (int)(mInvincible * 14.0f) % 2 == 0)
    {
        // The archive's curse becomes visible on the wizard at low health.
        // The fragment shader itself contains if-statements: a theme-driven
        // warning effect instead of a decorative full-screen filter.
        if (mCurseShader.id != 0)
        {
            float cursed = mHealth <= 2 ? 1.0f : 0.0f;
            float time = mElapsed;
            if (mCurseLocation >= 0)
                SetShaderValue(mCurseShader, mCurseLocation, &cursed, SHADER_UNIFORM_FLOAT);
            if (mCurseTimeLocation >= 0)
                SetShaderValue(mCurseShader, mCurseTimeLocation, &time, SHADER_UNIFORM_FLOAT);
            BeginShaderMode(mCurseShader);
            mPlayer->render();
            EndShaderMode();
        }
        else mPlayer->render();
    }
    if (mMeleeVisual > 0.0f)
    {
        Vector2 slash = { p.x + mFacing.x * 64.0f, p.y + mFacing.y * 64.0f };
        float rotation = mFacing.x > 0 ? 0.0f : (mFacing.y > 0 ? 90.0f :
                         (mFacing.x < 0 ? 180.0f : 270.0f));
        DrawTexturePro(mSlashTexture,
            { 0, 0, (float)mSlashTexture.width, (float)mSlashTexture.height },
            { slash.x, slash.y, 110, 110 }, { 55, 55 }, rotation, WHITE);
    }
    EndMode2D();

    // the HUD does not scroll with the camera.
    DrawRectangle(0, 0, SCENE_WIDTH, 73, ColorFromHex("#131b2a"));
    DrawRectangleLines(8, 8, SCENE_WIDTH - 16, 56, ColorFromHex("#aa9976"));
    std::string label = "FLOOR " + std::to_string(mLevel) + "/3    LIVES " +
                        std::to_string(lives) + "    HEALTH " + std::to_string(mHealth) +
                        "/5    MANA " + std::to_string((int)mMana);
    DrawText(label.c_str(), 22, 16, 26, ColorFromHex("#f7e5c9"));
    if (mHealth <= 2)
        DrawText("CURSE ACTIVE", 895, 16, 23, ColorFromHex("#f49dcf"));
    std::string kills = "ENEMIES " + std::to_string(mDefeated) + "/" +
                        std::to_string(mSpawnGoal);
    DrawText(kills.c_str(), 22, 44, 20, ColorFromHex("#8ae4c8"));
    std::string elapsed = "TIME " + std::to_string((int)mElapsed / 60) + ":" +
        ((int)mElapsed % 60 < 10 ? "0" : "") + std::to_string((int)mElapsed % 60);
    DrawText(elapsed.c_str(), 744, 44, 20, ColorFromHex("#bce3d6"));
    if (mProgress)
    {
        std::string points = "POINTS " + std::to_string(mProgress->score);
        DrawText(points.c_str(), 944, 43, 20, ColorFromHex("#ffe2a0"));
    }
    DrawText("WASD MOVE | SPACE SLASH | E MAGIC | R RESTART | HOLD F3 COLLIDERS | Q QUIT",
             16, SCENE_HEIGHT - 30, 18, WHITE);
    if (mLevel == 3 && mBoss && mBoss->isActive())
    {
        DrawRectangle(390, 85, 420, 25, ColorFromHex("#310f27"));
        DrawRectangle(394, 89, (int)(412.0f * mBossHealth / mBossMaxHealth),
                      17, ColorFromHex("#ec4664"));
        drawCentered("CURSED ARCHIVIST", 113, 20, ColorFromHex("#ffbbc0"));
    }
    else if (floorCleared())
        drawCentered("FLYING OBELISK ACTIVE - ENTER THE GREEN RUNE", 93, 23, GREEN);
    else if (mLevel == 3 && mDefeated >= mSpawnGoal)
        drawCentered("FINAL BOSS - DEFEAT THE CURSED ARCHIVIST", 125, 21, GOLD);
    else if (mElapsed < 4.0f)
        drawCentered("SHELVES AND TABLES BLOCK MOVEMENT AND SPELLS", 96, 23, GOLD);

    if (mProgress && mProgress->choosing)
    {
        DrawRectangle(0, 0, SCENE_WIDTH, SCENE_HEIGHT, Color{ 4, 4, 19, 225 });
        drawCentered("THE ARCHIVE REWARDS YOUR POWER", 111, 35, ColorFromHex("#f1d4ff"));
        std::string score = "POINTS: " + std::to_string(mProgress->score) +
                            "    CHOOSE ONE UPGRADE";
        drawCentered(score.c_str(), 163, 23, ColorFromHex("#ffdc83"));
        const char *names[3] = { "BERSERK", "POISON", "LIGHTNING" };
        const char *descriptions[3] = { "STRONGER + FASTER SLASH", "SPELLS APPLY POISON", "EXTRA MAGIC BOLT" };
        const char *symbols[3] = { "!", "+", "*" };
        const Color tones[3] = {
            ColorFromHex("#e57b80"), ColorFromHex("#7ce5a6"), ColorFromHex("#8ec8ff")
        };
        for (int i = 0; i < 3; i++)
        {
            int x = 187 + 282 * i;
            DrawRectangle(x, 221, 260, 281, ColorFromHex("#251238"));
            DrawRectangleLines(x, 221, 260, 281, tones[i]);
            DrawCircle(x + 130, 345, 80, ColorFromHex("#4d216c"));
            DrawCircleLines(x + 130, 345, 81, tones[i]);
            if (mPowerupIcons[i].id != 0)
            {
                // Center the transparent icon inside the power-up card.
                DrawTexturePro(mPowerupIcons[i],
                    { 0.0f, 0.0f,
                      (float)mPowerupIcons[i].width,
                      (float)mPowerupIcons[i].height },
                    { (float)x + 130.0f, 345.0f, 156.0f, 156.0f },
                    { 78.0f, 78.0f }, 0.0f, WHITE);
            }
            else
            {
                // Keep a visible fallback if a texture file is missing.
                DrawText(symbols[i], x + 117, 300, 83, tones[i]);
            }
            DrawText(names[i], x + (260 - MeasureText(names[i], 29))/2,
                     244, 29, WHITE);
            DrawText(descriptions[i], x + (260 - MeasureText(descriptions[i], 15))/2,
                     433, 15, ColorFromHex("#ded7ee"));
            std::string select = mProgress->unlocked[i] ? "ALREADY OWNED" :
                "PRESS " + std::to_string(i + 1) + " OR CLICK";
            DrawText(select.c_str(), x + (260 - MeasureText(select.c_str(), 18))/2,
                     468, 18, mProgress->unlocked[i] ? GRAY : GOLD);
        }
        drawCentered("THE GAME IS PAUSED UNTIL YOU CHOOSE", 545, 21, WHITE);
    }
}
