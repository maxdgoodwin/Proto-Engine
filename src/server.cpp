#pragma once
#include <atomic>
#include <csignal>
#include <zmq.hpp>
#include <SDL3/SDL.h>
#include <iostream>
#include <thread>
#include <string>
#include <chrono>
#include <map>
#include <mutex>
#include <queue>
#include <utility>
#include <random>
#include "typedefs.hpp"
#include "physics.h"
#include "properties.hpp"
#include "EventManager.hpp"
#include "timeline.hpp"
#include "SpriteMap.hpp"

std::mutex mtx;
int serverWaitInterval = 2;
int clientMessageInterval = 4;
std::atomic<bool> running{true};
Timeline global;
Properties props(80);
EventManager eventManager;
std::condition_variable deletedObjects;
std::condition_variable threadsInactive;
std::queue<int> objectsWaitingOnDeletion;
std::atomic<int> activeThreads{0};
float screenResWidth = 1920;
float screenResHeight = 1080;
const float epsilon = 0.5f;

void handleSignal(int) {
    running = false;
}

/**
 * this section is dedicated to event handlers place any new handlers and their
 * behavior in this section to maintain readability
 */

void changeFrame(Event e) {
    int id = e.raiserID;
    FrameData& info = props.GetProperty<FrameData>(PropertyType::FrameInfo, id);
    int animSprite = props.GetProperty<int>(PropertyType::Sprite, id);
    bool loops = spriteMap.at(animSprite).looping[info.currentAnimation];
    // update current frame
    info.currentFrame = (info.currentFrame + 1);
    if (loops) {
        info.currentFrame = info.currentFrame % spriteMap.at(animSprite).animationLengths[info.currentAnimation];
    } else {
        if (info.currentFrame >= spriteMap.at(animSprite).animationLengths[info.currentAnimation]) {
            info.currentFrame = spriteMap.at(animSprite).animationLengths[info.currentAnimation] - 1;
        }
    }
    info.readyToQueueNextFrame = true;
}

void changeAnimation(Event e) {
    int id = e.raiserID;
    FrameData& info = props.GetProperty<FrameData>(PropertyType::FrameInfo, id);
    int newAnim = std::get<int>(e.parameters["New Animation"]);
    int flippedSprite = std::get<int>(e.parameters["Flipped Sprite"]);
    if (flippedSprite == 0 || flippedSprite == 1) {
        info.flipped = flippedSprite;
    }
    info.currentAnimation = newAnim;
    info.currentFrame = 0;
}

