#include "physics.h"

float Physics::gravityWeight;

int64_t secondsToNSS(float seconds) {
    return 1000000000 * seconds;
}

std::vector<std::pair<int, int>> pairs;

bool Physics::collisionCheck(Vector2D posA, Vector2D posB, Vector2D sizeA, Vector2D sizeB) {
    float aPosX = posA.x;
    float bPosX = posB.x;
    float aPosY = posA.y;
    float bPosY = posB.y;
    float aDimX = sizeA.x;
    float bDimX = sizeB.x;
    float aDimY = sizeA.y;
    float bDimY = sizeB.y;

    //get the minimum and maximum coordinate values for the x-axis
    float aMinX = aPosX;
    float bMinX = bPosX;
    float aMaxX = aPosX + aDimX;
    float bMaxX = bPosX + bDimX;

    //get the minimum and maximum coordinate values for the y-axis
    float aMinY = aPosY + aDimY;
    float bMinY = bPosY + bDimY;
    float aMaxY = aPosY;
    float bMaxY = bPosY;

    return aMinX <= bMaxX && aMaxX >= bMinX && aMinY >= bMaxY && aMaxY <= bMinY;
}

void Physics::collisionProcess(Properties& props, EventManager& eManager) {
    //use the prevpos map because stationary objects will be excluded
    int length = 0;
    const int* collisionRegistry = props.GetRegistryPointer(PropertyType::CollideReactive, &length);
    for (int i = 0; i < length; i++) {
        int ID = collisionRegistry[i];
        if (ID >= 0) {
            Vector2D pos = props.GetProperty<Vector2D>(PropertyType::Position, ID);
            Vector2D prevPos = props.GetProperty<Vector2D>(PropertyType::PrevPosition, ID);
            //if the entity has not moved since the last physics update do not check for collisions
            if ((pos.x != prevPos.x || pos.y != prevPos.y)) {
                //now we must use the position map because stationary objects can be collided with
                const std::map<int, PropertyValue*> posMap = props.GetPropertyValueMap(PropertyType::Position);
                for (const auto& [otherID, otherPropVal] : posMap) {
                    //if the elements are not the same and their collision boxes intersect
                    Vector2D otherPos = std::get<Vector2D>(*otherPropVal);
                    Vector2D iSize = props.GetProperty<Vector2D>(PropertyType::WorldSize, ID);
                    if (props.PropertyMapContains(PropertyType::WorldSize, otherID)) {
                        Vector2D jSize = props.GetProperty<Vector2D>(PropertyType::WorldSize, otherID);
                        if (ID != otherID && collisionCheck(pos, otherPos, iSize, jSize)) {
                            // call the collide function in both entities
                            eventPacket eP = {"Other ID", otherID};
                            eventPacket eP2 = {"Other ID", ID};
                            eManager.queueEvent(Event("OnCollide", ID, 1, &eP, SDL_GetTicksNS()));
                            if (props.PropertyMapContains(PropertyType::CollideReactive, otherID)) {
                                eManager.queueEvent(Event("OnCollide", otherID, 1, &eP2, SDL_GetTicksNS()));
                            }
                        }
                    }
                }
            }
        }
    }
}