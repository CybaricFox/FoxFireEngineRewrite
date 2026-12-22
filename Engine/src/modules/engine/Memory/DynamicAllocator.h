/**
*   @file DynamicAllocator.h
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
#include "FreeList.h"
#include "foxfire_export.h"

struct AllocationHeader {
    void* start = nullptr;
    unsigned short alignment = 0;
};

/**
 * @brief Memory Allocator for allocating different size objects to one area of memory. It saves a pointer to every
 * allocation and reuses freed space.
 */
class FOXFIRE_API DynamicAllocator {
private:
    /** @brief The memory available for allocation. Starts after the free list nodes */
    void* memoryBlock = nullptr;
    ULong totalSize = 0;
    FreeList freeList{};

    ULong getHeaderSize();

public:
    DynamicAllocator() = default;
    DynamicAllocator(const unsigned long size, void *memory) {initialize(size, memory);}
    ~DynamicAllocator() = default;

    DynamicAllocator(const DynamicAllocator&) = delete;
    DynamicAllocator& operator=(const DynamicAllocator&) = delete;

    DynamicAllocator(DynamicAllocator&&) = delete;
    DynamicAllocator& operator=(DynamicAllocator&&) = delete;

    void initialize(ULong size, void *memory);
    void shutdown();

    static ULong getMemoryRequirement(ULong size);

    /**
     * @brief Returns the amount of free space remaining for allocation.
     * @return
     */
    [[nodiscard]] ULong getFreeSpace() const {
        return freeList.getFreeSpace();
    }
    bool getSizeAndAlignment(void* memory, ULong& outSize, unsigned short& outAlignment);
    [[nodiscard]] ULong getTotalSpace() const {return totalSize;}

    /**
     * @brief Allocates an object to memory.
     * @param size Size of the object.
     * @param alignment
     * @return Pointer to the memory location.
     */
    [[nodiscard]] void* allocate(ULong size, unsigned short alignment = 1);

    /**
     * @brief Frees an object in memory.
     * @param memory
     * @param size Size of the object. If memory is aligned, no size is needed.
     * @return
     */
    bool free(void* memory);

};
