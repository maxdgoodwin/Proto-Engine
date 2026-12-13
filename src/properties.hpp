#pragma once
#include <variant>
#include <SDL3/SDL.h>
#include <functional>
#include <mutex>
#include "typedefs.hpp"
#include <map>
#include "CustomAllocator.hpp"

enum ColliderShape {
    Circle,
    Square
};

using PropertyValue = std::variant<
    bool,
    int,
    float,
    bool *,
    double,
    Vector2D,
    FrameData,
    ColliderShape
>;

enum PropertyType {
    // VECTOR2D
    Position, // stores an ordered pair for the x and y position

    // VECTOR2D
    PrevPosition, // stores an ordered pair for the x and y position

    // VECTOR2D
    Velocity, // stores a Vector2D representing the velocity of an object

    // VECTOR2D
    Acceleration, // stores a Vector2D representing the acceleration of an object

    // VECTOR2D
    WorldSize, // stores a Vector2D of width then height for the space an object occupies in the world

    // VECTOR2D
    SpriteSize, // stores a Vector2D of width then height for the size of a sprite's frame

    // BOOL
    PhysicsReactive, //stat that tracks if an object reacts to physics

    // BOOL
    CollideReactive, //stat that tracks if an object has a collision function

    // BOOL
    Updates, //stat that tracks if an object has an update function

    // INT
    Team, // which team a game object belongs to. 0 is reserved for neutral objects

    // INT
    Health, // the health value of the object

    // BOOL
    Alive, //tracks if the object is alive to prevent multiple death events being triggered

    // BOOL
    Animated, //stat that tracks if an object is animated

    // INT
    FrameRate,

    // FRAME DATA
    FrameInfo,

    // INT
    Sprite,

    // COLLIDER SHAPE
    CollisionShape,

    // BOOL
    MovedLastFrame,

    // Add any entries above this, its a dummy value to reflect how many possible property types there are
    NumberOfProperties
};

/*
MAKE SURE YOU UPDATE THIS TO REFLECT THE NUMBER OF PROPERTIES SUPPORTED
*/
const int numberOfPropertyTypes = PropertyType::NumberOfProperties;

class Properties {
    private:

        std::mutex mtx;

        CustomAllocator propertyAllocator;
        
        std::vector<CustomAllocator*> idAllocators;

        /* Property Registry
            * This map stores the properties available in the game
            and which objects have that property
            * the integer vector is a list of all the gameIds with that
            property
        */
        std::map<PropertyType, int*> propertyRegistry;

        /* Property Values
            * This map stores the values for each property per game object that has that property
        */
        std::map<PropertyType, std::map<int, PropertyValue*>> propertyValues;

        int gameObjIdx = 0;
    
    public:

        Properties(int initLength);

        ~Properties();

        template <typename T>
        T& GetProperty(const PropertyType propertyName, const int gameId) {
            std::lock_guard<std::mutex> lock(mtx);
            return std::get<T>(*propertyValues[propertyName][gameId]);
        }

        template <typename T>
        void SetProperty(const PropertyType propertyName, const int gameId, const T& value) {
            std::lock_guard<std::mutex> lock(mtx);
            *propertyValues[propertyName][gameId] = value;
        }

        bool PropertyMapContains(const PropertyType propertyName, const int gameId);

        const std::map<int, PropertyValue*>& GetPropertyValueMap(const PropertyType propertyName);

        int GetPropertyMapSize(const PropertyType propertyName);

        int GetGameObjIdx();

        const int* GetRegistryPointer(const PropertyType propertyName, int* length);

        int CreateGameObj(std::pair<PropertyType, PropertyValue>* propList, int propListSize);

        void addToRegistryOnly(PropertyType propType, int ID);

        bool DestroyGameObj(int objID);
};