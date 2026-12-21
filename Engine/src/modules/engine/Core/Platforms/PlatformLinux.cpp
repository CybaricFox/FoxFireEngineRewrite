//
// Created by cmorg on 9/26/2026.
//

#include "PlatformLinux.h"

#if FOXFIRE_PLATFORM_LINUX == 1

#include "dlfcn.h"
#include "fcntl.h"
#include "sys/stat.h"
#include "sys/sendfile.h"
#include <climits>
#include <cassert>
#include <unistd.h>

Keys PlatformLinux::translateKeycode(const unsigned int keyCode) {
    switch (keyCode) {
        case XK_BackSpace:
            return KEY_BACKSPACE;
        case XK_Return:
            return KEY_ENTER;
        case XK_Tab:
            return KEY_TAB;
            //case XK_Shift: return KEY_SHIFT;
            //case XK_Control: return KEY_CONTROL;

        case XK_Pause:
            return KEY_PAUSE;
        case XK_Caps_Lock:
            return KEY_CAPITAL;

        case XK_Escape:
            return KEY_ESCAPE;

            // Not supported
            // case : return KEY_CONVERT;
            // case : return KEY_NONCONVERT;
            // case : return KEY_ACCEPT;

        case XK_Mode_switch:
            return KEY_MODECHANGE;

        case XK_space:
            return KEY_SPACE;
        case XK_Prior:
            return KEY_PRIOR;
        case XK_Next:
            return KEY_NEXT;
        case XK_End:
            return KEY_END;
        case XK_Home:
            return KEY_HOME;
        case XK_Left:
            return KEY_LEFT;
        case XK_Up:
            return KEY_UP;
        case XK_Right:
            return KEY_RIGHT;
        case XK_Down:
            return KEY_DOWN;
        case XK_Select:
            return KEY_SELECT;
        case XK_Print:
            return KEY_PRINT;
        case XK_Execute:
            return KEY_EXECUTE;
        // case XK_snapshot: return KEY_SNAPSHOT; // not supported
        case XK_Insert:
            return KEY_INSERT;
        case XK_Delete:
            return KEY_DELETE;
        case XK_Help:
            return KEY_HELP;

        case XK_Meta_L:
            return KEY_LWIN;
        case XK_Meta_R:
            return KEY_RWIN;
            // case XK_apps: return KEY_APPS; // not supported

            // case XK_sleep: return KEY_SLEEP; //not supported

        case XK_KP_0:
            return KEY_NUMPAD0;
        case XK_KP_1:
            return KEY_NUMPAD1;
        case XK_KP_2:
            return KEY_NUMPAD2;
        case XK_KP_3:
            return KEY_NUMPAD3;
        case XK_KP_4:
            return KEY_NUMPAD4;
        case XK_KP_5:
            return KEY_NUMPAD5;
        case XK_KP_6:
            return KEY_NUMPAD6;
        case XK_KP_7:
            return KEY_NUMPAD7;
        case XK_KP_8:
            return KEY_NUMPAD8;
        case XK_KP_9:
            return KEY_NUMPAD9;
        case XK_multiply:
            return KEY_MULTIPLY;
        case XK_KP_Add:
            return KEY_ADD;
        case XK_KP_Separator:
            return KEY_SEPARATOR;
        case XK_KP_Subtract:
            return KEY_SUBTRACT;
        case XK_KP_Decimal:
            return KEY_DECIMAL;
        case XK_KP_Divide:
            return KEY_DIVIDE;
        case XK_F1:
            return KEY_F1;
        case XK_F2:
            return KEY_F2;
        case XK_F3:
            return KEY_F3;
        case XK_F4:
            return KEY_F4;
        case XK_F5:
            return KEY_F5;
        case XK_F6:
            return KEY_F6;
        case XK_F7:
            return KEY_F7;
        case XK_F8:
            return KEY_F8;
        case XK_F9:
            return KEY_F9;
        case XK_F10:
            return KEY_F10;
        case XK_F11:
            return KEY_F11;
        case XK_F12:
            return KEY_F12;
        case XK_F13:
            return KEY_F13;
        case XK_F14:
            return KEY_F14;
        case XK_F15:
            return KEY_F15;
        case XK_F16:
            return KEY_F16;
        case XK_F17:
            return KEY_F17;
        case XK_F18:
            return KEY_F18;
        case XK_F19:
            return KEY_F19;
        case XK_F20:
            return KEY_F20;
        case XK_F21:
            return KEY_F21;
        case XK_F22:
            return KEY_F22;
        case XK_F23:
            return KEY_F23;
        case XK_F24:
            return KEY_F24;

        case XK_Num_Lock:
            return KEY_NUMLOCK;
        case XK_Scroll_Lock:
            return KEY_SCROLL;

        case XK_KP_Equal:
            return KEY_NUMPAD_EQUAL;

        case XK_Shift_L:
            return KEY_LSHIFT;
        case XK_Shift_R:
            return KEY_RSHIFT;
        case XK_Control_L:
            return KEY_LCONTROL;
        case XK_Control_R:
            return KEY_RCONTROL;
        case XK_Alt_L:
            return KEY_LALT;
        case XK_Alt_R:
            return KEY_RALT;
        case XK_semicolon:
            return KEY_SEMICOLON;
        case XK_plus:
            return KEY_PLUS;
        case XK_comma:
            return KEY_COMMA;
        case XK_minus:
            return KEY_MINUS;
        case XK_period:
            return KEY_PERIOD;
        case XK_slash:
            return KEY_SLASH;
        case XK_grave:
            return KEY_GRAVE;
        case XK_a:
        case XK_A:
            return KEY_A;
        case XK_b:
        case XK_B:
            return KEY_B;
        case XK_c:
        case XK_C:
            return KEY_C;
        case XK_d:
        case XK_D:
            return KEY_D;
        case XK_e:
        case XK_E:
            return KEY_E;
        case XK_f:
        case XK_F:
            return KEY_F;
        case XK_g:
        case XK_G:
            return KEY_G;
        case XK_h:
        case XK_H:
            return KEY_H;
        case XK_i:
        case XK_I:
            return KEY_I;
        case XK_j:
        case XK_J:
            return KEY_J;
        case XK_k:
        case XK_K:
            return KEY_K;
        case XK_l:
        case XK_L:
            return KEY_L;
        case XK_m:
        case XK_M:
            return KEY_M;
        case XK_n:
        case XK_N:
            return KEY_N;
        case XK_o:
        case XK_O:
            return KEY_O;
        case XK_p:
        case XK_P:
            return KEY_P;
        case XK_q:
        case XK_Q:
            return KEY_Q;
        case XK_r:
        case XK_R:
            return KEY_R;
        case XK_s:
        case XK_S:
            return KEY_S;
        case XK_t:
        case XK_T:
            return KEY_T;
        case XK_u:
        case XK_U:
            return KEY_U;
        case XK_v:
        case XK_V:
            return KEY_V;
        case XK_w:
        case XK_W:
            return KEY_W;
        case XK_x:
        case XK_X:
            return KEY_X;
        case XK_y:
        case XK_Y:
            return KEY_Y;
        case XK_z:
        case XK_Z:
            return KEY_Z;
        case XK_0:
            return KEY_0;
        case XK_1:
            return KEY_1;
        case XK_2:
            return KEY_2;
        case XK_3:
            return KEY_3;
        case XK_4:
            return KEY_4;
        case XK_5:
            return KEY_5;
        case XK_6:
            return KEY_6;
        case XK_7:
            return KEY_7;
        case XK_8:
            return KEY_8;
        case XK_9:
            return KEY_9;
        default:
            return MAX_KEYS;
    }
}

