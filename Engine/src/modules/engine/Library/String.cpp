//
// Created by cmorg on 10/5/2026.
//

#include "String.h"

#include "src/modules/engine/Memory/DynamicArray.h"
#include "src/modules/engine/Memory/FF_Memory.h"

// struct DebugString {
//     String* ptr = nullptr;
//     char* originalMessage = nullptr;
//
//     DebugString(String* newPtr, const char* copyMessage) {
//         ptr = newPtr;
//         if (strlen(copyMessage) == 0) return;
//         originalMessage = FF_Memory::ff_allocate_recursive<char>(ARRAY, strlen(copyMessage));
//         FF_Memory::ff_copy(originalMessage, copyMessage, strlen(copyMessage));
//     }
// };
//
// static DynamicArray<DebugString> stringDebug{};

void String::destroy() {
    if (string) {
        FF_Memory::ff_clear(string, sizeof(char) * (byteCount + 1));
        FF_Memory::ff_free_recursive<char>(string, STRING, byteCount + 1);
        string = nullptr;
    }

    byteCount = 0;

    // for (unsigned int i = 0; i < stringDebug.getLength(); i++) {
    //     if (stringDebug[i].ptr == this) {
    //         stringDebug[i].ptr = nullptr;
    //         stringDebug[i].originalMessage = nullptr;
    //         stringDebug.pop(i);
    //         break;
    //     }
    // }
}

void String::trim() {
    if (isEmpty()) return;

    for (ULong i = 0; i < byteCount; i++) {
        if (!isspace(string[i])) {
            const String temp = substringRight(i);
            setString(temp.getAsCharString(), temp.getSizeInBytes());
            break;
        }

        //If we reach this, then the line is just blank.
        if (i == byteCount - 1) {
            destroy();
            return;
        }
    }

    for (ULong i = byteCount - 1; i > 0; i--) {
        if (!isspace(string[i])) {
            const String temp = substringLeft(i);
            setString(temp.getAsCharString(), temp.getSizeInBytes());
            break;
        }
    }
}

String String::substringLeft(const ULong index) {
    if (index >= byteCount) {
        Logger::logError("Cannot create a substring. The index is greater than the size!");
        return *this;
    }

    String result{};

    const ULong newSize = index + 1;
    result.setString(string, newSize);

    return result;
}

String String::substringRight(const ULong index) {
    if (index >= byteCount) {
        Logger::logError("Cannot create a substring. The index is greater than the size!");
        return *this;
    }

    String result{};

    const ULong newSize = byteCount - index;
    result.setString(&string[index], newSize);

    return result;
}

void String::copy(const String &other, const ULong size) {
    ULong copySize = size;
    if (copySize == 0) copySize = other.getSizeInBytes();
    if (copySize > other.getSizeInBytes()) {
        copySize = other.getSizeInBytes();
        Logger::logWarn("Copy size is greater than the strings actual size! Copy size: " + toString(size) + " Actual Size: " + toString(other.getSizeInBytes()));
    }

    setString(other.getAsCharString(), copySize);
}

bool String::equalsIgnoreCase(const String &other) const {
    if (byteCount != other.getSizeInBytes()) return false;

    const char* ca = string;
    const char* cb = other.getAsCharString();

    for (int i = 0; i <= byteCount; i++) {
        if (std::tolower(static_cast<unsigned char>(ca[i])) != std::tolower(static_cast<unsigned char>(cb[i]))) return false;
    }

    return true;
}

bool String::equalsN(const String &other, const ULong amount, const ULong first) const {
    if (byteCount < amount + first || other.getSizeInBytes() < amount + first) return false;

    for (ULong i = 0; i < amount; i++) {
        if (string[i + first] != other[i + first]) return false;
    }

    return true;
}

bool String::equalsNIgnoreCase(const String &other, const ULong amount, const ULong first) const {
    if (byteCount < amount + first || other.getSizeInBytes() < amount + first) return false;

    const char* ca = string;
    const char* cb = other.getAsCharString();

    for (unsigned long i = 0; i < amount; i++) {
        if (std::tolower(static_cast<unsigned char>(ca[i + first])) != std::tolower(static_cast<unsigned char>(cb[i + first]))) {
            return false;
        }
    }

    return true;
}

