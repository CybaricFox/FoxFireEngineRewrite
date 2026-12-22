/**
*   @file ReusableArray.h
 *  @layer Engine
 *  @module Library
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 08-05-2026
 *
 *  @copyright (c) 2026
 */

#pragma once
#include "src/modules/engine/Memory/DynamicArray.h"

//A type of dynamic array that does not delete values when they are no longer in use.
//Values are kept for reuse later on. Release frees the index. Assign checks for freed indexes first and then emplaces a new value if no indexes are free.
/**
 * @brief A dynamic array that reuses cleared elements instead of freeing them.
 * Cleared elements are priorized over creating new elements when available.
 * @tparam T Type of the element to store
 */
template<typename T>
class ReusableArray {
private:
    /** @brief stores the type */
    DynamicArray<T> data{};
    /** @brief array of indexes that were previously cleared. */
    DynamicArray<unsigned int> freeIndexes{};

public:
    void initialize(unsigned int initialCapacity) {
        data.initialize(initialCapacity, REUSABLE_ARRAY);
        freeIndexes.initialize(0, REUSABLE_ARRAY);
    }
    void shutdown() {
        freeIndexes.shutdown();
        data.shutdown();
    }

    /**
     * @brief Assigns an index to be used. Prioritizes cleared indexes over creating new ones.
     * @return The index that is now available for use.
     */
    unsigned int assign() {
        unsigned int index = INVALID_ID_U32;

        if (freeIndexes.isEmpty()) {
            index = data.getLength();
            data.emplace();
        } else {
            index = freeIndexes[freeIndexes.getLength() - 1];
            freeIndexes.popBack();
        }

        return index;
    }

    /**
     * @brief Clears an index. Does not destroy the contained object.
     * @param index The index to clear
     */
    void release(const unsigned int index) {
        freeIndexes.push(index);
    }

    /**
     * @brief Gets the element stored at an index.
     * @param index The index of the element
     * @return Reference to the element at that index. If the index is in the free indexes array, nullptr will be returned.
     */
    T* get(unsigned int index) {
        if (index >= data.getLength()) return nullptr;
        for (const unsigned int i : freeIndexes) {
            if (index == i) return nullptr;
        }
        return &data[index];
    }

    /**
     * @brief Fetches the DynamicArray used to store the elements. Meant for use in for loops.
     * @return Reference to the dynamic array that stores the elements.
     */
    DynamicArray<T>& getData() {return data;}

    /**
     * @brief Returns the number of assigned indexes. Only includes indexes that are currently assigned. Freed indexes are not included.
     * @return
     */
    unsigned int getCount() {
        return data.getLength() - freeIndexes.getLength();
    }

    /**
     * @brief Returns the length of the data array. This includes assigned indexes and previously assigned indexes.
     *        Indexes that were never assigned are not included.
     * @return
     */
    unsigned int getAssignedSize() {
        return data.getLength();
    }

    void clear() {
        data.clear();
        freeIndexes.clear();
    }

    bool isInitialized() {return data.getCapacity() > 0;}
};