const char * PlatformLinux::getLibraryPrefix() {
    return "./";
}
void PlatformLinux::updateWatches() {
    //This is valid since unregister clears the data.
    for (int i = 0; i < watches.getAssignedSize(); i++) {
        LinuxFileWatch* watch = watches.get(i);
        if (!watch || watch->id == INVALID_ID_U32) continue;

        struct stat info{};
        int result = stat(watch->filePath.getAsCharString(), &info);
        if (result != 0) {
            if (errno == ENOENT) {
                EngineEventContext context{};
                context.intData = i;
                SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->callEvent(PLATFORM_FILE_DELETED, context);
                Logger::logInfo("File watch no longer exists. Id: " + toString(i));
                unregisterFileWatch(i);
                continue;
            } else {
                Logger::logWarn("Unknown error occurred with file watch " + toString(i));
            }

            continue;
        }

        if (info.st_mtime - watch->lastWriteTime != 0) {
            Logger::logDebug("File updated.");
            watch->lastWriteTime = info.st_mtime;
            EngineEventContext context{};
            context.intData = i;
            ff_sleep(1000);
            SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->callEvent(PLATFORM_FILE_WRITTEN, context);
        }
    }
}


PlatformErrorCode PlatformLinux::closeHandles(const char* sourceFile, const char* destinationFile, const int sourceFD, const int destinationFD, const PlatformErrorCode code) {
    int result = 0;

    if (sourceFD != -1) {
        result = close(sourceFD);
        if (result != 0) {
            Logger::logError("Error closing source file " + String(sourceFile) + ".");
        }
    }
    if (destinationFD != -1) {
        result = close(destinationFD);
        if (result != 0) {
            Logger::logError("Error closing destination file " + String(destinationFile) + ".");
        }
    }

    return code;
}

