#pragma once
#include <map>
#include <string>
#include "properties.hpp"

struct eventPacket {
    char paramName[24];
    PropertyValue val;
};

struct inputPacket {
    bool flag;
    int eventListLength;
};

class Event {
    public:
        char name[24];

        //the ID of the object that raised the event
        int raiserID;

        //the time at which this event should be executed
        int64_t timeNS;

        //the parameters of this event
        std::unordered_map<std::string, PropertyValue> parameters;

        Event::Event(std::string eName, int id, int paramNum, eventPacket *eventPacks, int64_t time);

        bool operator<(const Event& other) const {
            return this->timeNS > other.timeNS;
        }
};