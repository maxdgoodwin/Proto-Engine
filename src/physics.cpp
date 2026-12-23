#include "physics.h"

float Physics::gravityWeight;

uint64_t makePairKey(int a, int b) {
    if (a > b) {
        std::swap(a, b);
    }
    return (static_cast<uint64_t>(static_cast<uint32_t>(a)) << 32) | static_cast<uint32_t>(b);
}

int getPairKeyVal(bool first, uint64_t pairKey) {
    return pairKey >> (32 * first);
}

//set that contain all collisions from the last process iteration
std::unordered_set<uint64_t> lastFrameCollisionPairs;

//set that contain all collisions from the current process iteration
std::unordered_set<uint64_t> currentFrameCollisionPairs;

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

uint32_t splitThreshold;
uint32_t maxBranchDepth;

class QuadTree {
    private:
        std::vector<std::pair<int, std::pair<Vector2D, Vector2D>>> objectsToSort;
        std::vector<std::pair<int, std::pair<Vector2D, Vector2D>>> objectsWithin;
        uint32_t currentBranchDepth;
        QuadTree* children[4];
        uint8_t childrenSize;
        Vector2D position;
        Vector2D size;

    public:
        QuadTree(const QuadTree&) = delete;
        QuadTree& operator=(const QuadTree&) = delete;

        QuadTree(uint32_t currentBranchDepth, Vector2D pos, Vector2D size): 
            currentBranchDepth(currentBranchDepth), children{nullptr, nullptr, nullptr, nullptr}, 
            childrenSize(0), position(pos), size(size) {
                objectsWithin.reserve(splitThreshold);
        }

        ~QuadTree() {
            for (int i = 0; i < 4; i++) {
                delete children[i];
            }
        }

        std::vector<std::pair<int, std::pair<Vector2D, Vector2D>>>& getObjectsToSortVector() {
            return objectsToSort;
        }

        void fillTree() {
            objectsWithin.clear();
            if (objectsToSort.size() > splitThreshold && currentBranchDepth < maxBranchDepth) {
                for (auto& child : children) {
                    if (child != nullptr) {
                        child->getObjectsToSortVector().clear();
                    }
                }
                for (const auto& [ID, posAndSize] : objectsToSort) {
                    Vector2D gameObjPos = posAndSize.first;
                    Vector2D gameObjSize = posAndSize.second;
                    if (Physics::collisionCheck(gameObjPos, position, gameObjSize, size / 2)) {
                        if (children[0] == nullptr) {
                            children[0] = new QuadTree(currentBranchDepth + 1, position, size / 2);
                            childrenSize++;
                        }
                        children[0]->getObjectsToSortVector().emplace_back(std::pair{ID, std::pair{gameObjPos, gameObjSize}});
                    }
                    if (Physics::collisionCheck(gameObjPos, Vector2D{position.x + size.x / 2, position.y}, gameObjSize, size / 2)) {
                        if (children[1] == nullptr) {
                            children[1] = new QuadTree(currentBranchDepth + 1, 
                                Vector2D{position.x + size.x / 2, position.y}, size / 2);
                            childrenSize++;
                        }
                        children[1]->getObjectsToSortVector().emplace_back(std::pair{ID, std::pair{gameObjPos, gameObjSize}});
                    }
                    if (Physics::collisionCheck(gameObjPos, Vector2D{position.x, position.y + size.y / 2}, gameObjSize, size / 2)) {
                        if (children[2] == nullptr) {
                            children[2] = new QuadTree(currentBranchDepth + 1, 
                            Vector2D{position.x, position.y + size.y / 2}, size / 2);
                            childrenSize++;
                        }
                        children[2]->getObjectsToSortVector().emplace_back(std::pair{ID, std::pair{gameObjPos, gameObjSize}});
                    }
                    if (Physics::collisionCheck(gameObjPos, Vector2D{position.x + size.x / 2, position.y + size.y / 2}, gameObjSize, size / 2)) {
                        
                        if (children[3] == nullptr) {
                            children[3] = new QuadTree(currentBranchDepth + 1, 
                            Vector2D{position.x + size.x / 2, position.y + size.y / 2}, size / 2);
                            childrenSize++;
                        }
                        children[3]->getObjectsToSortVector().emplace_back(std::pair{ID, std::pair{gameObjPos, gameObjSize}});
                    }
                }
                for (auto& child : children) {
                    if (child != nullptr) {
                        child->fillTree();
                    }
                }
            }
            else {
                for (int i = 0; i < 4; i++) {
                    if (children[i] != nullptr) {
                        delete children[i];
                        children[i] = nullptr;
                        childrenSize--;
                    }
                }
                for (const auto& object : objectsToSort) {
                    objectsWithin.emplace_back(object);
                }
            }
        }

        bool cullBranches () {
            for (int i = 0; i < 4; i++) {
                if (children[i] != nullptr) {
                    if (children[i]->cullBranches()) {
                        delete children[i];
                        children[i] = nullptr;
                        childrenSize--;
                    }
                }
            }
            return objectsWithin.empty() && childrenSize < 1;
        }

