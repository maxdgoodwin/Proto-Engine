#include "properties.hpp"

Properties::Properties(int initLength) : propertyAllocator(sizeof(PropertyValue), initLength) {
    for (int i = 0; i < numberOfPropertyTypes; i++) {
        CustomAllocator* idAllocator = new CustomAllocator(sizeof(int), initLength);
        idAllocators.emplace_back(idAllocator);
        propertyRegistry[static_cast<PropertyType>(i)] = static_cast<int*>(idAllocator->getPtr(0));
    }
};

Properties::~Properties() {
    std::lock_guard<std::mutex> lock(mtx);
    for (CustomAllocator* idAllocator : idAllocators) {
        idAllocator->~CustomAllocator();
    }
    propertyAllocator.~CustomAllocator();
    propertyRegistry.clear();
    propertyValues.clear();
}

bool Properties::PropertyMapContains(const PropertyType propertyName, const int gameId) {
    std::lock_guard<std::mutex> lock(mtx);
    return propertyValues[propertyName].count(gameId) > 0;
}

const std::map<int, PropertyValue*>& Properties::GetPropertyValueMap(const PropertyType propertyName) {
    std::lock_guard<std::mutex> lock(mtx);
    return propertyValues[propertyName];
}

int Properties::GetPropertyMapSize(const PropertyType propertyName) {
    std::lock_guard<std::mutex> lock(mtx);
    return propertyValues[propertyName].size();
}

int Properties::GetGameObjIdx() {
    std::lock_guard<std::mutex> lock(mtx);
    return gameObjIdx;
}

const int* Properties::GetRegistryPointer(const PropertyType propertyName, int* length) {
    std::lock_guard<std::mutex> lock(mtx);
    *length = idAllocators[propertyName]->getHighestUsedIdx() + 1;
    return propertyRegistry[propertyName];
}

int Properties::CreateGameObj(std::pair<PropertyType, PropertyValue>* propList, int propListSize) {
    std::lock_guard<std::mutex> lock(mtx);
    int idx = 0;
    for (CustomAllocator* idAllocator : idAllocators) {
        if (idAllocator->getTotalCount() < idAllocator->getUsedCount() + 1) {
            idAllocator->resize();
            propertyRegistry[static_cast<PropertyType>(idx)] = static_cast<int*>(idAllocator->getPtr(0));
        }
        idx++;
    }
    bool resized = false;
    void* oldStartAddress = propertyAllocator.getPtr(0);
    while (propertyAllocator.getTotalCount() < propertyAllocator.getUsedCount() + propListSize) {
        propertyAllocator.resize();
        resized = true;
    }

    //move the address of every pointer forward or backward to the new memory address
    if (resized) {
        void* newStartAddress = propertyAllocator.getPtr(0);
        std::ptrdiff_t byte_diff = reinterpret_cast<const char*>(newStartAddress) - reinterpret_cast<const char*>(oldStartAddress);
        for (auto& valMap : propertyValues) {
            for (auto& valPtr : valMap.second) {
                char* offsetPtr = reinterpret_cast<char*>(valPtr.second);
                offsetPtr += byte_diff;
                valPtr.second = reinterpret_cast<PropertyValue*>(offsetPtr);
            }
        }
    }
    for (int i = 0; i < propListSize; i++) {
        //allocate the property value to the custom allocator then add it to the map
        int propID = propertyAllocator.alloc();
        void* mem = propertyAllocator.getPtr(propID);
        PropertyValue* propVal = new (mem) PropertyValue{propList[i].second};
        propertyValues[propList[i].first][gameObjIdx] = propVal;
        //allocate the id to the custom allocator then add it to the map
        int rawID = idAllocators[propList[i].first]->alloc();
        void* idMem = idAllocators[propList[i].first]->getPtr(rawID);
        new (idMem) int(gameObjIdx);
    }
    gameObjIdx++;
    return gameObjIdx - 1;
}

void Properties::addToRegistryOnly(PropertyType propType, int ID) {
    std::lock_guard<std::mutex> lock(mtx);
    if (idAllocators[propType]->getTotalCount() < idAllocators[propType]->getUsedCount() + 1) {
        idAllocators[propType]->resize();
    }
    int rawID = idAllocators[propType]->alloc();
    void* idMem = idAllocators[propType]->getPtr(rawID);
    new (idMem) int(ID);
}

bool Properties::DestroyGameObj(int objID) {
    std::lock_guard<std::mutex> lock(mtx);
    //erase the id from the registry
    for (int i = 0; i < numberOfPropertyTypes; i++) {
        PropertyType currentType = static_cast<PropertyType>(i);
        int allocatorSize = idAllocators[i]->getHighestUsedIdx();
        //find the index of the element to be deleted
        for (int j = 0; j < allocatorSize + 1; j++) {
            int* idx = static_cast<int *>(idAllocators[i]->getPtr(j));
            if (*idx == objID) {
                int dummyVal = -1;
                idAllocators[i]->freeSlot(j, &dummyVal);
                break;
            }
        }
        // Only free if objID actually has this property type
        auto it = propertyValues[currentType].find(objID);
        if (it != propertyValues[currentType].end()) {
            if (it->second != nullptr) {
                propertyAllocator.freeSlotByAddress(it->second);
            }
            propertyValues[currentType].erase(it);
        }
    }
    return 0;
}