void PlatformLinux::printConsoleMessage(const char *message, const unsigned char color) {
    std::string output;

    if (!(color > 4 || color < 0)) {
        const char* colors[] = {"0;41", "1;31", "1;33", "1;32", "1;34"};
        output = "\033[" + std::string(colors[color]) + "m" + message + "\033[0m";
    } else {
        output = message;
    }

    cout << output << endl;
}

void PlatformLinux::printConsoleError(const char *message, const unsigned char color) {
    std::string output;

    if (!(color > 4 || color < 0)) {
        const char* colors[] = {"0;41", "1;31", "1;33", "1;32", "1;34"};
        output = "\033[" + std::string(colors[color]) + "m" + message + "\033[0m";
    } else {
        output = message;
    }

    cerr << output << endl;

    if (color == 0) exit(-1);
}

double PlatformLinux::getAbsoluteTime() {
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC_RAW, &now);
    return static_cast<double>(now.tv_sec) + static_cast<double>(now.tv_nsec) * 0.000000001;
}

bool PlatformLinux::processMessages() {
    xcb_generic_event_t* event = nullptr;
    xcb_client_message_event_t* message;
    bool quitFlag = false;

    //Poll events until null is returned
    while ((event = xcb_poll_for_event(connection)) != nullptr) {
        //input events
        switch (event->response_type & ~0x80) {
            case XCB_KEY_PRESS:
            case XCB_KEY_RELEASE: {
                auto *keyEvent = reinterpret_cast<xcb_key_press_event_t *>(event);
                bool pressed = event->response_type == XCB_KEY_PRESS;
                const xcb_keycode_t code = keyEvent->detail;
                const KeySym keySym = XkbKeycodeToKeysym(
                    display,
                    code,
                    0,
                    code & ShiftMask ? 1 : 0
                );
                Keys key = translateKeycode(keySym);

                if (key == MAX_KEYS) {
                    Logger::logWarn("Linux failed to translate a key! Input will be ignored!");
                    break;
                }

                keyInputs.emplace(MAX_BUTTONS, key, pressed);
                break;
            }
            case XCB_BUTTON_PRESS:
            case XCB_BUTTON_RELEASE: {
                const auto *mouseEvent = reinterpret_cast<xcb_button_press_event_t *>(event);
                bool pressed = event->response_type == XCB_BUTTON_PRESS;
                Buttons mouseButton = MAX_BUTTONS;
                switch (mouseEvent->detail) {
                    case XCB_BUTTON_INDEX_1:
                        mouseButton = BUTTON_LEFT;
                        break;
                    case XCB_BUTTON_INDEX_2:
                        mouseButton = BUTTON_MIDDLE;
                        break;
                    case XCB_BUTTON_INDEX_3:
                        mouseButton = BUTTON_RIGHT;
                        break;
                    default: break;
                }

                if (mouseButton != MAX_BUTTONS) {
                    keyInputs.emplace(mouseButton, MAX_KEYS, pressed);
                }
                break;
            }
            case XCB_MOTION_NOTIFY: {
                auto *moveEvent = reinterpret_cast<xcb_motion_notify_event_t *>(event);
                mouseInputs.emplace(moveEvent->event_x, moveEvent->event_y, 0);
                break;
            }
            case XCB_CONFIGURE_NOTIFY: {
                const auto *configureEvent = reinterpret_cast<xcb_configure_notify_event_t *>(event);
                const unsigned short x = configureEvent->width;
                const unsigned short y = configureEvent->height;
                SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->resizeApplication(EngineEventContext{static_cast<short>(x), static_cast<short>(y)});
                break;
            }
            case XCB_CLIENT_MESSAGE: {
                message = reinterpret_cast<xcb_client_message_event_t *>(event);
                //Close window
                if (message->data.data32[0] == wm_delete_win) {
                    quitFlag = true;
                }
                break;
            }
            default: {
                break;
            }
        }

        free(event);
    }

    updateWatches();

    return !quitFlag;
}

