/**
 *   @file EngineEvents.h
 *  @layer Engine
 *  @module Input
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 08-05-2026
 *
 *  @copyright (c) 2026
 */

#pragma once
#include <functional>

#include "foxfire_export.h"
#include "src/modules/engine/Memory/DynamicArray.h"

#define DEFINE_KEY(name, code) KEY_##name = code

/**
 * @brief Engine event codes
 */
enum EngineEventCode {
    QUIT,
    KEY_PRESSED,
    KEY_RELEASED,
    BUTTON_PRESSED,
    BUTTON_RELEASED,
    MOUSE_MOVED,
    MOUSE_WHEEL,
    RESIZED,
    MOUSE_HOVER,
    REFRESH_RENDER_TARGETS,
    FF_VAR_CHANGED,
    PLATFORM_FILE_WRITTEN,
    PLATFORM_FILE_DELETED,
    MAX_EVENT
};

/**
 * @brief Keys used by the engine. Platform keys are converted to the engine keys.
 */
enum Keys {
    DEFINE_KEY(BACKSPACE, 0x08),
    DEFINE_KEY(ENTER, 0x0D),
    DEFINE_KEY(TAB, 0x09),
    DEFINE_KEY(SHIFT, 0x10),
    DEFINE_KEY(CONTROL, 0x11),
    DEFINE_KEY(PAUSE, 0x13),
    DEFINE_KEY(CAPITAL, 0x14),
    DEFINE_KEY(ESCAPE, 0x1B),

    DEFINE_KEY(CONVERT, 0x1C),
    DEFINE_KEY(NONCONVERT, 0x1D),
    DEFINE_KEY(ACCEPT, 0x1E),
    DEFINE_KEY(MODECHANGE, 0x1F),

    DEFINE_KEY(SPACE, 0x20),
    DEFINE_KEY(PRIOR, 0x21),
    DEFINE_KEY(NEXT, 0x22),
    DEFINE_KEY(END, 0x23),
    DEFINE_KEY(HOME, 0x24),
    DEFINE_KEY(LEFT, 0x25),
    DEFINE_KEY(UP, 0x26),
    DEFINE_KEY(RIGHT, 0x27),
    DEFINE_KEY(DOWN, 0x28),
    DEFINE_KEY(SELECT, 0x29),
    DEFINE_KEY(PRINT, 0x2A),
    DEFINE_KEY(EXECUTE, 0x2B),
    DEFINE_KEY(SNAPSHOT , 0x2C),
    DEFINE_KEY(INSERT, 0x2D),
    DEFINE_KEY(DELETE, 0x2E),
    DEFINE_KEY(HELP, 0x2F),

    DEFINE_KEY(0, 0x30),
    DEFINE_KEY(1, 0x31),
    DEFINE_KEY(2, 0x32),
    DEFINE_KEY(3, 0x33),
    DEFINE_KEY(4, 0x34),
    DEFINE_KEY(5, 0x35),
    DEFINE_KEY(6, 0x36),
    DEFINE_KEY(7, 0x37),
    DEFINE_KEY(8, 0x38),
    DEFINE_KEY(9, 0x39),

    DEFINE_KEY(A, 0x41),
    DEFINE_KEY(B, 0x42),
    DEFINE_KEY(C, 0x43),
    DEFINE_KEY(D, 0x44),
    DEFINE_KEY(E, 0x45),
    DEFINE_KEY(F, 0x46),
    DEFINE_KEY(G, 0x47),
    DEFINE_KEY(H, 0x48),
    DEFINE_KEY(I, 0x49),
    DEFINE_KEY(J, 0x4A),
    DEFINE_KEY(K, 0x4B),
    DEFINE_KEY(L, 0x4C),
    DEFINE_KEY(M, 0x4D),
    DEFINE_KEY(N, 0x4E),
    DEFINE_KEY(O, 0x4F),
    DEFINE_KEY(P, 0x50),
    DEFINE_KEY(Q, 0x51),
    DEFINE_KEY(R, 0x52),
    DEFINE_KEY(S, 0x53),
    DEFINE_KEY(T, 0x54),
    DEFINE_KEY(U, 0x55),
    DEFINE_KEY(V, 0x56),
    DEFINE_KEY(W, 0x57),
    DEFINE_KEY(X, 0x58),
    DEFINE_KEY(Y, 0x59),
    DEFINE_KEY(Z, 0x5A),

    DEFINE_KEY(LWIN, 0x5B),
    DEFINE_KEY(RWIN, 0x5C),
    DEFINE_KEY(APPS, 0x5D),

    DEFINE_KEY(SLEEP, 0x5F),