void playerCollision(Event e) {
    int id = e.raiserID;
    int otherID = std::get<int>(e.parameters["Other ID"]);
    if (props.PropertyMapContains(PropertyType::PhysicsReactive, otherID)) {
        
    }
    else {
        std::cout << "desired direction: " << props.GetProperty<Vector2D>(PropertyType::DesiredDirection, id).x
        << ", " << props.GetProperty<Vector2D>(PropertyType::DesiredDirection, id).y << std::endl;
        Vector2D vel = props.GetProperty<Vector2D>(PropertyType::Velocity, id);
        Vector2D size = props.GetProperty<Vector2D>(PropertyType::WorldSize, id);
        Vector2D prevPos = std::get<Vector2D>(e.parameters["PrevPos"]);
        Vector2D otherPos = props.GetProperty<Vector2D>(PropertyType::Position, otherID);
        Vector2D otherSize = props.GetProperty<Vector2D>(PropertyType::WorldSize, otherID);
        double dt = std::get<double>(e.parameters["Delta Time"]);
        float xDistance;
        if (vel.x > 0) {
            xDistance = otherPos.x - (prevPos.x + size.x);
        }
        else if (vel.x < 0) {
            xDistance = (otherPos.x + otherSize.x) - prevPos.x;
        }
        else {
            xDistance = 0.0;
        }
        float yDistance;
        if (vel.y > 0) {
            yDistance = otherPos.y - (prevPos.y + size.y);
        }
        else if (vel.y < 0) {
            yDistance = (otherPos.y + otherSize.y) - prevPos.y;
        }
        else {
            yDistance = 0.0;
        }
        float xIntersectTime;
        if (vel.x != 0.0f) {
            xIntersectTime = xDistance / vel.x;
        }
        else {
            xIntersectTime = INFINITY;
        }
        float yIntersectTime;
        if (vel.y != 0.0f) {
            yIntersectTime = yDistance / vel.y;
        }
        else {
            yIntersectTime = INFINITY;
        }
        Vector2D xIntersection = prevPos + vel * xIntersectTime;
        Vector2D yIntersection = prevPos + vel * yIntersectTime;
        std::cout << "x intersect time: " << xIntersectTime << ", " << dt << std::endl;
        std::cout << "y intersect time: " << yIntersectTime << ", " << dt << std::endl;
        bool xIntersects = (vel.x != 0.0f) && (xIntersectTime >= -0.025f && xIntersectTime <= dt + 0.025) &&
                (xIntersection.y + size.y > otherPos.y && xIntersection.y < otherPos.y + otherSize.y);
        bool yIntersects = (vel.y != 0.0f) && (yIntersectTime >= -0.025f && yIntersectTime <= dt + 0.025) &&
                (yIntersection.x + size.x > otherPos.x && yIntersection.x < otherPos.x + otherSize.x);
        if (xIntersects && (!yIntersects || abs(xIntersectTime) < abs(yIntersectTime))) {
            float push = (vel.x > 0) ? -epsilon : epsilon;
            props.SetProperty(PropertyType::Position, id, Vector2D{xIntersection.x + push, prevPos.y + vel.y * float(dt)});
            props.SetProperty(PropertyType::Velocity, id, Vector2D{0.0f, vel.y});
            props.SetProperty(PropertyType::MovedLastFrame, id, true);
            Physics::clearACollision(id, otherID);
            std::cout << "new pos: " << props.GetProperty<Vector2D>(PropertyType::Position, id).x << ", " << props.GetProperty<Vector2D>(PropertyType::Position, id).y << std::endl;
        } else if (yIntersects) {
            float push = (vel.y > 0) ? -epsilon : epsilon;
            props.SetProperty(PropertyType::Velocity, id, Vector2D{vel.x, 0.0f});
            if (vel.y > 0) {
                props.SetProperty(PropertyType::CurrentFloor, id, otherID);
                props.SetProperty(PropertyType::Position, id, Vector2D{prevPos.x + vel.x * float(dt), otherPos.y - size.y});
                std::cout << "floor collision" << std::endl;
            }
            else {
                props.SetProperty(PropertyType::Position, id, Vector2D{prevPos.x + vel.x * float(dt), yIntersection.y + push});
                std::cout << "ceiling collision" << std::endl;
            }
            props.SetProperty(PropertyType::MovedLastFrame, id, true);
        }
        else {
            Vector2D pos = props.GetProperty<Vector2D>(PropertyType::Position, id);
            float pathsOut[4];
            pathsOut[0] = abs((pos.y + size.y) - (otherPos.y));
            pathsOut[1] = abs((pos.y) - (otherPos.y + otherSize.y));
            pathsOut[2] = abs((pos.x) - (otherPos.x + otherSize.x));
            pathsOut[3] = abs((pos.x + size.x) - (otherPos.x));
            float shortestPath = pathsOut[0];
            int idx = 0;
            for (int i = 0; i < 4; i++) {
                if (pathsOut[i] < shortestPath) {
                    shortestPath = pathsOut[i];
                    idx = i;
                }
            }
            switch(idx) {
                case 0:
                    props.SetProperty(PropertyType::Position, id, Vector2D{pos.x, otherPos.y - size.y - epsilon});
                    break;
                case 1:
                    props.SetProperty(PropertyType::Position, id, Vector2D{pos.x, otherPos.y + otherSize.y + epsilon});
                    break;
                case 2:
                    props.SetProperty(PropertyType::Position, id, Vector2D{otherPos.x + otherSize.x + epsilon, pos.y});
                    break;
                case 3:
                    props.SetProperty(PropertyType::Position, id, Vector2D{otherPos.x - size.x - epsilon, pos.y});
                    break;
            }
        }
    }
}

void playerCollisionExit(Event e) {
    int id = e.raiserID;
    int otherID = std::get<int>(e.parameters["Other ID"]);
    if (props.GetProperty<int>(PropertyType::CurrentFloor, id) == otherID) {
        props.SetProperty(PropertyType::CurrentFloor, id, -1);
        std::cout << "lost floor" << std::endl;
    }
    std::cout << "exited" << std::endl;
}

