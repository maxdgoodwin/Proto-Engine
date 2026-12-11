#include "EventManager.hpp"

void EventManager::subscribe(const std::string& eventName, Handler handler, int ID) {
    std::lock_guard<std::mutex> lock(mtx);
    listeners[eventName][ID] = handler;
}

/*
subscribe for object creation that exists inside of events
*/
void EventManager::deferSubscribe(const std::string& eventName, Handler handler, int ID) {
    std::lock_guard<std::mutex> lock(deferredMtx);
    deferredSubscriptionQueue.push({{eventName, handler}, ID});
    deferredMtx.unlock();
}

void EventManager::queueEvent(Event& e) {
    std::lock_guard<std::mutex> lock(mtx);
    eventQueue.push(e);
}

void EventManager::deferQueueEvent(Event& e) {
    std::lock_guard<std::mutex> lock(deferredMtx);
    deferredEventQueue.push(e);
}

void EventManager::unsubscribeObject(int id) {
    std::lock_guard<std::mutex> lock(mtx);
    for (auto& eventName: listeners) {
        eventName.second.erase(id);
    }
    std::queue<Event> tempQueue;
    //remove any of its active events in the queue
    int eventsToProcess = eventQueue.size();
    while (!eventQueue.empty()) {
        Event e = eventQueue.top();
        eventQueue.pop();
        if (e.raiserID != id) {
            tempQueue.push(e);
        }
    }
    while (!tempQueue.empty()) {
        Event e = tempQueue.front();
        tempQueue.pop();
        eventQueue.push(e);
    }
    std::lock_guard<std::mutex> dLock(deferredMtx);
    int deferredEventsSize = deferredEventQueue.size();
    for (int i = 0; i < deferredEventsSize; i++) {
        Event e = deferredEventQueue.front();
        deferredEventQueue.pop();
        if (e.raiserID != id) {
            deferredEventQueue.push(e);
        }
    }
}

void EventManager::unsubscribeHandler(int id, std::string eventName) {
    std::lock_guard<std::mutex> lock(mtx);
    listeners[eventName].erase(id);
}

void EventManager::processEvents(uint64_t time) {
    //empty all events queued from the last frame
    deferredMtx.lock();
    while (!deferredEventQueue.empty()) {
        Event e = deferredEventQueue.front();
        deferredEventQueue.pop();
        queueEvent(e);
    }
    deferredMtx.unlock();
    // 1. Get the number of events *currently* in the queue.
    mtx.lock();
    int eventsToProcess = eventQueue.size();
    for (int i = 0; i < eventsToProcess; i++) {
        // Get the event from the front of the queue
        if (eventQueue.size() > 0) {
            Event e = eventQueue.top();
            eventQueue.pop(); // Remove it
            if(!(e.timeNS > time)){
                auto it = listeners.find(e.name);
                if (it != listeners.end()) {
                    auto a = it->second;
                    a[e.raiserID](e);
                }
            } else {
                //if it's not time for the event in the front then it's not time for the ones behind it
                eventQueue.push(e);
                break;
            }
        }
    }
    mtx.unlock();
    while (!deferredSubscriptionQueue.empty()) {
        auto deferredSub = deferredSubscriptionQueue.front();
        deferredSubscriptionQueue.pop();
        subscribe(deferredSub.first.eventName, deferredSub.first.handlerFunction, deferredSub.second);
    }
}