void PlatformLinux::getRequiredExtensions(DynamicArray<const char *> &extensions) {
    extensions.push("VK_KHR_xcb_surface");
}

void PlatformLinux::ff_sleep(const unsigned long ms) {
#if _POSIX_C_SOURCE >= 199309L
    timespec ts{};
    ts.tv_sec = static_cast<long>(ms) / 1000;
    ts.tv_nsec = static_cast<long>(ms % 1000) * 1000 * 1000;
    nanosleep(&ts, nullptr);
#else
    if (ms >= 1000) {
        sleep(ms / 1000);
    }
    usleep((ms % 1000) * 1000);
#endif
}

bool PlatformLinux::initialize(const String &applicationName, const int x, const int y, const int width, const int height) {
    IPlatformState::initialize(applicationName, x, y, width, height);

    display = XOpenDisplay(nullptr);
    XSetEventQueueOwner(display, XCBOwnsEventQueue);

    //Turn off repeating keys
    XAutoRepeatOff(display);

    connection = XGetXCBConnection(display);

    if (xcb_connection_has_error(connection)) {
        printConsoleError("Failed to connect to X server via XCB", 0);
        return false;
    }

    //Data from server
    const struct xcb_setup_t *setup = xcb_get_setup(connection);

    //Loop through screens
    xcb_screen_iterator_t iter = xcb_setup_roots_iterator(setup);
    constexpr int constScreen = 0;
    for (int i = constScreen; i > 0; i--) {
        xcb_screen_next(&iter);
    }

    //Assign screens
    screen = iter.data;

    window = xcb_generate_id(connection);

    //Register events
    //Fills background color
    constexpr unsigned int eventMask = XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK;
    //Keyboard and mouse
    constexpr unsigned int eventValues = XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_BUTTON_RELEASE |
                                         XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_KEY_RELEASE |
                                         XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_POINTER_MOTION |
                                         XCB_EVENT_MASK_STRUCTURE_NOTIFY;
    //Background color, followed by events
    const unsigned int values[] = {screen->black_pixel, eventValues};

    //Create the window
    xcb_void_cookie_t cookie = xcb_create_window(
        connection,
        XCB_COPY_FROM_PARENT,
        window,
        screen->root,
        static_cast<int16_t>(x),
        static_cast<int16_t>(y),
        width,
        height,
        0,
        XCB_WINDOW_CLASS_INPUT_OUTPUT,
        screen->root_visual,
        eventMask,
        values
    );

    //Change the title
    xcb_change_property(
        connection,
        XCB_PROP_MODE_REPLACE,
        window,
        XCB_ATOM_WM_NAME,
        XCB_ATOM_STRING,
        8,
        applicationName.getSizeInBytes(),
        applicationName.getAsCharString()
    );

    const xcb_intern_atom_cookie_t deleteCookie = xcb_intern_atom(connection, 0, 16, "WM_DELETE_WINDOW");
    const xcb_intern_atom_cookie_t protocolCookie = xcb_intern_atom(connection, 0, 12, "WM_PROTOCOLS");
    const xcb_intern_atom_reply_t *deleteReply = xcb_intern_atom_reply(connection, deleteCookie, nullptr);
    const xcb_intern_atom_reply_t *protocolReply = xcb_intern_atom_reply(
        connection, protocolCookie, nullptr);
    wm_delete_win = deleteReply->atom;
    wm_protocols = protocolReply->atom;

    xcb_change_property(
        connection,
        XCB_PROP_MODE_REPLACE,
        window,
        protocolReply->atom,
        4,
        32,
        1,
        &deleteReply->atom
    );

    xcb_map_window(connection, window);

    if (const int streamResult = xcb_flush(connection); streamResult <= 0) {
        String string = "Failed to flush XCB connection" + toString(streamResult);
        printConsoleError(string.getAsCharString(), 0);
        return false;
    }

    return true;
}