void playerPhysicsUpdate(Event e) {
    int id = e.raiserID;
    Vector2D& pos = props.GetProperty<Vector2D>(PropertyType::Position, id);
    Vector2D& prevPos = props.GetProperty<Vector2D>(PropertyType::PrevPosition, id);
    Vector2D& vel = props.GetProperty<Vector2D>(PropertyType::Velocity, id);
    Vector2D& desiredMove = props.GetProperty<Vector2D>(PropertyType::DesiredDirection, id);
    double dt = std::get<double>(e.parameters["Delta Time"]);
    prevPos = pos;
    if (props.GetProperty<int>(PropertyType::CurrentFloor, id) == -1) {
        vel.y -= Physics::getGravity() * dt;
        pos.y += vel.y * dt;
    }
    else if (desiredMove.y < 0) {
        vel.y = desiredMove.y;
        pos.y += vel.y * dt;
    }
    vel.x = desiredMove.x;
    pos.x += vel.x * dt;
    if (prevPos == pos) {
        props.SetProperty(PropertyType::MovedLastFrame, id, false);
    }
    else {
        props.SetProperty(PropertyType::MovedLastFrame, id, true);
    }
}

void moveRight(Event e) {
    int id = e.raiserID;
    Vector2D& desiredMove = props.GetProperty<Vector2D>(PropertyType::DesiredDirection, id);
    desiredMove.x = 300;
    std::vector<eventPacket> eventProperties;
    eventProperties.emplace_back(eventPacket{"New Animation", 1});
    eventProperties.emplace_back(eventPacket{"Flipped Sprite", int(false)});
    eventManager.deferQueueEvent(Event("ChangeAnimation", id, eventProperties.size(), eventProperties.data(), SDL_GetTicksNS()));
}

void moveLeft(Event e) {
    int id = e.raiserID;
    Vector2D& desiredMove = props.GetProperty<Vector2D>(PropertyType::DesiredDirection, id);
    desiredMove.x = -300;
    std::vector<eventPacket> eventProperties;
    eventProperties.emplace_back(eventPacket{"New Animation", 1});
    eventProperties.emplace_back(eventPacket{"Flipped Sprite", int(true)});
    eventManager.deferQueueEvent(Event("ChangeAnimation", id, eventProperties.size(), eventProperties.data(), SDL_GetTicksNS()));
}

void moveUp(Event e) {
    int id = e.raiserID;
    Vector2D& desiredMove = props.GetProperty<Vector2D>(PropertyType::DesiredDirection, id);
    if (props.GetProperty<int>(PropertyType::CurrentFloor, id) != -1) {
        desiredMove.y = -500;
        std::vector<eventPacket> eventProperties;
        eventProperties.emplace_back(eventPacket{"New Animation", 1});
        eventProperties.emplace_back(eventPacket{"Flipped Sprite", 2});
        eventManager.deferQueueEvent(Event("ChangeAnimation", id, eventProperties.size(), eventProperties.data(), SDL_GetTicksNS()));
    }
}

void releasedRightMovement(Event e) {
    int id = e.raiserID;
    Vector2D& desiredMove = props.GetProperty<Vector2D>(PropertyType::DesiredDirection, id);
    if (desiredMove.x >= 0) {
        desiredMove.x = 0;
    }
    if (desiredMove.x == 0) {
        std::vector<eventPacket> eventProperties;
        eventProperties.emplace_back(eventPacket{"New Animation", 0});
        eventProperties.emplace_back(eventPacket{"Flipped Sprite", 2});
        eventManager.deferQueueEvent(Event("ChangeAnimation", id, eventProperties.size(), eventProperties.data(), SDL_GetTicksNS()));
    }
}

void releasedLeftMovement(Event e) {
    int id = e.raiserID;
    Vector2D& desiredMove = props.GetProperty<Vector2D>(PropertyType::DesiredDirection, id);
    if (desiredMove.x <= 0) {
        desiredMove.x = 0;
    }
    if (desiredMove.x == 0) {
        std::vector<eventPacket> eventProperties;
        eventProperties.emplace_back(eventPacket{"New Animation", 0});
        eventProperties.emplace_back(eventPacket{"Flipped Sprite", 2});
        eventManager.deferQueueEvent(Event("ChangeAnimation", id, eventProperties.size(), eventProperties.data(), SDL_GetTicksNS()));
    }
}