    DEFINE_KEY(NUMPAD0, 0x60),
    DEFINE_KEY(NUMPAD1, 0x61),
    DEFINE_KEY(NUMPAD2, 0x62),
    DEFINE_KEY(NUMPAD3, 0x63),
    DEFINE_KEY(NUMPAD4, 0x64),
    DEFINE_KEY(NUMPAD5, 0x65),
    DEFINE_KEY(NUMPAD6, 0x66),
    DEFINE_KEY(NUMPAD7, 0x67),
    DEFINE_KEY(NUMPAD8, 0x68),
    DEFINE_KEY(NUMPAD9, 0x69),
    DEFINE_KEY(MULTIPLY, 0x6A),
    DEFINE_KEY(ADD, 0x6B),
    DEFINE_KEY(SEPARATOR, 0x6C),
    DEFINE_KEY(SUBTRACT, 0x6D),
    DEFINE_KEY(DECIMAL, 0x6E),
    DEFINE_KEY(DIVIDE, 0x6F),
    DEFINE_KEY(F1, 0x70),
    DEFINE_KEY(F2, 0x71),
    DEFINE_KEY(F3, 0x72),
    DEFINE_KEY(F4, 0x73),
    DEFINE_KEY(F5, 0x74),
    DEFINE_KEY(F6, 0x75),
    DEFINE_KEY(F7, 0x76),
    DEFINE_KEY(F8, 0x77),
    DEFINE_KEY(F9, 0x78),
    DEFINE_KEY(F10, 0x79),
    DEFINE_KEY(F11, 0x7A),
    DEFINE_KEY(F12, 0x7B),
    DEFINE_KEY(F13, 0x7C),
    DEFINE_KEY(F14, 0x7D),
    DEFINE_KEY(F15, 0x7E),
    DEFINE_KEY(F16, 0x7F),
    DEFINE_KEY(F17, 0x80),
    DEFINE_KEY(F18, 0x81),
    DEFINE_KEY(F19, 0x82),
    DEFINE_KEY(F20, 0x83),
    DEFINE_KEY(F21, 0x84),
    DEFINE_KEY(F22, 0x85),
    DEFINE_KEY(F23, 0x86),
    DEFINE_KEY(F24, 0x87),

    DEFINE_KEY(NUMLOCK, 0x90),
    DEFINE_KEY(SCROLL, 0x91),

    DEFINE_KEY(NUMPAD_EQUAL, 0x92),

    DEFINE_KEY(LSHIFT, 0xA0),
    DEFINE_KEY(RSHIFT, 0xA1),
    DEFINE_KEY(LCONTROL, 0xA2),
    DEFINE_KEY(RCONTROL, 0xA3),
    DEFINE_KEY(LALT, 0xA4),
    DEFINE_KEY(RALT, 0xA5),

    DEFINE_KEY(SEMICOLON, 0xBA),
    DEFINE_KEY(APOSTROPHE, 0xDE),
    DEFINE_KEY(QUOTE, 0xDE),
    DEFINE_KEY(PLUS, 0xBB),
    DEFINE_KEY(EQUAL, 0xBB),
    DEFINE_KEY(COMMA, 0xBC),
    DEFINE_KEY(MINUS, 0xBD),
    DEFINE_KEY(PERIOD, 0xBE),
    DEFINE_KEY(SLASH, 0xBF),
    DEFINE_KEY(GRAVE, 0xC0),

    DEFINE_KEY(LBRACKET, 0xDB),
    DEFINE_KEY(PIPE, 0xDC),
    DEFINE_KEY(BACKSLASH, 0xDC),
    DEFINE_KEY(RBRACKET, 0xDD),

    MAX_KEYS = 0xFF
};

/**
 * @brief Context used to pass callback data from this to the input system.
 */
struct FOXFIRE_API EngineEventContext {
    //For input events
    /** @brief Mouse x position */
    short mouseX = 0;
    /** @brief Mouse y position */
    short mouseY = 0;
    /** @brief Scrollwheel value */
    char mouseZ = 0;
    /** @brief Key Pressed/Released */
    unsigned short key = MAX_KEYS;

    //Custom data
    int intData = 0;
    String stringData{};
};

/**
 * @brief Event struct that holds the id of the event, the function to call, and the key the event is listening for.
 */
struct EngineEventCallback {
    /** @brief Unique Id of this listener */
    String id;
    /** @brief Function to call */
    std::function<void(EngineEventContext)> function;
    /** @brief Required key press */
    Keys expectedKey = MAX_KEYS;
};

/**
 * @brief Controls pre-determined events used throughout the system. Custom events should use the EventSystem instead.
 */
class FOXFIRE_API EngineEvents final : public ISystem{
private:
    /** @brief Array of Listeners. There is one array per event code. */
    DynamicArray<DynamicArray<EngineEventCallback>> subscribers{};

public:
    explicit EngineEvents(const ULong size) : ISystem(size) {}

    bool initializeSystem(ISystemConfig* config) override;
    void shutdownSystem() override;

    /**
     * @brief Closes the application
     */
    void closeApplication();

    /**
     * @brief Resizes the application
     * @param context Contains input data
     */
    void resizeApplication(const EngineEventContext &context);
    void callRenderTargetRefresh() {callEvent(REFRESH_RENDER_TARGETS, {});}
    void callMouseHover(const short id) {callEvent(MOUSE_HOVER, {id});}

    /**
     * @brief Subscribes a listener to a specific event code.
     * @param code The event code
     * @param function The function that will be called
     * @param id Id of the listener
     * @param key The key to listen for (If Applicable)
     */
    void subscribe(EngineEventCode code, const std::function<void(EngineEventContext)>& function, const String& id, Keys key = MAX_KEYS);

    /**
     * @brief Removes a listener from an event code.
     * @param code Code to check
     * @param id Id of the Listener to remove
     */
    void unsubscribe(EngineEventCode code, const String& id) ;

    /**
     * @brief Call all listeners for this event code. Checks the required key for each listener before calling.
     * @param code The event code to call.
     * @param context Input context to pass to the function.
     */
    void callEvent(EngineEventCode code, const EngineEventContext &context);
    void callEvent(EngineEventCode code);
};


