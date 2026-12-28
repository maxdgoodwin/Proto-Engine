#include <zmq.hpp>
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <thread>
#include <string>
#include <chrono>
#include <map>
#include <algorithm>
#include "typedefs.hpp"
#include "Event.hpp"
#include "InputManager.hpp"
#include "SpriteMap.hpp"

const int WINDOW_WIDTH = 1920;  /*  Width of the game window to be created*/
const int WINDOW_HEIGHT = 1080; /*  Height of the game window to be created*/

std::map<int, SDL_Texture *> textureMap;
int portNumber;
int id;
uint64_t timeDifference;

void renderEntities(SDL_Renderer * renderer, objectRenderData *renderArray, int length) {
    Vector2D playerPos;
    int bottomIdx = 0;
    int topIdx = length - 1;
    int clientIdx = -1;

    while (bottomIdx <= topIdx) {
        int mid = bottomIdx + (topIdx - bottomIdx) / 2;
        if (renderArray[mid].id == id) {
            clientIdx = mid;
            break;
        } else if (renderArray[mid].id < id) {
            bottomIdx = mid + 1;
        } else {
            topIdx = mid - 1;
        }
    }
    playerPos = renderArray[clientIdx].position;
    std::cout << playerPos.x << ", " << playerPos.y << std::endl;
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    for (int i = 0; i < length; i++) {
        if (renderArray[i].id != id) {
            if (renderArray[i].sprite > 0) {
                auto pos = renderArray[i].position;
                auto sprite = renderArray[i].sprite;
                auto currAni = renderArray[i].currentAnimation;
                auto currFrame = renderArray[i].currentFrame;
                float spriteW = spriteMap[sprite].frameSize.x;
                float spriteH = spriteMap[sprite].frameSize.y;
                float worldW = renderArray[i].size.x;
                float worldH = renderArray[i].size.y;
                
                std::string path = spriteMap[sprite].path;
                SDL_FRect srcRect = { /* x(position), y(position), width, height */ 
                    (float)(currFrame * spriteW), // current frame we are on
                    (float)(currAni * spriteH), // current animation we are on
                    (float)spriteW, 
                    (float)spriteH 
                };

                SDL_FRect dstRect = { /* x(position), y(position), width, height */ 
                    pos.x - playerPos.x + (WINDOW_WIDTH / 2), // where is the sprite position in the window
                    pos.y - playerPos.y + (WINDOW_HEIGHT / 2),
                    (float)worldW, 
                    (float)worldH 
                };
                if(!textureMap.count(sprite) > 0) {
                    textureMap[sprite] = IMG_LoadTexture(renderer, path.c_str());
                }
                SDL_Texture * texture = textureMap[sprite];
                SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
                SDL_FlipMode flipMode = SDL_FlipMode::SDL_FLIP_NONE;
                if (renderArray[i].flipped) {
                    flipMode = SDL_FlipMode::SDL_FLIP_HORIZONTAL;
                }
                SDL_RenderTextureRotated(renderer, texture, &srcRect, &dstRect, 0, NULL, flipMode);
            }
            else {
                //handle rendered but spriteless objects
                SDL_FRect whiteRect = {renderArray[i].position.x - playerPos.x + (WINDOW_WIDTH / 2)
                    , renderArray[i].position.y - playerPos.y + (WINDOW_HEIGHT / 2), 
                    renderArray[i].size.x, renderArray[i].size.y};
                SDL_RenderFillRect(renderer, &whiteRect);
            }
        }
    }
    // always render the clients entity above other entities
    auto pos = renderArray[clientIdx].position;
    auto sprite = renderArray[clientIdx].sprite;
    auto currAni = renderArray[clientIdx].currentAnimation;
    auto currFrame = renderArray[clientIdx].currentFrame;
    float spriteW = spriteMap[sprite].frameSize.x;
    float spriteH = spriteMap[sprite].frameSize.y;
    float worldW = renderArray[clientIdx].size.x;
    float worldH = renderArray[clientIdx].size.y;
    std::string path = spriteMap[sprite].path;
    SDL_FRect srcRect = { /* x(position), y(position), width, height */ 
        (float)(currFrame * spriteW), // current frame we are on
        (float)(currAni * spriteH), // current animation we are on
        (float)spriteW, 
        (float)spriteH 
    };

    SDL_FRect dstRect = { /* x(position), y(position), width, height */ 
        WINDOW_WIDTH / 2, // where is the sprite position in the window
        WINDOW_HEIGHT / 2,
        (float)worldW, 
        (float)worldH 
    };
    if(!textureMap.count(sprite) > 0) {
        textureMap[sprite] = IMG_LoadTexture(renderer, path.c_str());
    }
    SDL_Texture * texture = textureMap[sprite];
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    SDL_FlipMode flipMode = SDL_FlipMode::SDL_FLIP_NONE;
    if (renderArray[clientIdx].flipped) {
        flipMode = SDL_FlipMode::SDL_FLIP_HORIZONTAL;
    }
    SDL_RenderTextureRotated(renderer, texture, &srcRect, &dstRect, 0, NULL, flipMode);
}