void releasedUpMovement(Event e) {
    int id = e.raiserID;
    Vector2D& desiredMove = props.GetProperty<Vector2D>(PropertyType::DesiredDirection, id);
    desiredMove.y = 0;
    if (desiredMove.y == 0) {
        std::vector<eventPacket> eventProperties;
        eventProperties.emplace_back(eventPacket{"New Animation", 0});
        eventProperties.emplace_back(eventPacket{"Flipped Sprite", 2});
        eventManager.deferQueueEvent(Event("ChangeAnimation", id, eventProperties.size(), eventProperties.data(), SDL_GetTicksNS()));
    }
}

/**
 * end of the Handler functions
 */

int createObj(std::pair<PropertyType, PropertyValue>* propList, int propertyNum,
    subscriptionData* subData, int subNum, bool createdFromEvent) {
    int createdId = props.CreateGameObj(propList, propertyNum);
    //subscribe the object to all its specified handlers
    for (int i = 0; i < subNum; i++) {
        if (subData[i].eventName == "PhysicsEvent") {
            props.addToRegistryOnly(PropertyType::PhysicsReactive, createdId);
        }
        if (subData[i].eventName == "AnimateEvent") {
            props.addToRegistryOnly(PropertyType::Animated, createdId);
        }
        if (subData[i].eventName == "UpdateEvent") {
            props.addToRegistryOnly(PropertyType::Updates, createdId);
        }
        if (createdFromEvent) {
            eventManager.deferSubscribe(subData[i].eventName, subData[i].handlerFunction, createdId);
        }
        else {
            eventManager.subscribe(subData[i].eventName, subData[i].handlerFunction, createdId);
        }
    }
    std::cout << createdId << std::endl;
    return createdId;
}

int createObj(std::pair<PropertyType, PropertyValue>* propList, int propertyNum,
    subscriptionData* subData, int subNum) {
    return createObj(propList, propertyNum, subData, subNum, false);
}

int createObj(std::pair<PropertyType, PropertyValue>* propList, int propertyNum) {
    return createObj(propList, propertyNum, nullptr, 0);
}

int readplayerConnectionData(void * message) {
    ConnectionPacket* cPack = static_cast<ConnectionPacket *>(message);
    std::vector<subscriptionData> eSubData;
    eSubData.emplace_back(subscriptionData{"AnimateEvent", changeFrame});
    eSubData.emplace_back(subscriptionData{"ChangeAnimation", changeAnimation});
    eSubData.emplace_back(subscriptionData{"PhysicsEvent", playerPhysicsUpdate});
    eSubData.emplace_back(subscriptionData{"Left", moveLeft});
    eSubData.emplace_back(subscriptionData{"Right", moveRight});
    eSubData.emplace_back(subscriptionData{"Up", moveUp});
    eSubData.emplace_back(subscriptionData{"RightReleased", releasedRightMovement});
    eSubData.emplace_back(subscriptionData{"LeftReleased", releasedLeftMovement});
    eSubData.emplace_back(subscriptionData{"UpReleased", releasedUpMovement});
    eSubData.emplace_back(subscriptionData{"CollisionEvent", playerCollision});
    eSubData.emplace_back(subscriptionData{"CollisionExit", playerCollisionExit});
    std::vector<std::pair<PropertyType, PropertyValue>> vals;
        vals.emplace_back(std::pair{PropertyType::Position, Vector2D{screenResWidth / 2, screenResHeight / 2}});
        vals.emplace_back(std::pair{PropertyType::PrevPosition, Vector2D{screenResWidth / 2, screenResHeight / 2}});
        vals.emplace_back(std::pair{PropertyType::Velocity, Vector2D{0, 0}});
        vals.emplace_back(std::pair{PropertyType::Acceleration, Vector2D{0, 0}});
        vals.emplace_back(std::pair{PropertyType::SpriteSize, 
            Vector2D{(float)spriteMap.at(cPack->sprite).frameSize.x, (float)spriteMap.at(cPack->sprite).frameSize.y}});
        vals.emplace_back(std::pair{PropertyType::WorldSize, 
            Vector2D{(float)spriteMap.at(cPack->sprite).frameSize.x / 4, (float)spriteMap.at(cPack->sprite).frameSize.y / 4}});
        vals.emplace_back(std::pair{PropertyType::Sprite, cPack->sprite});
        vals.emplace_back(std::pair{PropertyType::FrameInfo, FrameData{}});
        vals.emplace_back(std::pair{PropertyType::FrameRate, 12});
        vals.emplace_back(std::pair{PropertyType::CollisionLayer, CollisionLayers::One});
        vals.emplace_back(std::pair{PropertyType::CollisionMask, CollisionLayers::One});
        vals.emplace_back(std::pair{PropertyType::Health, 10});
        vals.emplace_back(std::pair{PropertyType::CollideReactive, true});
        vals.emplace_back(std::pair{PropertyType::Alive, true});
        vals.emplace_back(std::pair{PropertyType::MovedLastFrame, true});
        vals.emplace_back(std::pair{PropertyType::CurrentFloor, -1});
        vals.emplace_back(std::pair{PropertyType::DesiredDirection, Vector2D{0, 0}});
    return createObj(vals.data(), vals.size(), eSubData.data(), eSubData.size());
}