        void setCollisions(Properties& props, EventManager& eManager, double dt, int64_t globalTime) {
            for (int i = 0; i < 4; i++) {
                if (children[i] != nullptr) {
                    children[i]->setCollisions(props, eManager, dt, globalTime);
                }
            }
            for (auto& gameObj: objectsWithin) {
                if (props.PropertyMapContains(PropertyType::MovedLastFrame, gameObj.first) && 
                    props.GetProperty<bool>(PropertyType::MovedLastFrame, gameObj.first)) {
                    for (auto& otherGameObj: objectsWithin) {
                        if (gameObj.first != otherGameObj.first && Physics::collisionCheck(gameObj.second.first, otherGameObj.second.first, 
                            gameObj.second.second, otherGameObj.second.second)) {
                            uint64_t pairKey = makePairKey(gameObj.first, otherGameObj.first);
                            currentFrameCollisionPairs.insert(pairKey);
                            //check if this is a new collision
                            if (lastFrameCollisionPairs.insert(pairKey).second) {
                                //checks that the game object has a collision function and that it reacts to the colliding
                                //object's collision layer
                                if (props.PropertyMapContains(PropertyType::CollideReactive, gameObj.first) 
                                && (props.GetProperty<int>(PropertyType::CollisionMask, gameObj.first) & 
                                props.GetProperty<int>(PropertyType::CollisionLayer, otherGameObj.first) != 0)) {
                                    std::vector<eventPacket> eventProperties;
                                    eventProperties.emplace_back(eventPacket{"Other ID", otherGameObj.first});
                                    eventProperties.emplace_back(eventPacket{"Delta Time", dt});
                                    if (props.PropertyMapContains(PropertyType::PrevPosition, gameObj.first)) {
                                        eventProperties.emplace_back(eventPacket{"PrevPos", 
                                            props.GetProperty<Vector2D>(PropertyType::PrevPosition, gameObj.first)});
                                    }
                                    eManager.queueEvent(
                                        Event("CollisionEvent", gameObj.first, eventProperties.size(), eventProperties.data(), globalTime));
                                }
                                //same here
                                if (props.PropertyMapContains(PropertyType::CollideReactive, otherGameObj.first)
                                && (props.GetProperty<int>(PropertyType::CollisionMask, otherGameObj.first) & 
                                props.GetProperty<int>(PropertyType::CollisionLayer, gameObj.first) != 0)) {
                                    std::vector<eventPacket> eventProperties;
                                    eventProperties.emplace_back(eventPacket{"Other ID", gameObj.first});
                                    eventProperties.emplace_back(eventPacket{"Delta Time", dt});
                                    if (props.PropertyMapContains(PropertyType::PrevPosition, gameObj.first)) {
                                        eventProperties.emplace_back(eventPacket{"PrevPos", 
                                            props.GetProperty<Vector2D>(PropertyType::PrevPosition, otherGameObj.first)});
                                    }
                                    eManager.queueEvent(
                                        Event("CollisionEvent", otherGameObj.first, eventProperties.size(), eventProperties.data(), globalTime));
                                }
                            }
                        }
                    }
                }
            }
        }
};

QuadTree collisionQuadTreeRoot(0, Vector2D{0, 0}, Vector2D{1920, 1080});

void Physics::clearACollision(int idA, int idB) {
    lastFrameCollisionPairs.erase(makePairKey(idA, idB));
}

void Physics::collisionProcess(Properties& props, EventManager& eManager, double dt, int64_t globalTime) {
    collisionQuadTreeRoot.getObjectsToSortVector().clear();
    const auto& posMap = props.GetPropertyValueMap(PropertyType::Position);
    for (const auto& [ID, pos] : posMap) {
        if (props.PropertyMapContains(PropertyType::WorldSize, ID)) {
            collisionQuadTreeRoot.getObjectsToSortVector().emplace_back(
                std::pair{ID, std::pair{std::get<Vector2D>(*pos), props.GetProperty<Vector2D>(PropertyType::WorldSize, ID)}});
        }
    }
    collisionQuadTreeRoot.fillTree();
    collisionQuadTreeRoot.cullBranches();
    collisionQuadTreeRoot.setCollisions(props, eManager, dt, globalTime);
    for (auto it = lastFrameCollisionPairs.begin(); it != lastFrameCollisionPairs.end(); ) {
        if (currentFrameCollisionPairs.find(*it) == currentFrameCollisionPairs.end()) {
            int idA = getPairKeyVal(true, *it);
            int idB = getPairKeyVal(false, *it);
            if ((props.PropertyMapContains(PropertyType::MovedLastFrame, idA) && 
                props.GetProperty<bool>(PropertyType::MovedLastFrame, idA)) || 
                (props.PropertyMapContains(PropertyType::MovedLastFrame, idB) && 
                props.GetProperty<bool>(PropertyType::MovedLastFrame, idB))) {

                if (props.PropertyMapContains(PropertyType::CollideReactive, idA)) {
                    eventPacket eP = {"Other ID", idB};
                        eManager.queueEvent(Event("CollisionExit", idA, 1, &eP, globalTime));
                }
                if (props.PropertyMapContains(PropertyType::CollideReactive, idB)) {
                    eventPacket eP2 = {"Other ID", idA};
                        eManager.queueEvent(Event("CollisionExit", idB, 1, &eP2, globalTime));
                }
                it = lastFrameCollisionPairs.erase(it);
            }
            else {
                it++;
            }
        } else {
            it++;
        }
    }
    currentFrameCollisionPairs.clear();
}