void PlatformLinux::shutdown() {
    IPlatformState::shutdown();

    //Turn on repeating keys since this seems to toggle it in the os itself
    XAutoRepeatOn(display);
    xcb_destroy_window(connection, window);
}

void *PlatformLinux::allocate(const unsigned long size, bool align) {
    return malloc(size);
}

void PlatformLinux::freeMemory(void *memory, bool align) {
    free(memory);
}

void PlatformLinux::clear(void *memory, const unsigned long size) {
    memset(memory, 0, size);
}

int PlatformLinux::getProcessorCount() {
    const int processorCount = get_nprocs_conf();
    const int processorsAvailable = get_nprocs();
    Logger::logInfo(toString(processorCount) + " processors found. " + toString(processorsAvailable) + " are available.");
    return processorsAvailable;
}

bool PlatformLinux::createThread(const ThreadFunction threadFunction, void *params, const bool autoDetach, Thread &outThread) {
    if (threadFunction == nullptr) return false;

    int result = pthread_create(reinterpret_cast<pthread_t *>(&outThread.id), nullptr, reinterpret_cast<void* (*)(void *)>(threadFunction), params);
    if (result != 0) {
        switch (result) {
            case EAGAIN: {
                Logger::logError("Failed to create thread. Not enough resources.");
                return false;
            }
            case EINVAL: {
                Logger::logError("Failed to create thread. Invalid settings.");
                return false;
            }
            default: {
                Logger::logError("Failed to create thread. Unknown error: " + toString(result));
                return false;
            }
        }
    }

    Logger::logDebug("Thread created with id " + toString(outThread.id) + ".");

    if (!autoDetach) {
        outThread.data = allocate(sizeof(ULong), false);
        *static_cast<ULong *>(outThread.data) = outThread.id;
    } else {
        result = pthread_detach(outThread.id);
        if (result != 0) {
            switch (result) {
                case EINVAL: {
                    Logger::logError("Failed to detach thread. Thread is not joinable.");
                    return false;
                }
                case ESRCH: {
                    Logger::logError("Failed to detach thread. Thread not found.");
                    return false;
                }
                default: {
                    Logger::logError("Failed to detach thread. Unknown error: " + toString(result));
                    return false;
                }
            }
        }
    }

    return true;
}

void PlatformLinux::destroyThread(Thread &thread) {
    cancelThread(thread);
}

void PlatformLinux::cancelThread(Thread &thread) {
    if (!thread.data) return;

    const int result = pthread_cancel(*static_cast<pthread_t *>(thread.data));
    if (result != 0) {
        switch (result) {
            case ESRCH: {
                Logger::logError("Failed to cancel thread: " + toString(thread.id) + ". Thread not found.");
                break;
            }
            default: {
                Logger::logError("Failed to cancel thread. Unknown error: " + toString(result));
                break;
            }
        }
    }

    freeMemory(thread.data, false);
    thread.data = nullptr;
    thread.id = 0;
}

void PlatformLinux::detachThread(Thread &thread) {
    if (!thread.data) return;

    const int result = pthread_detach(thread.id);
    if (result != 0) {
        switch (result) {
            case EINVAL: {
                Logger::logError("Failed to detach thread. Thread is not joinable.");
                break;
            }
            case ESRCH: {
                Logger::logError("Failed to detach thread. Thread not found.");
                break;
            }
            default: {
                Logger::logError("Failed to detach thread. Unknown error: " + toString(result));
                break;
            }
        }
    }

    freeMemory(thread.data, false);
    thread.data = nullptr;
}

bool PlatformLinux::isThreadActive(Thread &thread) {
    return thread.data != nullptr;
}

void PlatformLinux::pauseThread(Thread &thread, const ULong ms) {
    ff_sleep(ms);
}

ULong PlatformLinux::getCurrentThreadId() {
    return pthread_self();
}

bool PlatformLinux::createMutex(Mutex &outMutex) {
    auto* mutex = static_cast<pthread_mutex_t*>(
        allocate(sizeof(pthread_mutex_t), false));

    const int result = pthread_mutex_init(mutex, nullptr);
    if (result != 0) {
        freeMemory(mutex, false);
        outMutex.data = nullptr;
        Logger::logError("Failed to create mutex.");
        return false;
    }

    outMutex.data = mutex;
    return true;
}