void createBarrier(Vector2D pos, Vector2D size) {
    std::vector<std::pair<PropertyType, PropertyValue>> vals;
        vals.emplace_back(std::pair{PropertyType::Position, pos});
        vals.emplace_back(std::pair{PropertyType::WorldSize, size});
        vals.emplace_back(std::pair{PropertyType::Sprite, 0});
        vals.emplace_back(std::pair{PropertyType::CollisionLayer, CollisionLayers::One});
        vals.emplace_back(std::pair{PropertyType::CollisionMask, CollisionLayers::One});
    createObj(vals.data(), vals.size());
}

void readInputPacket(Event* eventList, int eventListSize, int ID) {
    for (int i = 0; i < eventListSize; i++) {
        eventManager.queueEvent(Event(eventList[i].name, eventList[i].raiserID, 0, nullptr, eventList[i].timeNS));
    }
}

int createObjectRenderList(objectRenderData * renderArray) {
    int renderArrayIdx = 0;
    const std::map<int, PropertyValue*> propMap = props.GetPropertyValueMap(PropertyType::Sprite);
    for (const auto& [ID, propVal] : propMap) {
        if (props.PropertyMapContains(PropertyType::Sprite, ID)) {
            renderArray[renderArrayIdx] = objectRenderData {
                ID,
                props.GetProperty<Vector2D>(PropertyType::Position, ID),
                props.GetProperty<Vector2D>(PropertyType::WorldSize, ID),
                props.GetProperty<int>(PropertyType::Sprite, ID)
            };
            if (props.PropertyMapContains(PropertyType::FrameInfo, ID)) {
                renderArray[renderArrayIdx].currentAnimation = 
                    props.GetProperty<FrameData>(PropertyType::FrameInfo, ID).currentAnimation;
                renderArray[renderArrayIdx].currentFrame =
                    props.GetProperty<FrameData>(PropertyType::FrameInfo, ID).currentFrame;
                renderArray[renderArrayIdx].flipped =
                    props.GetProperty<FrameData>(PropertyType::FrameInfo, ID).flipped;
            }
            else {
                renderArray[renderArrayIdx].currentAnimation = 0;
                renderArray[renderArrayIdx].currentFrame = 0;
                renderArray[renderArrayIdx].flipped = false;
            }
            renderArrayIdx++;
        }
    }
    return renderArrayIdx;
}

