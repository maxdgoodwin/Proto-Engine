#pragma once
#include <vector>
#include <unordered_set>
#include "properties.hpp"
#include"EventManager.hpp"

class Physics {
    public:

    //Use these functions to set and get the gravity variable to apply to entities
    static void setGravity(const float gravity) {gravityWeight = gravity;};
    static float getGravity() {return gravityWeight;};
    static bool collisionCheck(Vector2D posA, Vector2D posB, Vector2D sizeA, Vector2D sizeB);
    static void collisionProcess(Properties& props, EventManager& eManager, double dt, int64_t globalTime);
    static void clearACollision(int idA, int idB);
    static void removeObject(int id);

    private:
    static float gravityWeight;
};