void PlatformLinux::destroyMutex(Mutex &mutex) {
    const int result = pthread_mutex_destroy(static_cast<pthread_mutex_t *>(mutex.data));
    switch (result) {
        case 0: break;
        case EBUSY: {
            Logger::logError("Failed to destroy mutex. Mutex is locked or referenced.");
            break;
        }
        case EINVAL: {
            Logger::logError("Failed to destroy mutex. Invalid Mutex.");
            break;
        }
        default: {
            Logger::logError("Failed to destroy mutex. Unknown error: " + toString(result));
            break;
        }
    }

    freeMemory(mutex.data, false);
    mutex.data = nullptr;
}

bool PlatformLinux::lockMutex(Mutex &mutex) {
    const int result = pthread_mutex_lock(static_cast<pthread_mutex_t *>(mutex.data));
    switch (result) {
        case 0: return true;
        case EOWNERDEAD: {
            Logger::logError("Failed to lock mutex. The owning thread was terminated while the mutext was still alive.");
            return false;
        }
        case EAGAIN: {
            Logger::logError("Failed to lock mutex. The maximum number of recursive mutex locks has been reached.");
            return false;
        }
        case EBUSY: {
            Logger::logError("Failed to lock mutex. The mutex is already locked.");
            return false;
        }
        case EDEADLK: {
            Logger::logError("Failed to lock mutex. The thread is dead locked.");
            return false;
        }
        default: {
            Logger::logError("Failed to lock mutex. Unknown error: " + toString(result));
            return false;
        }
    }
}

bool PlatformLinux::unlockMutex(Mutex &mutex) {
    if (mutex.data == nullptr) return false;

    const int result = pthread_mutex_unlock(static_cast<pthread_mutex_t *>(mutex.data));
    switch (result) {
        case 0: return true;
        case EOWNERDEAD: {
            Logger::logError("Failed to unlock mutex. Owning thread was terminated while the mutex was still alive.");
            return false;
        }
        case EPERM: {
            Logger::logError("Failed to unlock mutex. The current thread does not own the mutex.");
            return false;
        }
        default: {
            Logger::logError("Failed to unlock mutex. Unknown error: " + toString(result));
            return false;
        }
    }
}

bool PlatformLinux::loadLibrary(const String name, PluginLibrary &outContext) {
    if (name.isEmpty()) return false;

    const String location = "Plugins/" + name;
    const String tempLocation = "Plugins/Temp/" + name + "_temp" + getLibraryExtension();

    PlatformErrorCode code = PLATFORM_ERROR_FILE_LOCKED;
    while (code == PLATFORM_ERROR_FILE_LOCKED) {
        code = copyFile((location + getLibraryExtension()).getAsCharString(), tempLocation.getAsCharString(), true);
        if (code == PLATFORM_ERROR_FILE_LOCKED) {
            ff_sleep(100);
        }
    }

    if (code != PLATFORM_NO_ERROR) {
        Logger::logError("Failed to copy library " + name + ".");
        return false;
    }

    void* module = dlopen(tempLocation.getAsCharString(), RTLD_NOW | RTLD_LOCAL);
    if (!module) {
        const char* error = dlerror();
        Logger::logError("Linux failed to load library: " + tempLocation);
        Logger::logError(error ? error : "Unknown loader error.");
        return false;
    }

    dlerror(); // Clear any previous loader error.
    const auto createPlugin =
        reinterpret_cast<CreatePlugin>(dlsym(module, "createPlugin"));
    const char* error = dlerror();

    dlerror();
    const auto destroyPlugin =
        reinterpret_cast<DestroyPlugin>(dlsym(module, "destroyPlugin"));
    error = error ? error : dlerror();

    if (error || !createPlugin || !destroyPlugin) {
        dlclose(module);
        Logger::logError("Linux plugin is missing a required entry point.");
        return false;
    }

    auto* plugin = createPlugin();
    if (!plugin) {
        dlclose(module);
        Logger::logError("Linux plugin creation failed.");
        return false;
    }

    outContext.plugin = plugin;
    outContext.destructor = destroyPlugin;
    outContext.size = sizeof(module);
    outContext.data = module;
    outContext.name = name;
    outContext.fileName = name + "_temp" + getLibraryExtension();

    return true;
}

