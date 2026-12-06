#include "Map.h"

// the uploaded art is 1672 x 941 pixels. It is drawn at 1.5 times
// its original size so the camera can follow the wizard around it.
// all collision measurements below use ORIGINAL image pixels.
constexpr float ROOM_SCALE = 1.5f;

struct FurnitureBox
{
    float left, top, right, bottom;
};

// brown library: two top bookcases, six main shelves, side cabinets,
// reading tables, and furniture near the bottom entrance.
static const FurnitureBox BROWN_FURNITURE[] = {
    { 276, 164, 564, 296 }, { 1084, 165, 1396, 297 },
    { 476, 328, 735, 477 }, { 919, 331, 1173, 479 },
    { 153, 405, 372, 550 }, { 1300, 402, 1518, 548 },
    { 476, 530, 735, 676 }, { 920, 532, 1175, 677 },
    { 51, 562, 117, 776 }, { 1551, 564, 1614, 775 },
    { 73, 294, 211, 391 }, { 157, 603, 333, 732 },
    { 419, 734, 627, 845 }, { 1050, 728, 1244, 847 },
    { 1313, 604, 1489, 733 }
};

// blue library: its shelves and tables have a different arrangement.
static const FurnitureBox BLUE_FURNITURE[] = {
    { 27, 116, 150, 270 }, { 1527, 108, 1643, 269 },
    { 411, 187, 649, 322 }, { 1014, 185, 1253, 323 },
    { 460, 365, 708, 531 }, { 966, 362, 1205, 530 },
    { 205, 455, 392, 592 }, { 1276, 458, 1490, 590 },
    { 464, 594, 676, 746 }, { 1003, 592, 1201, 754 },
    { 324, 758, 472, 888 }, { 1213, 751, 1358, 876 },
    { 164, 289, 348, 420 }, { 1375, 287, 1552, 416 },
    { 186, 611, 350, 755 }, { 1371, 608, 1550, 754 }
};

// final red library: four shelving groups surround the central rune.
static const FurnitureBox RED_FURNITURE[] = {
    { 380, 202, 665, 366 }, { 1049, 203, 1299, 370 },
    { 33, 397, 296, 557 }, { 380, 404, 656, 574 },
    { 1035, 403, 1290, 571 }, { 1360, 394, 1632, 557 },
    { 382, 601, 666, 783 }, { 1011, 602, 1284, 781 },
    { 291, 793, 478, 890 }, { 1212, 789, 1387, 888 },
    { 87, 206, 274, 333 }, { 1397, 210, 1548, 326 },
    { 99, 628, 294, 770 }, { 1393, 630, 1553, 759 },
    { 48, 561, 119, 642 }
};

Map::Map() {}
Map::~Map() { clear(); }

void Map::clear()
{
    if (mReady)
    {
        UnloadTexture(mBackground);
        UnloadTexture(mPortal);
    }
    mCount = 0;
    mReady = false;
}

void Map::addCollider(float x1, float y1, float x2, float y2)
{
    if (mCount >= MAX_BLOCKS) return;
    Entity &obstacle = mColliders[mCount++];
    obstacle.setPosition({ (x1 + x2) * ROOM_SCALE / 2.0f,
                           (y1 + y2) * ROOM_SCALE / 2.0f });
    obstacle.setColliderDimensions({ (x2 - x1) * ROOM_SCALE,
                                      (y2 - y1) * ROOM_SCALE });
    obstacle.activate();
}

void Map::initialise(int room)
{
    clear();
    const char *background = room == 1 ? "assets/game/library_brown.png" :
                             (room == 2 ? "assets/game/library_blue.png" :
                                          "assets/game/library_red.png");
    mBackground = LoadTexture(background);
    mPortal = LoadTexture("assets/game/flying_obelisk.png");
    mReady = true;

    const FurnitureBox *furniture = room == 1 ? BROWN_FURNITURE :
                                     (room == 2 ? BLUE_FURNITURE : RED_FURNITURE);
    int count = room == 1 ? sizeof(BROWN_FURNITURE)/sizeof(BROWN_FURNITURE[0]) :
                (room == 2 ? sizeof(BLUE_FURNITURE)/sizeof(BLUE_FURNITURE[0]) :
                             sizeof(RED_FURNITURE)/sizeof(RED_FURNITURE[0]));

    for (int i = 0; i < count; i++)
        addCollider(furniture[i].left, furniture[i].top,
                    furniture[i].right, furniture[i].bottom);

    // invisible walls protect the outer edges of the illustrated room.
    // the centre carpet remains open between the shelves.
    addCollider(0, 0, 68, 941);       // left wall
    addCollider(1603, 0, 1672, 941); // right wall
    addCollider(0, 0, 1672, 201);    // top wall and statue
    addCollider(0, 857, 1672, 941);  // bottom edge
}

bool Map::pointBlocked(Vector2 p, float padding) const
{
    if (p.x < 0.0f || p.x > WORLD_WIDTH ||
        p.y < 0.0f || p.y > WORLD_HEIGHT) return true;

    for (int i = 0; i < mCount; i++)
    {
        Vector2 c = mColliders[i].getPosition();
        Vector2 s = mColliders[i].getColliderDimensions();
        if (fabs(p.x - c.x) < s.x / 2.0f + padding &&
            fabs(p.y - c.y) < s.y / 2.0f + padding) return true;
    }
    return false;
}

void Map::render()
{
    if (!mReady) return;
    // the uploaded art already contains the shelves and reading tables.
    // do not draw replacement sprites on top of those objects.
    DrawTexturePro(mBackground,
        { 0.0f, 0.0f, (float)mBackground.width, (float)mBackground.height },
        { 0.0f, 0.0f, (float)WORLD_WIDTH, (float)WORLD_HEIGHT },
        { 0.0f, 0.0f }, 0.0f, WHITE);

    Vector2 exit = getExit();
    // the floating obelisk marks the next floor. The texture is replaceable.
    DrawTexturePro(mPortal,
        { 0.0f, 0.0f, (float)mPortal.width, (float)mPortal.height },
        { exit.x, exit.y, 92.0f, 112.0f },
        { 46.0f, 56.0f }, 0.0f, WHITE);

    // hold F3 while playing to inspect all table/shelf collision boxes.
    if (IsKeyDown(KEY_F3))
    {
        for (int i = 0; i < mCount; i++)
        {
            Vector2 p = mColliders[i].getPosition();
            Vector2 s = mColliders[i].getColliderDimensions();
            DrawRectangle((int)(p.x-s.x/2), (int)(p.y-s.y/2),
                           (int)s.x, (int)s.y, Color{ 255, 35, 45, 55 });
            DrawRectangleLines((int)(p.x-s.x/2), (int)(p.y-s.y/2),
                                (int)s.x, (int)s.y, RED);
        }
    }
}
