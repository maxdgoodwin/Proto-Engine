#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <vector>
#include <map>
#include "Event.hpp"
#include "properties.hpp"
#include <algorithm> 
#include "typedefs.hpp"

class InputManager {
public:
    // Defines if a key fires on press, or on chord combination
    enum class InputType {
        /** Simple Input Type: Fires immediately on press. Not part of any chord. */
        Simple,

        /**
         * SingleComplex: Part of a chord. Fires on release 
         * OR on timeout (only if not 'consumed' by a chord)
        */
        SingleComplex,

        /**
         * 
         */
        Holdable
    };

    InputManager(int id);

    /**
     * @brief The main update loop. Called once per frame.
     */
    void update(std::vector<Event>& eventList);

    const bool* state() const {
        return keyboardState;
    }

    /**
     * @brief Binds a single key to an event.
     * @param key The scancode to bind.
     * @param eventName The event to fire.
     * @param type Simple (fires on press) or SingleComplex (fires on release/timeout).
     */
    void bindKey(SDL_Scancode key, const std::string& eventName, InputType type);

    /**
     * @brief Binds a multi-key chord to an event.
     * @param keys A vector of scancodes that make up the chord.
     * @param eventName The event to fire.
     */
    void bindChord(const std::vector<SDL_Scancode>& keys, const std::string& eventName);

    int getMaxEvents() {return maxEvents;};


private:
    // State & Config
    struct KeyState {
        Uint64 pressTime = 0;
        bool consumed = false;
    };

    // The time window (in milliseconds) to allow for a chord to be completed
    static constexpr Uint32 CHORD_WINDOW_MS = 200;

    // Member Variables
    const bool* keyboardState;
    int numKeys;
    std::vector<bool> previousKeyboardState;
    Uint64 currentTime_ms;
    int id;
    int maxEvents;

    // Tracks the state (timer, consumed) for all keys that are part of chords
    std::map<SDL_Scancode, KeyState> m_keyStates;

    struct KeyBinding {
        InputType type;
        std::string eventName;
    };

    struct ChordBinding {
        std::vector<SDL_Scancode> keys;
        std::string eventName;
    };

    // Stores all single-key bindings (both Simple and SingleComplex)
    std::map<SDL_Scancode, KeyBinding> m_keyBindings;

    // Stores all chord bindings
    std::vector<ChordBinding> m_chordBindings;


    // Private Helper Functions
    void resetKeyStates();
    void savePreviousState();

    // Input Checkers
    bool isPressed(SDL_Scancode code);
    bool isReleased(SDL_Scancode code);
    bool isDown(SDL_Scancode code) const;

    // Logic Processors
    
    /**
     * @brief Updates pressTime for any complex key that was just pressed.
     */
    void updateTimers();

    /**
     * @brief Processes all N-key chords.
     * Fires events, consumes keys, and resets timers.
     */
    void processChords(std::vector<Event>& eventList);

    /**
     * @brief Processes all single-key bindings.
     * Fires Simple keys on press.
     * Fires SingleComplex keys on release/timeout if not consumed.
     */
    void processKeys(std::vector<Event>& eventList);
    void queueInputEvent(const std::string& eventName);
};