#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include <string>
#include <queue> 
#include "Event.hpp"

using Handler = std::function<void(Event)>;

struct subscriptionData {
    std::string eventName;
    Handler handlerFunction;
};

class EventManager {
public:

    void subscribe(const std::string& eventName, Handler handler, int ID);

    /*
    subscribe for object creation that exists inside of events
    */
    void deferSubscribe(const std::string& eventName, Handler handler, int ID);

    void queueEvent(const Event& e);

    void deferQueueEvent(const Event& e);

    void unsubscribeObject(int id);

    void unsubscribeHandler(int id, std::string eventName);

    void processEvents(uint64_t time);

private:
    std::unordered_map<std::string, std::map<int, Handler>> listeners;
    std::priority_queue<Event> eventQueue;
    std::queue<Event> deferredEventQueue;
    std::queue<std::pair<subscriptionData, int>> deferredSubscriptionQueue;
    std::mutex mtx;
    std::mutex deferredMtx;
};