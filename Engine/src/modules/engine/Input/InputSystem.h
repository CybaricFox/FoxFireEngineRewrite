/**
*   @file InputSystem.h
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

#include "EngineEvents.h"
#include "foxfire_export.h"
#include "Keymap.h"
#include "src/modules/engine/Core/SystemManager.h"
#include "src/modules/engine/Library/Stack.h"

/**
 * @brief Mouse buttons
 */
enum Buttons{
    BUTTON_LEFT,
    BUTTON_RIGHT,
    BUTTON_MIDDLE,
    MAX_BUTTONS
};

/**
 * @brief Input interface. Can be used as is if needed. Interfaces the EngineEvent system and handles user input.
 */
class FOXFIRE_API InputSystem final : public ISystem{
private:
    EngineEvents* engineEvents = nullptr;

    /** @brief Pressed state of each key. True is pressed. False is not pressed. */
    bool keyboardState[256]{};
    /** @brief The state of the key on the last frame. */
    bool previousKeyboardState[256]{};

    /** @brief Current mouse x position */
    short mouseX = 0;
    /** @brief Current mouse y position */
    short mouseY = 0;
    /** @brief Pressed state of each mouse button. */
    unsigned char mouseButtons[MAX_BUTTONS]{};
    /** @brief mouse x position on the last frame*/
    short previousMouseX = 0;
    /** @brief mouse y position on the last frame*/
    short previousMouseY = 0;
    /** @brief Pressed state of each mouse button on the last frame */
    bool previousMouseButtons[MAX_BUTTONS]{};

    Stack<Keymap> keymaps{};

    unsigned int getRequiredFlags();

protected:
    /**
     * @brief
     * @param button The button to check
     * @return True if the button was down on the last frame.
     */
    [[nodiscard]] bool wasButtonDown(Buttons button) const;
    /**
     * @brief
     * @param button The button to check
     * @return True if the button was up on the last frame.
     */
    [[nodiscard]] bool wasButtonUp(Buttons button) const;

    /**
     * @brief Returns the mouse position from the last frame.
     * @param x OUT the x position of the mouse.
     * @param y OUT the y position of the mouse.
     */
    void getPreviousMousePosition(int& x, int& y) const;

public:
    explicit InputSystem(const ULong size)
       : ISystem(size) {
        engineEvents = SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS);

        if (engineEvents == nullptr) {
            Logger::logFatal("Input system requires Engine Events System to be load prior.");
            throw;
        }
    }

    /**
     * @brief Called once each frame
     * @param deltaTime Time this frame took.
     */
    void update(double deltaTime);
    bool initializeSystem(ISystemConfig* config) override;
    void shutdownSystem() override;

    /**
     * @brief Called when the platform detects keyboard input
     * @param key The key that the user interacted with
     * @param bIsPressed Whether the key was pressed or released
     */
    void processKey(Keys key, bool bIsPressed);

    /**
     * @brief Called when the platform detects mouse input
     * @param button The button the user interacted with
     * @param bIsPressed Whether the button was pressed or released
     */
    void processButton(Buttons button, bool bIsPressed);

    /**
     * @brief Called when the platform detects mouse movement
     * @param x X pos of the mouse
     * @param y Y pos of the mouse
     */
    void processMouseMove(short x, short y);

    /**
     * @brief Called when the platform detects mouse scrolling
     * @param z Value of the mouse scroll
     */
    void processMouseScroll(char z) const;

    /**
     * @brief Returns the mouse position.
     * @param x OUT the x position of the mouse.
     * @param y OUT the y position of the mouse.
     */
    void getMousePosition(int& x, int& y) const;

    /**
     * @brief
     * @param key The key to check
     * @return True if the key is down.
     */
    bool isKeyDown(Keys key);
    /**
     * @brief
     * @param key The key to check
     * @return True if the key is up.
     */
    [[nodiscard]] bool isKeyUp(Keys key) const;
    /**
     * @brief
     * @param key The key to check
     * @return True if the key was down on the last frame.
     */
    [[nodiscard]] bool wasKeyDown(Keys key) const;
    /**
     * @brief
     * @param key The key to check
     * @return True if the key was up on the last frame.
     */
    [[nodiscard]] bool wasKeyUp(Keys key) const;
    /**
     * @brief
     * @param button The button to check
     * @return True if the button is down.
     */
    [[nodiscard]] bool isButtonDown(Buttons button) const;
    /**
     * @brief
     * @param button The button to check
     * @return True if the button is up.
     */
    [[nodiscard]] bool isButtonUp(Buttons button) const;

    void pushKeymap(Keymap *map);
    void pullKeymap();
};