bool PlatformLinux::unloadLibrary(PluginLibrary &library) {
    if (library.name.isEmpty() || !library.data) return false;

    if (library.destructor && library.plugin) {
        library.destructor(library.plugin);
        library.plugin = nullptr;
        library.destructor = nullptr;
    }

    if (dlclose(library.data) != 0) {
        Logger::logError("Linux failed to unload library.");
        return false;
    }

    library.data = nullptr;
    library.size = 0;
    library.name.destroy();
    library.fileName.destroy();

    return true;
}

const char * PlatformLinux::getLibraryExtension() {
    return ".so";
}

bool PlatformLinux::registerFileWatch(const char *path, unsigned int &outId) {
    outId = INVALID_ID_U32;

    if (!path) return false;

    if (!watches.isInitialized()) {
        watches.initialize(1);
    }

    struct stat info{};
    const int result = stat(path, &info);
    if (result != 0) {
        //if (errno == ENOENT) {}
        return false;
    }

    const unsigned int index = watches.assign();
    LinuxFileWatch& watch = *watches.get(index);
    watch.id = index;
    watch.filePath = path;
    watch.lastWriteTime = info.st_mtime;
    outId = index;
    return true;
}

bool PlatformLinux::unregisterFileWatch(const unsigned id) {
    LinuxFileWatch& watch = *watches.get(id);
    watch.id = INVALID_ID_U32;
    watch.filePath.destroy();
    watch.lastWriteTime = {};

    watches.release(id);

    return true;
}

PlatformErrorCode PlatformLinux::copyFile(const char *source, const char *destination, bool overwrite) {
    PlatformErrorCode code = PLATFORM_NO_ERROR;
    int sourceFD = -1;
    int destinationFD = -1;

    sourceFD = open(source, O_RDONLY);
    if (sourceFD == -1) {
        if (errno == ENOENT) {
            Logger::logError("Source file " + String(source) + " does not exist.");
        }

        return PLATFORM_ERROR_FILE_NOT_FOUND;
    }

    struct stat sourceStat{};
    int result = fstat(sourceFD, &sourceStat);
    if (result != 0) {
        if (errno == ENOENT) {
            Logger::logError("Source file " + String(source) + " does not exist.");
        }

        code = PLATFORM_ERROR_FILE_NOT_FOUND;
        return closeHandles(source, destination, sourceFD, destinationFD, code);
    }

    auto size = static_cast<ULong>(sourceStat.st_size);

    destinationFD = open(destination, O_WRONLY | O_CREAT);
    if (destinationFD == -1) {
        if (errno == ENOENT) {
            Logger::logError("Destination file " + String(destination) + " could not be created.");
        }

        code = PLATFORM_ERROR_FILE_LOCKED;
        return closeHandles(source, destination, sourceFD, destinationFD, code);
    }

    while (size > 0) {
        ssize_t sent = sendfile(destinationFD, sourceFD, nullptr, size >= SSIZE_MAX ? SSIZE_MAX : static_cast<size_t>(size));
        if (sent < 0) {
            if (errno != EINVAL && errno != ENOSYS) {
                code = PLATFORM_ERROR_UNKNOWN;
                return closeHandles(source, destination, sourceFD, destinationFD, code);
            } else {
                break;
            }
        } else {
            assert(static_cast<size_t>(sent) <= size && "Assertion failed! Sent is greater than size!");
            size -= static_cast<size_t>(sent);
        }
    }

    result = fstat(sourceFD, &sourceStat);
    if (result != 0) {
        code = PLATFORM_ERROR_FILE_NOT_FOUND;
        return closeHandles(source, destination, sourceFD, destinationFD, code);
    } else {
        timeval destinationTimes[2]{};
        destinationTimes[0].tv_sec = sourceStat.st_atime;
        destinationTimes[0].tv_usec = sourceStat.st_atim.tv_nsec / 1000;
        destinationTimes[1].tv_sec = sourceStat.st_mtime;
        destinationTimes[1].tv_usec = sourceStat.st_mtim.tv_nsec / 1000;
        result = futimes(destinationFD, destinationTimes);

        if (result != 0) {
            code = PLATFORM_ERROR_FILE_LOCKED;
            return closeHandles(source, destination, sourceFD, destinationFD, code);
        }
    }

    result = fchmod(destinationFD, sourceStat.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO));
    if (result != 0) {
        code = PLATFORM_ERROR_FILE_LOCKED;
        return closeHandles(source, destination, sourceFD, destinationFD, code);
    }

    return closeHandles(source, destination, sourceFD, destinationFD, code);
}

#endif
