#include "SpriteMap.hpp"

//zero is reserved for objects with no sprite but are still drawn
std::map<int, spriteData> spriteMap = {{1, {{480, 640}, "./media/spritesheet.png", {7, 5}, {true, true}}}};