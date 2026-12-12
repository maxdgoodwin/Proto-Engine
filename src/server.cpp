#pragma once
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
bool running;
Timeline global;
Properties props(80);
EventManager eventManager;
std::condition_variable deletedObjects;
std::condition_variable threadsInactive;
std::queue<int> objectsWaitingOnDeletion;
int activeThreads = 0;
float screenResWidth = 1920;
float screenResHeight = 1080;
                                        
int64_t secondsToNS(float seconds) {
    return 1000000000 * seconds;
}

int64_t MSToNS(float seconds) {
    return 1000000 * seconds;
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
        if (info.currentFrame >= spriteMap.at(id).animationLengths[info.currentAnimation]) {
            info.currentFrame = spriteMap.at(id).animationLengths[info.currentAnimation] - 1;
        }
    }
    info.readyToQueueNextFrame = true;
}

void changeAnimation(Event e) {
    int id = e.raiserID;
    FrameData& info = props.GetProperty<FrameData>(PropertyType::FrameInfo, id);
    int newAnim = std::get<int>(e.parameters["New Animation"]);
    bool flippedSprite = std::get<bool>(e.parameters["Flipped Sprite"]);
    info.currentAnimation = newAnim;
    info.currentFrame = 0;
    info.flipped = flippedSprite;
}

void playerPhysicsUpdate(Event e) {
    int id = e.raiserID;
    Vector2D& pos = props.GetProperty<Vector2D>(PropertyType::Position, id);
    Vector2D& prevPos = props.GetProperty<Vector2D>(PropertyType::PrevPosition, id);
    Vector2D& vel = props.GetProperty<Vector2D>(PropertyType::Velocity, id);
    double dt = std::get<double>(e.parameters["Delta Time"]);
    vel.y -= Physics::getGravity() * dt;
    prevPos = pos;
    pos += vel * dt;
}

void moveRight(Event e) {
    int id = e.raiserID;
    Vector2D& vel = props.GetProperty<Vector2D>(PropertyType::Velocity, id);
    vel.x = 300;
    std::vector<eventPacket> eventProperties;
    eventProperties.emplace_back(eventPacket{"New Animation", 1});
    eventProperties.emplace_back(eventPacket{"Flipped Sprite", false});
    eventManager.deferQueueEvent(Event("ChangeAnimation", id, eventProperties.size(), eventProperties.data(), SDL_GetTicksNS()));
}

void moveLeft(Event e) {
    int id = e.raiserID;
    Vector2D& vel = props.GetProperty<Vector2D>(PropertyType::Velocity, id);
    vel.x = -300;
    std::vector<eventPacket> eventProperties;
    eventProperties.emplace_back(eventPacket{"New Animation", 1});
    eventProperties.emplace_back(eventPacket{"Flipped Sprite", true});
    eventManager.deferQueueEvent(Event("ChangeAnimation", id, eventProperties.size(), eventProperties.data(), SDL_GetTicksNS()));
}

void releasedRightMovement(Event e) {
    int id = e.raiserID;
    Vector2D& vel = props.GetProperty<Vector2D>(PropertyType::Velocity, id);
    if (vel.x > 0) {
        vel.x = 0;
        std::vector<eventPacket> eventProperties;
        eventProperties.emplace_back(eventPacket{"New Animation", 0});
        eventProperties.emplace_back(eventPacket{"Flipped Sprite", false});
        eventManager.deferQueueEvent(Event("ChangeAnimation", id, eventProperties.size(), eventProperties.data(), SDL_GetTicksNS()));
    }
}

