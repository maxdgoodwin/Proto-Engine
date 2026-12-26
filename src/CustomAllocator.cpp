#include "CustomAllocator.hpp"

CustomAllocator::CustomAllocator(int slotSize, int slotCount)
    : slotSize(slotSize), slotCount(slotCount), usedCount(0) {
    // Allocate one large contiguous block of memory
    memory = new char[slotSize * slotCount];
    // Track which slots are used
    used = new bool[slotCount];
    std::memset(used, 0, slotCount * sizeof(bool));
    earliestFreeSlot = 0;
    highestUsedIdx = -1;
}

CustomAllocator::~CustomAllocator() {
    delete[] memory;
    delete[] used;
}

void CustomAllocator::resize() {
    char* newMemory = new char[slotSize * slotCount * 2];
    bool* newUsed = new bool[slotCount * 2];
    std::memset(newUsed, false, slotCount * 2 * sizeof(bool));
    std::memcpy(newMemory, memory, slotSize * slotCount);
    std::memcpy(newUsed, used, slotCount * sizeof(bool));
    slotCount *= 2;
    delete[] memory;
    delete[] used;
    memory = newMemory;
    used = newUsed;
}

int CustomAllocator::alloc() {
    // First-fit: find the first free slot
    if (earliestFreeSlot < slotCount && !used[earliestFreeSlot]) {
        used[earliestFreeSlot] = true;
        usedCount++;
        if (earliestFreeSlot > highestUsedIdx) {
            highestUsedIdx = earliestFreeSlot;
        }
        earliestFreeSlot++;
        return earliestFreeSlot - 1;  // Return the slot ID
    }
    for (int i = earliestFreeSlot; i < slotCount; i++) {
        if (!used[i]) {
            used[i] = true;
            usedCount++;
            earliestFreeSlot = i;
            if (i > highestUsedIdx) {
                highestUsedIdx = i;
            }
            return i;  // Return the slot ID
        }
    }
    return -1; // Pool is full
}

void CustomAllocator::freeSlot(int id, void* dummyVal) {
    // Bounds checking and ensure it was actually used
    if (id >= 0 && id < slotCount && used[id]) {
        used[id] = false;
        if (earliestFreeSlot > id) {
            earliestFreeSlot = id;
        }
        if (highestUsedIdx == id) {
            int temp = highestUsedIdx;
            for (int i = 0; i < temp; i++) {
                if (used[i]) {
                    highestUsedIdx = i;
                }
            }
        }
        std::memcpy(&memory[id * slotSize], dummyVal, slotSize);
        usedCount--;
    }
}

void CustomAllocator::freeSlotByAddress(void* address) {
    // Bounds checking and ensure it was actually used
    std::ptrdiff_t byte_diff = reinterpret_cast<const char*>(address) - memory;
    int offset = byte_diff / slotSize;
    if (address >= memory && address < memory + (slotCount * slotSize) && used[offset] && byte_diff % slotSize == 0) {
        used[offset] = false;
        if (earliestFreeSlot > offset) {
            earliestFreeSlot = offset;
        }
        if (highestUsedIdx == offset) {
            for (int i = 0; i < slotCount; i++) {
                if (used[i]) {
                    highestUsedIdx = i;
                }
            }
        }
        usedCount--;
    }
}

void* CustomAllocator::getPtr(int id) {
    // Convert slot ID to memory address
    return memory + (id * slotSize);
}

float CustomAllocator::getUsagePercent() const {
    if (slotCount == 0) {
        return 0.0f;
    }
    // Calculate percentage of pool in use
    return (float)usedCount / (float)slotCount * 100.0f;
}