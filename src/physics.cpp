#include "physics.h"

float Physics::gravityWeight;

struct PairHash {
    std::size_t operator()(const std::pair<int, int>& p) const noexcept {
        // Combines two 32-bit ints into one unique 64-bit integer
        uint64_t combined = (static_cast<uint64_t>(static_cast<uint32_t>(p.first)) << 32) |
                             static_cast<uint32_t>(p.second);
        return std::hash<uint64_t>{}(combined);
    }
};

/**
 * vector to contain all collisions from the current and last process iteration
 */
std::unordered_set<std::pair<int, int>, PairHash> collisionPairs;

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

class QuadTree {

    private:
        uint32_t splitThreshold;
        uint32_t maxBranchDepth;
        std::vector<std::pair<int, std::pair<Vector2D, Vector2D>>> objectsToSort;
        std::vector<int> objectsWithin;
        uint32_t currentBranchDepth;
        QuadTree* children[4];
        uint8_t childrenSize;
        Vector2D position;
        Vector2D size;

    public:
        QuadTree(const QuadTree&) = delete;
        QuadTree& operator=(const QuadTree&) = delete;

        QuadTree(uint32_t splitThreshold, uint32_t maxBranchDepth, uint32_t currentBranchDepth, Vector2D pos, Vector2D size): 
            splitThreshold(splitThreshold), maxBranchDepth(maxBranchDepth), currentBranchDepth(currentBranchDepth),
            children{nullptr, nullptr, nullptr, nullptr}, childrenSize(0), position(pos), size(size) {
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
                for (auto child : children) {
                    if (child != nullptr) {
                        child->getObjectsToSortVector().clear();
                    }
                }
                for (const auto& [ID, posAndSize] : objectsToSort) {
                    Vector2D gameObjPos = posAndSize.first;
                    Vector2D gameObjSize = posAndSize.second;
                    if (Physics::collisionCheck(gameObjPos, position, gameObjSize, size / 2)) {
                        if (children[0] == nullptr) {
                            children[0] = new QuadTree(splitThreshold, maxBranchDepth, currentBranchDepth + 1, position, size / 2);
                            childrenSize++;
                        }
                        children[0]->getObjectsToSortVector().emplace_back(std::pair{ID, std::pair{gameObjPos, gameObjSize}});
                    }
                    if (Physics::collisionCheck(gameObjPos, Vector2D{position.x + size.x / 2, position.y}, gameObjSize, size / 2)) {
                        if (children[1] == nullptr) {
                            children[1] = new QuadTree(splitThreshold, maxBranchDepth, currentBranchDepth + 1, 
                                Vector2D{position.x + size.x / 2, position.y}, size / 2);
                            childrenSize++;
                        }
                        children[1]->getObjectsToSortVector().emplace_back(std::pair{ID, std::pair{gameObjPos, gameObjSize}});
                    }
                    if (Physics::collisionCheck(gameObjPos, Vector2D{position.x, position.y + size.y / 2}, gameObjSize, size / 2)) {
                        if (children[2] == nullptr) {
                            children[2] = new QuadTree(splitThreshold, maxBranchDepth, currentBranchDepth + 1, 
                            Vector2D{position.x, position.y + size.y / 2}, size / 2);
                            childrenSize++;
                        }
                        children[2]->getObjectsToSortVector().emplace_back(std::pair{ID, std::pair{gameObjPos, gameObjSize}});
                    }
                    if (Physics::collisionCheck(gameObjPos, Vector2D{position.x + size.x / 2, position.y + size.y / 2}, gameObjSize, size / 2)) {
                        
                        if (children[3] == nullptr) {
                            children[3] = new QuadTree(splitThreshold, maxBranchDepth, currentBranchDepth + 1, 
                            Vector2D{position.x + size.x / 2, position.y + size.y / 2}, size / 2);
                            childrenSize++;
                        }
                        children[3]->getObjectsToSortVector().emplace_back(std::pair{ID, std::pair{gameObjPos, gameObjSize}});
                    }
                }
                for (auto child : children) {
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
                for (const auto& objects : objectsToSort) {
                    objectsWithin.emplace_back(objects.first);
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
};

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
                            eManager.queueEvent(Event("CollisionEvent", ID, 1, &eP, SDL_GetTicksNS()));
                            if (props.PropertyMapContains(PropertyType::CollideReactive, otherID)) {
                                eManager.queueEvent(Event("CollisionEvent", otherID, 1, &eP2, SDL_GetTicksNS()));
                            }
                        }
                    }
                }
            }
        }
    }
}