unsigned int String::findAll(const char toFind) {
    ULong count = 0;
    for (const char& c : *this) {
        if (c == toFind) {
            count++;
        }
    }

    return count;
}

ULong String::find(const char toFind, unsigned int skip) const {
    for (ULong i = 0; i < byteCount; i++) {
        if (string[i] == toFind) {
            if (skip > 0) {
                skip--;
            } else {
                return i;
            }
        }
    }

    return INVALID_ID_U64;
}

ULong String::findLast(const char toFind) const {
    for (ULong i = byteCount; i > 0; i--) {
        if (string[i] == toFind) return i;
    }

    return INVALID_ID_U64;
}

unsigned int String::recursiveSplit(const char regex, String* strings) const {
    String remaining = *this;
    const unsigned int substrings = remaining.findAll(regex) + 1;

    if (strings == nullptr) {
        Logger::logError("Recursive split requires a non null array of strings!");
        return 0;
    }

    unsigned int stringCount = 0;
    while (!remaining.isEmpty()) {
        const ULong index = remaining.find(regex);

        //This should occur on the last substring.
        if (index == INVALID_ID_U64) {
            remaining.trim();
            strings[stringCount] = remaining;
            return substrings;
        }

        if (substrings == stringCount) {
            Logger::logFatal("A fatal error occurred while recursive substringing. Substring count surpassed allocation size! String: " + *this);
            return 0;
        }

        //prevents out of bounds errors
        if (index == 0) {
            strings[stringCount] = " ";
        } else {
            strings[stringCount] = remaining.substringLeft(index - 1);
        }

        strings[stringCount].trim();
        stringCount++;

        //Prevents out of bounds errors
        if (index == remaining.getSizeInBytes() - 1) {
            if (regex == ' ') {
                remaining = "#";
            } else {
                remaining = " ";
            }
        } else {
            remaining = remaining.substringRight(index + 1);
        }
    }

    Logger::logError("Recursive split reached the end of splitting without returning properly. " + *this + " -> is likely corrupt.");
    return 0;
}

bool String::getCodepoint(const ULong index, int &outCodepoint, unsigned char &outAdvance) const {
    unsigned char limit = 1;

    if (index >= byteCount) {
        Logger::logError("String::getCodepoint: index out of bounds.");
        return false;
    }

    //Make sure index does not leave the string
    while (limit < 4) { //We only support 4 bytes so limit cannot be greater than 4.
        if (index + limit == byteCount) {
            break;
        }
        limit++;
    }

    int codepoint = string[index];

    if (codepoint >= 0 && codepoint < 0x7F) {
        //ascii
        outAdvance = 1;
        outCodepoint = codepoint;
        return true;
    }
    if ((codepoint & 0xE0) == 0xC0 && limit >= 2) {
        //double byte
        codepoint = ((string[index] & 0b00011111) << 6) +
                    (string[index + 1] & 0b00111111);
        outAdvance = 2;
        outCodepoint = codepoint;
        return true;
    }
    if ((codepoint & 0xF0) == 0xE0 && limit >= 3) {
        //triple byte
        codepoint = ((string[index] & 0b00011111) << 12) +
                    ((string[index + 1] & 0b00111111) << 6) +
                    (string[index + 2] & 0b00111111);
        outAdvance = 3;
        outCodepoint = codepoint;
        return true;
    }
    if ((codepoint & 0xF8) == 0xF0 && limit >= 4) {
        //quad byte
        codepoint = ((string[index] & 0b00011111) << 18) +
                    ((string[index + 1] & 0b00111111) << 12) +
                        ((string[index + 2] & 0b00111111) << 6) +
                            (string[index + 3] & 0b00111111);
        outAdvance = 4;
        outCodepoint = codepoint;
        return true;
    }

    return false;
}

