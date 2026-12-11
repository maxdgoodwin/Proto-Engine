#include "Event.hpp"

Event::Event(std::string eName, int id, int paramNum, eventPacket *eventPacks, int64_t time) {
    std::strncpy(this->name, eName.c_str(), sizeof(this->name) - 1);
    this->raiserID = id;
    this->timeNS = time;
    for (int i = 0; i < paramNum; i++) {
        this->parameters[eventPacks[i].paramName] = eventPacks[i].val;
    }
}