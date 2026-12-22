/**
 *  @file FreeList.h
 *  @layer Engine
 *  @module Memory
 *  @author CybaricFox
 *  @brief
 *  @version 1.0
 *  @date 08-05-2026
 *
 *  @copyright (c) 2026
 */

#pragma once
#include "src/modules/engine/Library/Logger.h"

/**
 * @brief Used within FreeLists to track free memory allocations within the list.
 */
struct FreeListNode {
    ULong offset = 0;
    ULong size = 0;
    FreeListNode* next = nullptr;
};

/**
 * @brief A FreeList allocates memory data for tracking purposes. A Free List tracks freed memory
 * to be re-allocated in the future.
 */
class FreeList {
private:
    /** @brief The total size of the FreeList's memory block*/
    ULong totalSize = 0;
    /** @brief The maximum number of nodes*/
    ULong maxEntries = 0;
    /** @brief Pointer to the first node in the list*/
    FreeListNode* first = nullptr;
    /** @brief The part of the memory block that contains the list of nodes.*/
    FreeListNode* nodes = nullptr;

    /**
     * @brief Gets the next free node in the FreeList.
     * @return Pointer to the next free node.
     */
    [[nodiscard]] FreeListNode* getNode() const {
        for (ULong i = 0; i < maxEntries; i++) {
            if (nodes[i].size == 0) {
                nodes[i].next = nullptr;
                nodes[i].offset = 0;
                return &nodes[i];
            }
        }

        return nullptr;
    }

    /**
     * @brief clears all nodes and resets the list
     */
    void clear();

    /**
     * @brief Resets a node
     * @param node The node to reset
     */
    void freeNode(FreeListNode& node);

public:
    FreeList() = default;
    FreeList(const ULong size, const ULong memoryRequirement, void* memory){initialize(size, memoryRequirement, memory);}
    ~FreeList() = default;

    FreeList(const FreeList&) = delete;
    FreeList& operator=(const FreeList&) = delete;

    FreeList(FreeList&&) = delete;
    FreeList& operator=(FreeList&&) = delete;

    /**
     * @brief Destructs the Free List and clears the memory allocation. Does not de-allocate the memory block!
     */
    void shutdown();

    /**
     * Gets the memory requirement of the FreeList
     * @param size Size of the allocated memory.
     * @return Number of bytes required in memory.
     */
    static ULong calculateMemoryRequirement(const ULong size) {
        ULong entries = size / (sizeof(void*) * sizeof(FreeListNode));
        if (entries == 0) entries = 1;
        return sizeof(FreeListNode) * entries;
    }

    /**
     * @brief Creates a free list using an allocated block of memory.
     * @param size Size of the memory block
     * @param memoryRequirement Required size of the memory block to create this FreeList
     * @param memory Where the nodes memory begins
     * @return A pointer to a FreeList
     */
    void initialize(ULong size, ULong memoryRequirement, void *memory);

    /**
     * @brief Returns the amount of free space left in this FreeList.
     * @return remaining bytes
     */
    [[nodiscard]] ULong getFreeSpace() const {
        if (nodes == nullptr) return 0;

        ULong runningTotal = 0;
        const FreeListNode* node = first;
        while (node) {
            runningTotal += node->size;
            node = node->next;
        }

        return runningTotal;
    }

    /**
     * @brief Allocates memory allocation data to the list.
     * @param size size of the memory allocation
     * @param offset OUT number of bytes from the first node
     * @return True on success, false on failure
     */
    bool allocate(ULong size, ULong &offset);

    /**
    * @brief Frees a node in the list
    * @param size size of the allocation
    * @param offset number of bytes from the first node
    * @return True on success, False on failure
    */
    bool free(ULong size, ULong offset);

    bool resize(void *newMemory, ULong newSize, void *&outOldMemory);
};