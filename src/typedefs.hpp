#pragma once
#include <cstdint>
#include <cmath>

inline int64_t secondsToNS(float seconds) {
    return 1000000000 * seconds;
}

inline int64_t MSToNS(float milliseconds) {
    return 1000000 * milliseconds;
}

struct Vector2D {
    float x;
    float y;

    float magnitude() {
        return std::sqrt(x*x + y*y);
    }

    Vector2D normalized() {
        if (x == 0 && y == 0) {
            return Vector2D{0, 0};
        }
        float mag = std::sqrt(x*x + y*y);
        Vector2D norm = {x/mag, y/mag};
        return norm;
    }

    Vector2D rotate(float rotationRadians) {
        return {x * std::cos(rotationRadians) - y * std::sin(rotationRadians), 
            x * std::sin(rotationRadians) + y * std::cos(rotationRadians)};
    }

    float findDistance(Vector2D a, Vector2D b) {
        return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
    }

    Vector2D operator+(const Vector2D& other) const {
        return {x + other.x, y + other.y};
    }

    Vector2D operator-(const Vector2D& other) const {
        return {x - other.x, y - other.y};
    }

    Vector2D operator*(const float scalar) const {
        return {x * scalar, y * scalar};
    }

    Vector2D operator/(const float scalar) const {
        return {x / scalar, y / scalar};
    }

    Vector2D& operator+=(const Vector2D& other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    Vector2D& operator-=(const Vector2D& other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    Vector2D& operator*=(const float scalar) {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    Vector2D& operator=(const Vector2D& other) {
        x = other.x;
        y = other.y;
        return *this;
    }

    bool operator==(const Vector2D& other) {
        return x == other.x && y == other.y;
    }
};

struct objectRenderData {
    int id;
    Vector2D position;
    Vector2D size;
    int sprite;
    int currentAnimation;
    int currentFrame;
    bool flipped = false;
};

struct FrameData {
    uint16_t currentFrame = 0;
    uint16_t currentAnimation = 0;
    bool readyToQueueNextFrame = true;
    bool flipped = false;
};

struct spriteData {
    Vector2D frameSize;
    char path[64];
    int animationLengths[24];
    bool looping[24];
};

struct ConnectionPacket {
    int sprite;
};