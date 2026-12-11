#include "timeline.hpp"
#include <stdint.h>
#include <SDL3/SDL.h>

// global init
Timeline::Timeline() {
    anchor = nullptr;
    tic = 1;
    start_time = SDL_GetTicksNS();
    unpaused = 1;
    timeScale = 1;
};

// init from anchor
Timeline::Timeline(Timeline *anchor, int64_t tic) {
    this->anchor = anchor;
    this->tic = tic;
    start_time = anchor->getTime();
    unpaused = 1;
    timeScale = 1;
};

// get current time in the timeline
int64_t Timeline::getTime() {
    int64_t curr_time;
    std::lock_guard<std::mutex> lock(mtx);
    if(anchor == nullptr) {
        curr_time = SDL_GetTicksNS();
    } else {
        curr_time = anchor->getTime();
    }
    auto time = (curr_time - start_time) / tic;
    return time;
};

// updates the delta value from the last frame
void Timeline::update() {
    int64_t curr_time = this->getTime();
    std::lock_guard<std::mutex> lock(mtx);
    if(anchor == nullptr) {
        delta = (curr_time - last_time)*timeScale*unpaused;
    } else if(anchor != nullptr && anchor->delta != 0) {
        delta = (curr_time - last_time)*timeScale*unpaused;
    } else {
        delta = 0;
    }
    last_time = curr_time;
}

// get deltaTime in seconds
double Timeline::ds() {
    double ds;
    std::lock_guard<std::mutex> lock(mtx);
    ds = ((double) delta) / (1000000000.0);
    return ds;
}

// set time scale
void Timeline::setScale(double scale) {
    std::lock_guard<std::mutex> lock(mtx);
    timeScale = scale;
}

// change tic value
void Timeline::changeTic(double tic) {
    std::lock_guard<std::mutex> lock(mtx);
    this->tic = tic;
}

void Timeline::pause() {
    std::lock_guard<std::mutex> lock(mtx);
    this->unpaused = 0;
}

void Timeline::unpause() {
    std::lock_guard<std::mutex> lock(mtx);
    this->unpaused = 1;
}

