//
// Created by cmorg on 8/12/2026.
//

#include "EntityManager.h"


EntityManager::EntityManager() {
    memorySize = DynamicAllocator::getMemoryRequirement(MEBIBYTES(1));
    memory = FF_Memory::ff_allocate_storage(memorySize, ECS, 1);
    allocator.initialize(MEBIBYTES(1), memory);
    instances.initialize();
}

EntityManager::~EntityManager() {
    for (EntityInstance* instance : instances) {
        if (instance->componentCount == 0) continue;

        auto component = reinterpret_cast<EntityComponent *>(reinterpret_cast<unsigned char *>(instance) + sizeof(EntityInstance));
        for (unsigned int i = 1; i <= instance->componentCount; i++) {
            const unsigned long size = component->getComponentSize();
            std::destroy_at(component);
            component = reinterpret_cast<EntityComponent *>(reinterpret_cast<unsigned char *>(component) + size);
        }

    }
    instances.shutdown();

    allocator.shutdown();

    if (memory) {
        FF_Memory::ff_free_storage(memory, memorySize, ECS, 1);
        memory = nullptr;
        memorySize = 0;
    }
}

void EntityManager::copyFromTemplate(Entity &entity, const unsigned int id) {
    unsigned long totalSize = sizeof(EntityInstance);
    for (EntityComponent* component : entity.components) {
        totalSize += component->getComponentSize();
    }

    void* location = allocator.allocate(totalSize);

    EntityInstance* instance = std::construct_at(static_cast<EntityInstance *>(location));
    instance->id = id;
    instance->totalSize = totalSize;

    //Push the memory location to the array for lookup later
    instances.push(instance);

    location = static_cast<unsigned char *>(location) + sizeof(EntityInstance);

    unsigned int newCount = 0;
    for (EntityComponent* component : entity.components) {
        component->copyTo(location);
        location = static_cast<unsigned char *>(location) + component->getComponentSize();
        newCount++;
    }

    instance->componentCount = newCount;

    count++;
}

void EntityManager::removeInstance(const unsigned int id) {
    EntityInstance* instance = nullptr;
    unsigned int index = 0;

    for (; index < instances.getLength(); index++) {
        if (instances[index]->id == id) {
            instance = instances[index];
            break;
        }
    }

    if (instance == nullptr) {
        Logger::logError("Cannot remove instance " + toString(id) + ". Failed to find instance.");
        return;
    }

    //Remove the lookup
    instances.pop(index);

    //Remove the old instance
    auto componentToRemove = reinterpret_cast<EntityComponent *>(reinterpret_cast<unsigned char *>(instance) + sizeof(EntityInstance));
    unsigned int newCount = 0;
    while (newCount < instance->componentCount) {
        const unsigned long componentSize = componentToRemove->getComponentSize();
        componentToRemove->onRemoveComponent(id);
        std::destroy_at(componentToRemove);
        componentToRemove = reinterpret_cast<EntityComponent*>(reinterpret_cast<unsigned char*>(componentToRemove) + componentSize);
        newCount++;
    }

    allocator.free(instance);
}
