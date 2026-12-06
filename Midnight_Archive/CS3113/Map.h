#ifndef MAP_H
#define MAP_H

#include "Entity.h"

// the three library room images are also the physical level layouts.
// the collision rectangles match the shelves, tables and room walls
// in the user's supplied images. The artwork is not modified.
class Map
{
public:
    static const int MAX_BLOCKS = 32;
    static const int WORLD_WIDTH = 2508;
    static const int WORLD_HEIGHT = 1412;

    Map();
    ~Map();

    void initialise(int room);
    void clear();
    void render();
    bool pointBlocked(Vector2 position, float padding = 8.0f) const;
    Entity *getColliders() { return mColliders; }
    int getCount() const { return mCount; }
    Vector2 getSpawn() const { return { 1254.0f, 1010.0f }; }
    Vector2 getExit() const { return { 1254.0f, 433.0f }; }

private:
    void addCollider(float x1, float y1, float x2, float y2);
    Entity mColliders[MAX_BLOCKS];
    int mCount = 0;
    bool mReady = false;
    Texture2D mBackground = {};
    Texture2D mPortal = {};
};

#endif