void releasedLeftMovement(Event e) {
    int id = e.raiserID;
    Vector2D& vel = props.GetProperty<Vector2D>(PropertyType::Velocity, id);
    if (vel.x < 0) {
        vel.x = 0;
        std::vector<eventPacket> eventProperties;
        eventProperties.emplace_back(eventPacket{"New Animation", 0});
        eventProperties.emplace_back(eventPacket{"Flipped Sprite", true});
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
    eSubData.emplace_back(subscriptionData{"RightReleased", releasedRightMovement});
    eSubData.emplace_back(subscriptionData{"LeftReleased", releasedLeftMovement});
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
        vals.emplace_back(std::pair{PropertyType::Team, 1});
        vals.emplace_back(std::pair{PropertyType::Health, 10});
        vals.emplace_back(std::pair{PropertyType::CollideReactive, true});
        vals.emplace_back(std::pair{PropertyType::Alive, true});
    return createObj(vals.data(), vals.size(), eSubData.data(), eSubData.size());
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

void update(double dt) {
    int length = 0;
    const int* animRegistry = props.GetRegistryPointer(PropertyType::Animated, &length);
    for (int i = 0; i < length; i++) {
        FrameData& info = props.GetProperty<FrameData>(PropertyType::FrameInfo, i);
        if (animRegistry[i] >= 0 && info.readyToQueueNextFrame) {
            int rate = props.GetProperty<int>(PropertyType::FrameRate, i);
            std::vector<eventPacket> eventProperties;
            eventProperties.emplace_back(eventPacket{"Delta Time", dt});
            eventManager.queueEvent(Event("AnimateEvent", animRegistry[i], 2, eventProperties.data(), 
                global.getTime() + secondsToNS(1.0 / rate)));
            info.readyToQueueNextFrame = false;
        }
    }
    const int* updateRegistry = props.GetRegistryPointer(PropertyType::Updates, &length);
    for (int i = 0; i < length; i++) {
        if (updateRegistry[i] >= 0) {
            eventPacket eP = {"Delta Time", dt};
            eventManager.queueEvent(Event("UpdateEvent", updateRegistry[i], 1, &eP, global.getTime()));
        }
    }
}

void clientWorker(zmq::context_t& context, int portNumber, int id) {
    // create new port dedicated to this worker from portNumber
    zmq::socket_t responder(context, zmq::socket_type::rep);
    responder.set(zmq::sockopt::rcvtimeo, 1000);
    std::string port = "tcp://*:" + std::to_string(portNumber);
    // bind to the port
    responder.bind(port);
    std::cout << "player " << id << " joined on port " << portNumber << std::endl;
    
    bool connected = true;
    uint64_t acc = 0;
    while (connected) {
        // Start timer
        //std::cout << "client started" << std::endl;
        uint64_t start = SDL_GetTicksNS();
        if (acc >= MSToNS(clientMessageInterval)) {
            std::unique_lock<std::mutex> lock(mtx);
            deletedObjects.wait(lock, [] {
                return objectsWaitingOnDeletion.empty();
            });
            activeThreads++;
            // receive input info from the client
            zmq::message_t message;
            auto recv = responder.recv(message, zmq::recv_flags::none);
            if(!recv) {
                break;
            }
            inputPacket* clientMessage = static_cast<inputPacket*>(message.data());
            if (clientMessage->flag) {
                // read the input data from the client (needs mutex because it accesses the map)
                readInputPacket(reinterpret_cast<Event *>(clientMessage + 1), clientMessage->eventListLength, id);
                // create the message for all entity info in the map
                int length = props.GetPropertyMapSize(PropertyType::Sprite);
                zmq::message_t reply(sizeof(int32_t) + sizeof(objectRenderData) * length);
                int32_t *messageLength = reinterpret_cast<int32_t *>(reply.data());
                // place this into a list (needs mutex because it accesses the map)
                messageLength[0] = createObjectRenderList(reinterpret_cast<objectRenderData *>(messageLength + 1));
                // send the entity info to the client
                responder.send(reply, zmq::send_flags::none);
            }
            else {
                //disconnection message
                //remove the entity from the map and stuff
                connected = false;
            }
            acc -= MSToNS(clientMessageInterval);
            activeThreads--;
            threadsInactive.notify_all();
            continue;
        }
        uint64_t end = SDL_GetTicksNS();
        acc += end - start;
        //std::cout << "client ended" << std::endl;
    }
    mtx.lock();
    objectsWaitingOnDeletion.push(id);
    mtx.unlock();
    responder.close();
}

void physicsProcess(double dt) {
    int length;
    const int* physRegistry = props.GetRegistryPointer(PropertyType::PhysicsReactive, &length);
    for (int i = 0; i < length; i++) {
        if (physRegistry[i] >= 0) {
            eventPacket eP = {"Delta Time", dt};
            eventManager.queueEvent(Event("PhysicsEvent", physRegistry[i], 1, &eP, global.getTime()));
        }
    }
}

void physicsWorker() {
    Physics Physics;
    Physics::setGravity(0.0);
    uint64_t acc = 0;
    while (running) {
        // Start timer
        //std::cout << "physics started" << std::endl;
        uint64_t start = SDL_GetTicksNS();
        if(acc >= MSToNS(serverWaitInterval)) {
            std::unique_lock<std::mutex> lock(mtx);
            deletedObjects.wait(lock, [] {
                return objectsWaitingOnDeletion.empty();
            });
            activeThreads++;
            global.update();
            double dt = global.ds();
            physicsProcess(dt);
            update(dt);
            Physics::collisionProcess(props, eventManager);
            acc -= MSToNS(serverWaitInterval);
            activeThreads--;
            threadsInactive.notify_all();
            continue;
        }
        uint64_t end = SDL_GetTicksNS();
        acc += end - start;
        //std::cout << "physics ended" << std::endl;
    }
}

void eventWorker() {
    uint64_t acc = 0;
    while(running) {
        //std::cout << "event started" << std::endl;
        uint64_t start = SDL_GetTicksNS();
        if(acc >= MSToNS(serverWaitInterval)){
            std::unique_lock<std::mutex> lock(mtx);
            deletedObjects.wait(lock, [] {
                return objectsWaitingOnDeletion.empty();
            });
            activeThreads++;
            eventManager.processEvents(global.getTime());
            acc -= MSToNS(serverWaitInterval);
            activeThreads--;
            threadsInactive.notify_all();
            continue;
        }
        uint64_t end = SDL_GetTicksNS();
        acc += end - start;
        //std::cout << "event ended" << std::endl;
    }
}

void deleteWaitingObjects() {
    while (running) {
        std::unique_lock<std::mutex> lock(mtx);
        threadsInactive.wait(lock, [] {
            return activeThreads == 0;
        });
        //std::cout << "deleting" << std::endl;
        while (!objectsWaitingOnDeletion.empty()) {
            int ID = objectsWaitingOnDeletion.front();
            eventManager.unsubscribeObject(ID);
            props.DestroyGameObj(ID);
            objectsWaitingOnDeletion.pop();
        }
        deletedObjects.notify_all();
    }
}

int main() {
    running = true;
    bool playerJoined = false;
    std::thread deletionThread(deleteWaitingObjects);
    deletionThread.detach();
    global.setScale(1.0);
    std::thread eventThread(eventWorker);
    eventThread.detach();
    //createEnemy(50, 500);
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
    
    while (running) {
        // increase port number for each worker
        portNumber++;
        zmq::message_t message;
        responder.recv(message, zmq::recv_flags::none);
        // create entity from join info
        std::unique_lock<std::mutex> lock(mtx);
        deletedObjects.wait(lock, [] { return objectsWaitingOnDeletion.empty();});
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
    // Close the socket and context after use
    responder.close();
    context.close();
    props.~Properties();
    return 0;
}