void update(double dt, int64_t globalTime) {
    int length = 0;
    const int* animRegistry = props.GetRegistryPointer(PropertyType::Animated, &length);
    for (int i = 0; i < length; i++) {
        if (animRegistry[i] >= 0) {
            FrameData& info = props.GetProperty<FrameData>(PropertyType::FrameInfo, animRegistry[i]);
            if (info.readyToQueueNextFrame) {
                int rate = props.GetProperty<int>(PropertyType::FrameRate, animRegistry[i]);
                std::vector<eventPacket> eventProperties;
                eventProperties.emplace_back(eventPacket{"Delta Time", dt});
                eventManager.queueEvent(Event("AnimateEvent", animRegistry[i], eventProperties.size(), eventProperties.data(), 
                    globalTime + secondsToNS(1.0 / rate)));
                info.readyToQueueNextFrame = false;
            }
        }
    }
    const int* updateRegistry = props.GetRegistryPointer(PropertyType::Updates, &length);
    for (int i = 0; i < length; i++) {
        if (updateRegistry[i] >= 0) {
            eventPacket eP = {"Delta Time", dt};
            eventManager.queueEvent(Event("UpdateEvent", updateRegistry[i], 1, &eP, globalTime));
        }
    }
}

void clientWorker(zmq::context_t& context, int portNumber, int id) {
    zmq::socket_t responder(context, zmq::socket_type::rep);
    responder.set(zmq::sockopt::rcvtimeo, 1000);
    responder.set(zmq::sockopt::linger, 0);
    std::string port = "tcp://*:" + std::to_string(portNumber);
    responder.bind(port);
    std::cout << "player " << id << " joined on port " << portNumber << std::endl;

    while (running) {
        zmq::message_t message;
        auto recv = responder.recv(message, zmq::recv_flags::none);
        if (!recv) {
            std::cout << "client " << id << " timed out (disconnected)" << std::endl;
            break;
        }

        inputPacket* clientMessage = static_cast<inputPacket*>(message.data());
        if (!clientMessage->flag) {
            std::cout << "client " << id << " sent disconnect flag" << std::endl;
            break;
        }

        zmq::message_t reply;
        {
            std::unique_lock<std::mutex> lock(mtx);
            deletedObjects.wait(lock, [] {
                return objectsWaitingOnDeletion.empty() || !running;
            });
            activeThreads++;

            readInputPacket(reinterpret_cast<Event*>(clientMessage + 1), clientMessage->eventListLength, id);

            int length = props.GetPropertyMapSize(PropertyType::Sprite);
            reply.rebuild(sizeof(int32_t) + sizeof(objectRenderData) * length);
            int32_t* messageLength = reinterpret_cast<int32_t*>(reply.data());
            messageLength[0] = createObjectRenderList(reinterpret_cast<objectRenderData*>(messageLength + 1));

            activeThreads--;
        }
        threadsInactive.notify_all();

        responder.send(reply, zmq::send_flags::none);
    }

    {
        std::lock_guard<std::mutex> lock(mtx);
        objectsWaitingOnDeletion.push(id);
    }
    threadsInactive.notify_all();
    responder.close();
    std::cout << "closed responder for player " << id << std::endl;
}

void physicsProcess(double dt, int64_t globalTime) {
    int length;
    const int* physRegistry = props.GetRegistryPointer(PropertyType::PhysicsReactive, &length);
    for (int i = 0; i < length; i++) {
        if (physRegistry[i] >= 0) {
            eventPacket eP = {"Delta Time", dt};
            eventManager.queueEvent(Event("PhysicsEvent", physRegistry[i], 1, &eP, globalTime));
        }
    }
}

void physicsWorker() {
    Physics Physics;
    Physics::setGravity(-500.0);
    const uint64_t intervalNS = MSToNS(serverWaitInterval);
    uint64_t nextTick = SDL_GetTicksNS();

    while (running) {
        nextTick += intervalNS;
        {
            std::unique_lock<std::mutex> lock(mtx);
            deletedObjects.wait(lock, [] {
                return objectsWaitingOnDeletion.empty() || !running;
            });
            activeThreads++;
            global.update();
            double dt = global.ds();
            int64_t globalTime = global.getTime();
            physicsProcess(dt, globalTime);
            update(dt, globalTime);
            Physics::collisionProcess(props, eventManager, dt, globalTime);

            activeThreads--;
        }
        threadsInactive.notify_all();

        uint64_t now = SDL_GetTicksNS();
        if (nextTick > now) {
            SDL_DelayPrecise(nextTick - now);
        } else {
            nextTick = now;
        }
    }
}