void String::setString(const char *newString, const ULong bytes) {
    destroy();

    if (!newString) return;

    byteCount = bytes;
    string = FF_Memory::ff_allocate_recursive<char>(STRING, byteCount + 1);
    FF_Memory::ff_copy(string, newString, sizeof(char) * byteCount);

    string[byteCount] = '\0';

    // if (stringDebug.getCapacity() == 0) {
    //     stringDebug.initialize(1);
    // }
    // stringDebug.push({this, newString});
}

void String::reserve(const ULong newSize) {
    if (string) {
        Logger::logWarn("Cannot reserve a string that is already created.");
        return;
    }

    byteCount = newSize;
    string = FF_Memory::ff_allocate_recursive<char>(STRING, newSize + 1);
    string[byteCount] = '\0';
}

// void String::getDebug(ULong allocation, ULong size) {
//     DynamicArray<DebugString*> important{1};
//     int counter = 2;
//     for (DebugString& debugString : stringDebug) {
//         if (debugString.originalMessage != nullptr) {
//             if (counter != 0) {
//                 counter--;
//                 continue;
//             }
//
//             important.push(&debugString);
//         }
//     }
//
//     Logger::logInfo("Breakpoint here.");
// }

String String::operator+(const String &other) const {
    String result{};

    if (isEmpty()) return other;
    if (other.isEmpty()) return *this;

    result.setString(string, byteCount + other.getSizeInBytes());

    FF_Memory::ff_copy(&result.string[byteCount], other.string, sizeof(char) * other.getSizeInBytes());
    result.string[result.byteCount] = '\0'; //We could just presume other has this at its end, but its safer to force it here.

    return result;
}

String & String::operator+=(const String &other) {
    if (other.isEmpty()) return *this;

    if (byteCount != 0) {
        const ULong oldByteCount = byteCount;
        char* temp = FF_Memory::ff_allocate_recursive<char>(ARRAY, oldByteCount);
        FF_Memory::ff_copy(temp, string, sizeof(char) * oldByteCount);
        const ULong newSize = oldByteCount + other.getSizeInBytes();

        setString(temp, newSize);

        FF_Memory::ff_free_recursive<char>(temp, ARRAY, oldByteCount);

        FF_Memory::ff_copy(&string[oldByteCount], other.string, sizeof(char) * other.getSizeInBytes());
    } else {
        setString(other.string, other.getSizeInBytes());
    }

    string[byteCount] = '\0';

    return *this;
}

bool String::operator==(const String &other) const {
    if (byteCount != other.byteCount) {
        return false;
    }

    for (ULong i = 0; i < byteCount; ++i) {
        if (string[i] != other.string[i]) {
            return false;
        }
    }

    return true;
}

char String::getAt(const ULong index) const {
    if (index >= byteCount) {
        Logger::logError("Cannot get character at " + toString(index) + "! String size: " + toString(byteCount));
        return 0;
    }

    return string[index];
}

unsigned int String::getSizeInUTF8() const {
    if (!string) return 0;

    unsigned int size = 0;

    for (ULong i = 0; i < INVALID_ID_U64; ++i) {
        size++;
        const int c = static_cast<unsigned char>(string[i]);

        if (c == 0) break;

        //This is ascii
        if (c >= 0 && c < 127) {
            i += 0;
        }
        //This is a double byte
        else if ((c & 0xE0) == 0xC0) {
            i += 1;
        }
        //This is a triple byte
        else if ((c & 0xF0) == 0xE0) {
            i += 2;
        }
        //This is a quad byte
        else if ((c & 0xF8) == 0xF0) {
            i += 3;
        } else {
            //5 and 6 byte is currently not supported. Return invalid.
            return 0;
        }
    }

    return size;
}

void String::setAt(const ULong index, const char value) const {
    if (!string) {
        Logger::logError("Cannot set " + toString(value) + " at " + toString(index) + " because string is null!");
        return;
    }

    //byteCount is the index of \0. DO NOT SET THE BYTECOUNT INDEX.
    if (index >= byteCount) {
        Logger::logError("Cannot set " + toString(value) + " at " + toString(index) + " because index is greater than the size!");
        return;
    }

    string[index] = value;
}

void String::clear() const {
    FF_Memory::ff_clear(string, sizeof(char) * byteCount); //This will not clear the \0.
}

