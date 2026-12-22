//
// Created by cmorg on 8/5/2026.
//

#include "FreeList.h"

#include "FF_Memory.h"

void FreeList::initialize(const ULong size, ULong memoryRequirement, void *memory) {
    if (!memory) return;

    //This may become a point of issues
    ULong entries = size / (sizeof(void*) * sizeof(FreeListNode));
    if (entries == 0) entries = 1;

    //Free lists have a min memory recommendation. Warn the use if they are below this threshold.
    constexpr ULong minMemory = sizeof(FreeListNode) * 8;
    if (size < minMemory) {
        Logger::logWarn("FreeList detected the given memory block is smaller than " + toString(minMemory) + ". Using a free list here is not recommended.");
    }

    FF_Memory::ff_clear(memory, memoryRequirement);

    nodes = reinterpret_cast<FreeListNode*>(static_cast<unsigned char*>(memory));
    maxEntries = entries;
    totalSize = size;

    FF_Memory::ff_clear(nodes, sizeof(FreeListNode) * maxEntries);
    for (ULong i = 0; i < maxEntries; i++) {
        nodes[i].offset = 0;
        nodes[i].size = 0;
    }

    first = &nodes[0];
    first->offset = 0;
    first->size = size;
    first->next = nullptr;
}

bool FreeList::free(const ULong size, const ULong offset) {
    if (nodes == nullptr || size == 0 || offset >= totalSize || size > totalSize - offset) return false;

    const ULong end = offset + size;

    FreeListNode* prev = nullptr;
    FreeListNode* next = first;

    // Find the insertion position.
    while (next && next->offset < offset) {
        prev = next;
        next = next->next;
    }

    // Detect overlapping blocks and double frees.
    if ((prev && prev->size > offset - prev->offset) ||
        (next && end > next->offset)) {
        return false;
        }

    // Merge with the previous node.
    if (prev && prev->size == offset - prev->offset) {
        prev->size += size;

        // Merge with the next node as well.
        if (next && next->offset == end) {
            prev->size += next->size;
            prev->next = next->next;
            freeNode(*next);
        }
    }
    // Merge backwards into the next node.
    else if (next && next->offset == end) {
        next->offset = offset;
        next->size += size;
    }
    // A new node is actually required.
    else {
        FreeListNode* node = getNode();

        if (!node) {
            return false;
        }

        *node = FreeListNode{offset, size, next};

        if (prev) {
            prev->next = node;
        } else {
            first = node;
        }
    }

    return true;
}

void FreeList::clear() {
    if (!nodes) return;

    for (unsigned int i = 0; i < maxEntries; i++) {
        freeNode(nodes[i]);
    }

    first = &nodes[0];
    first->offset = 0;
    first->size = totalSize;
    first->next = nullptr;
}

void FreeList::freeNode(FreeListNode &node) {
    node.offset = 0;
    node.size = 0;
    node.next = nullptr;
}

//This function needs testing
bool FreeList::resize(void *newMemory, const ULong newSize, void*& outOldMemory) {
    if (!newMemory) return false;
    if (totalSize > newSize) return false;

    const ULong sizeDif = newSize - totalSize;
    ULong requiredNodes = 0;

    FreeListNode* oldNodes = nodes;
    const FreeListNode* oldFirst = first;

    outOldMemory = oldNodes;

    const ULong newMemoryRequirement = calculateMemoryRequirement(newSize);
    const ULong newMaxEntries = newMemoryRequirement / sizeof(FreeListNode);

    for (const FreeListNode* node = oldFirst; node != nullptr; node = node->next) {
        requiredNodes++;
    }

    if (sizeDif > 0) {
        if (!oldFirst) {
            requiredNodes++;
        } else {
            const FreeListNode* last = oldFirst;

            while (last->next) {
                last = last->next;
            }

            // If the last free block doesn't touch the old end,
            // resizing creates another free block.
            if (last->offset + last->size != totalSize) {
                requiredNodes++;
            }
        }
    }

    if (requiredNodes > newMaxEntries) {
        Logger::logError("FreeList resize does not have enough node entries.");
        return false;
    }

    // Initialize the NEW node storage.
    FF_Memory::ff_clear(newMemory,sizeof(FreeListNode) * newMaxEntries);

    auto* newNodes = static_cast<FreeListNode*>(newMemory);

    FreeListNode* newFirst = nullptr;
    FreeListNode* previous = nullptr;

    ULong nodeIndex = 0;

    // Copy existing free blocks.
    for (const FreeListNode* oldNode = oldFirst; oldNode != nullptr; oldNode = oldNode->next) {
        FreeListNode* newNode = &newNodes[nodeIndex++];

        newNode->offset = oldNode->offset;
        newNode->size = oldNode->size;
        newNode->next = nullptr;

        if (!newFirst) {
            newFirst = newNode;
        }

        if (previous) {
            previous->next = newNode;
        }

        previous = newNode;
    }

    // Add the newly available memory.
    if (sizeDif > 0) {
        if (!previous) {
            // The old free list was completely empty.
            FreeListNode* newNode = &newNodes[nodeIndex];

            newNode->offset = totalSize;
            newNode->size = sizeDif;
            newNode->next = nullptr;

            newFirst = newNode;
        } else if (previous->offset + previous->size == totalSize) {
            // Existing last free block touches the end.
            previous->size += sizeDif;
        } else {
            // Need a new free block at the end.
            FreeListNode* newNode = &newNodes[nodeIndex];

            newNode->offset = totalSize;
            newNode->size = sizeDif;
            newNode->next = nullptr;

            previous->next = newNode;
        }
    }

    // Commit the new FreeList state.
    nodes = newNodes;
    first = newFirst;
    maxEntries = newMaxEntries;
    totalSize = newSize;

    return true;
}

void FreeList::shutdown() {
    if (nodes != nullptr) {
        FF_Memory::ff_clear(nodes, sizeof(FreeListNode) * maxEntries);
    }

    nodes = nullptr;
    first = nullptr;
    maxEntries = 0;
    totalSize = 0;
}

bool FreeList::allocate(const ULong size, ULong& offset) {
    if (nodes == nullptr) return false;

    FreeListNode* node = first;
    FreeListNode* previous = nullptr;

    while (node) {
        //We found an exact match
        if (node->size == size) {
            offset = node->offset;
            FreeListNode* result = nullptr;
            if (previous) {
                previous->next = node->next;
                result = node;
            } else {
                result = first;
                first = node->next;
            }

            freeNode(*result);
            return true;
        }
        //Free space is larger than the request, use it.
        if (node->size > size) {
            offset = node->offset;
            node->size -= size;
            node->offset += size;
            return true;
        }

        previous = node;
        node = node->next;
    }

    //Not enough space!
    Logger::logWarn("FreeList could not find a memory block with enough free space. Requested: " + toString(size) + " Available: " + toString(getFreeSpace()));
    return false;
}