void setupInputBindings(InputManager& input) {
    input.bindKey(SDL_SCANCODE_A, "Left", InputManager::InputType::Holdable);
    input.bindKey(SDL_SCANCODE_D, "Right", InputManager::InputType::Holdable);
    input.bindKey(SDL_SCANCODE_W, "Up", InputManager::InputType::Holdable);
    input.bindKey(SDL_SCANCODE_S, "Down", InputManager::InputType::Holdable);
}

int main() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL Init failed: " << SDL_GetError() << std::endl;
        return 1;
    }

    zmq::context_t context;
    zmq::socket_t requester(context, zmq::socket_type::req);
    requester.connect("tcp://localhost:5555");
    // create current client entity information
    float userValue = 0.0f;
    ConnectionPacket cPack = {1};
    // create a message type with the size of this info
    zmq::message_t entityPacketMessage(sizeof(cPack));
    // copy that data into entityDataMessage
	memcpy(entityPacketMessage.data(), &cPack, sizeof(ConnectionPacket));
    // send this info to port 5555 to join the server
	requester.send(entityPacketMessage, zmq::send_flags::none);
    SDL_Event e;
    bool running = true;
    // create message to get from the server - positions from the other clients
    zmq::message_t reply;
    int numKeys;

    // receive entity id and server time from port 5555
    requester.recv(reply, zmq::recv_flags::none);
    int *idPtr = static_cast<int *>(reply.data());
    id = *idPtr;
    uint64_t serverTime = *reinterpret_cast<uint64_t *>(idPtr + 1);
    timeDifference = serverTime - SDL_GetTicksNS();

    // receive port number to connect to the new worker thread
    requester.recv(reply, zmq::recv_flags::none);
    portNumber = *static_cast<int *>(reply.data());

    // disconnect from port 5555
    requester.disconnect("tcp://localhost:5555");
    // connect to the new worker thread
    requester.set(zmq::sockopt::rcvtimeo, 1000);
    requester.connect("tcp://localhost:" + std::to_string(portNumber));
    std::string windowName = "client " + std::to_string(portNumber);
    InputManager input(id);
    int pendingDashDirection = 0;
    setupInputBindings(input);
    const int eMessageSize = input.getMaxEvents();
    SDL_Window* window = SDL_CreateWindow(windowName.c_str(), WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    while (running) {
        // Event handling
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) running = false;
        }
        // get input information
        std::vector<Event> eventMessage;
        eventMessage.reserve(eMessageSize);
        input.update(eventMessage);
        // convert this into a message type
        zmq::message_t inputMessage(sizeof(inputPacket) + sizeof(Event) * eventMessage.size());
        inputPacket *replyDataPtr = reinterpret_cast<inputPacket *>(inputMessage.data());
        inputPacket inPacket = {running, eventMessage.size()};
        std::memcpy(inputMessage.data(), &inPacket, sizeof(inputPacket));
        std::memcpy(replyDataPtr + 1, eventMessage.data(), sizeof(Event) * eventMessage.size());
        // send the data to the worker thread tied to this client
        requester.send(inputMessage, zmq::send_flags::none);

        // get updated game state from the server from the last frame
        auto recv = requester.recv(reply, zmq::recv_flags::none);
        if(!recv) {
            running = false;
            std::cout << "timed out" << std::endl;
        }
        else {
            // turn position bytes to an array of ordered pairs of positions
            int32_t *renderListSize = reinterpret_cast<int32_t *>(reply.data());
            //render the sprites
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderClear(renderer);
            renderEntities(renderer, reinterpret_cast<objectRenderData *>(renderListSize + 1), *renderListSize);
            SDL_RenderPresent(renderer);
        }
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    requester.close();
    context.close();
    return 0;
}