void eventWorker() {
    const uint64_t intervalNS = MSToNS(serverWaitInterval);
    uint64_t nextTick = SDL_GetTicksNS();

    while (running) {
        nextTick += intervalNS;
        {
            std::unique_lock<std::mutex> lock(mtx);
            deletedObjects.wait(lock, [] {
                return objectsWaitingOnDeletion.empty() || !running;
            });
            activeThreads++;
            eventManager.processEvents(global.getTime());

            activeThreads--;
        }
        threadsInactive.notify_all();

        uint64_t now = SDL_GetTicksNS();
        if (nextTick > now) {
            SDL_DelayPrecise(nextTick - now);
        } else {
            nextTick = now;
        }
    }
}



void deleteWaitingObjects() {
    while (running) {
        std::unique_lock<std::mutex> lock(mtx);
        threadsInactive.wait(lock, [] {
            return !running || activeThreads == 0 && !objectsWaitingOnDeletion.empty();
        });

        if (!running) {
            break;
        }

        std::cout << "deleting" << std::endl;
        while (!objectsWaitingOnDeletion.empty()) {
            int ID = objectsWaitingOnDeletion.front();
            eventManager.unsubscribeObject(ID);
            props.DestroyGameObj(ID);
            Physics::removeObject(ID);
            objectsWaitingOnDeletion.pop();
        }
        deletedObjects.notify_all();
        std::cout << "deleted" << std::endl;
    }
}

int main() {
    std::signal(SIGINT, handleSignal);
    if (!SDL_Init(0)) {
        std::cerr << "SDL Init failed: " << SDL_GetError() << std::endl;
        return 1;
    }
    running = true;
    std::thread deletionThread(deleteWaitingObjects);
    deletionThread.detach();
    global.setScale(1.0);
    std::thread eventThread(eventWorker);
    eventThread.detach();
    //start up the physics thread
    std::thread physicsThread(physicsWorker);
    physicsThread.detach();
    // Create the context with appropriate number of threads
    zmq::context_t context(1);
    // Create a req-rep socket for communication
    zmq::socket_t responder(context, zmq::socket_type::rep);
    // port number for connecting clients
    int portNumber = 5555;
    // Bind the socket to a local host port(same as client's)
    responder.bind("tcp://*:" + std::to_string(portNumber));
    std::cout << "waiting for players" <<std::endl;
    createBarrier({0, 1000}, {1800, 200});
    createBarrier({300, 600}, {200, 200});
    createBarrier({700, 800}, {200, 200});
    
    while (running) {
        // increase port number for each worker
        portNumber++;
        zmq::message_t message;
        responder.recv(message, zmq::recv_flags::none);
        // create entity from join info
        std::unique_lock<std::mutex> lock(mtx);
        deletedObjects.wait(lock, [] { return objectsWaitingOnDeletion.empty() || !running;});
        int id = readplayerConnectionData(message.data());
        // create worker thread with the shared context and new port number
        std::thread clientWorkerThread(clientWorker, std::ref(context), portNumber, id);
        // make sure the worker thread runs on it's own
        clientWorkerThread.detach();
        uint64_t currentTime = global.getTime();
        // send entity id to client
        zmq::message_t idReply(sizeof(id) + sizeof(currentTime));
        std::memcpy(idReply.data(), &id, sizeof(id));
        int *idreplyDataPtr = reinterpret_cast<int *>(idReply.data());
        std::memcpy(idreplyDataPtr + 1, &currentTime, sizeof(currentTime));
        responder.send(idReply, zmq::send_flags::sndmore);
        // send port number to client so that it can join the worker thread
        zmq::message_t portNumberReply(sizeof(portNumber));
        std::memcpy(portNumberReply.data(), &portNumber, sizeof(portNumber));
        responder.send(portNumberReply, zmq::send_flags::none);
        // update all entites according to their input codes
    }
    std::cout << "Shutting down server..." << std::endl;
    running = false;
    deletedObjects.notify_all();
    threadsInactive.notify_all();
    std::cout << "all threads notified" << std::endl;
    if (physicsThread.joinable()) physicsThread.join();
    if (eventThread.joinable()) eventThread.join();
    if (deletionThread.joinable()) deletionThread.join();
    responder.close();
    context.shutdown();
    context.close();

    SDL_Quit();
    std::cout << "Server stopped cleanly." << std::endl;
    return 0;

}