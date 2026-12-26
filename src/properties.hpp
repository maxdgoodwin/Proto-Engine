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

enum CollisionLayers {
    One       = 1u << 0,
    Two       = 1u << 1,
    Three     = 1u << 2,
    Four      = 1u << 3,
    Five      = 1u << 4,
    Six       = 1u << 5,
    Seven     = 1u << 6,
    Eight     = 1u << 7,
    Nine      = 1u << 8,
    Ten       = 1u << 9,
    Eleven    = 1u << 10,
    Twelve    = 1u << 11,
    Thirteen  = 1u << 12,
    Fourteen  = 1u << 13,
    Fifteen   = 1u << 14,
    Sixteen   = 1u << 15,
    Seventeen = 1u << 16,
    Eighteen  = 1u << 17,
    Nineteen  = 1u << 18,
    Twenty    = 1u << 19,
    TwentyOne = 1u << 20,
    TwentyTwo = 1u << 21,
    TwentyThree = 1u << 22,
    TwentyFour  = 1u << 23,
    TwentyFive  = 1u << 24,
    TwentySix   = 1u << 25,
    TwentySeven = 1u << 26,
    TwentyEight = 1u << 27,
    TwentyNine  = 1u << 28,
    Thirty      = 1u << 29,
    ThirtyOne   = 1u << 30,
    ThirtyTwo   = 1u << 31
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
    CollisionLayer, // a bitwise representation of all the layers thiss object exists on

    // INT
    CollisionMask, // bitwise representation of the collision layer this object reacts to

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

    // INT
    CurrentFloor,

    // VECTOR2D
    LastWall,

    // VECTOR2D
    DesiredDirection,

    // Add any entries above this, its a dummy value to reflect how many possible property types there are
    NumberOfProperties
};

const int numberOfPropertyTypes = PropertyType::NumberOfProperties;

class Properties {
    private:

        std::mutex mtx;

        /**
         * custom memory buffer for holding the propertyValues of the objects
         */
        CustomAllocator propertyAllocator;
        
        /**
         * custom memory buffers for holding integer IDs of objects
         */
        std::vector<CustomAllocator*> idAllocators;

        /* Property Registry
            * This map stores entries for all properties available in the game
            and which objects have that property
            * the integer pointer addresses the beginning of an integer array containing all of the IDs
            associated with that property
        */
        std::map<PropertyType, int*> propertyRegistry;

        /* Property Values
            * This map stores the values for each property per game object that has that property
        */
        std::map<PropertyType, std::map<int, PropertyValue*>> propertyValues;

        /**
         * this value reflects the next ID to be assigned to a game object
         */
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