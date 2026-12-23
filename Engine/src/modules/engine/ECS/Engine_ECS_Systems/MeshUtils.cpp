//
// Created by cmorg on 10/2/2026.
//

#include "MeshUtils.h"

#include "src/modules/engine/ECS/EntityComponentSystem.h"
#include "src/modules/engine/Library/GeometryUtils.h"
#include "src/modules/engine/Resources/ResourceSystem.h"

InstanceTracker<Mesh> MeshUtils::meshIdGenerator{};

unsigned int MeshUtils::loadMeshSuccess(void *params) {
    MeshParams& meshParams = *static_cast<MeshParams *>(params);
    const auto geometryConfigs = static_cast<DynamicArray<GeometryConfig>*>(meshParams.meshResource.data);

    Mesh& mesh = *meshParams.mesh;
    GeometrySystem& geometrySystem = *SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY);

    mesh.geometryCount = meshParams.meshResource.dataSize;
    mesh.geometries.initialize(mesh.geometryCount);
    for (unsigned int i = 0; i < mesh.geometryCount; i++) {
        mesh.geometries.push(&geometrySystem.acquireGeometry((*geometryConfigs)[i], true));
    }

    mesh.generation = 0;

    Logger::logDebug("Successfully loaded mesh " + meshParams.name);

    SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->unload(meshParams.meshResource);

    return 0;
}

unsigned int MeshUtils::loadMeshFailed(void *params) {
    MeshParams& meshParams = *static_cast<MeshParams *>(params);
    Logger::logError("Failed to load mesh " + meshParams.name);
    SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->unload(meshParams.meshResource);
    return 0;
}

bool MeshUtils::loadMeshStart(void *params, void *result) {
    MeshParams& meshParams = *static_cast<MeshParams *>(params);

    const bool loadResult = SystemManager::getSystem<ResourceSystem>(SYSTEM_TYPE_RESOURCE)->load(meshParams.name, RESOURCE_TYPE_MESH, meshParams.meshResource, nullptr);

    meshParams.copyTo(static_cast<IThreadParam *>(result));

    return loadResult;
}

void MeshUtils::shutdownIdTracker() {
    meshIdGenerator.shutdown();
}

bool MeshUtils::loadMeshFromResource(const String &name, Mesh& mesh) {
    mesh.generation = INVALID_ID_U8;

    MeshParams params{};
    params.name = name;
    params.mesh = &mesh;
    params.meshResource = Resource{};

    const JobContext context = JobSystem::getInstance().createJob<MeshParams, MeshParams>(loadMeshStart, loadMeshSuccess, loadMeshFailed, &params);
    JobSystem::getInstance().submit(context);

    return true;
}

unsigned int MeshUtils::generateMeshId(Mesh *mesh) {
    if (mesh->id != INVALID_ID_U32) {return mesh->id;}
    return meshIdGenerator.acquireId(mesh);
}

void MeshUtils::moveMeshLocation(const unsigned int id, Mesh *mesh) {
    meshIdGenerator.overrideInstance(id, mesh);
}

void MeshUtils::freeMesh(const unsigned int id, const Mesh* mesh) {
    if (mesh == nullptr || mesh != meshIdGenerator.getInstance(id)) return;

    meshIdGenerator.freeId(id);
}

bool MeshUtils::createMesh(const MeshConfig& config, Mesh &mesh) {
    mesh.config = config;
    return true;
}

bool MeshUtils::initializeMesh(Mesh &mesh) {
    if (!mesh.config.resource.isEmpty()) return true;

    if (mesh.config.geometryConfigs == nullptr) return false;

    mesh.geometryCount = mesh.config.geometryCount;
    mesh.geometries.initialize(mesh.geometryCount);

    return true;
}

bool MeshUtils::loadMesh(Mesh &mesh) {
    mesh.id = generateMeshId(&mesh);

    if (!mesh.config.resource.isEmpty()) return loadMeshFromResource(mesh.config.resource, mesh);

    //mesh is allowed to be blank
    if (mesh.config.geometryConfigs == nullptr) return false;

    GeometrySystem& geometrySystem = *SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY);

    for (unsigned int i = 0; i < mesh.config.geometryCount; i++) {
        mesh.geometries[i] = &geometrySystem.acquireGeometry(mesh.config.geometryConfigs[i], true);
        mesh.generation = 0;
        GeometryUtils::destroyConfig(&mesh.config.geometryConfigs[i]);
    }

    FF_Memory::ff_free_recursive<GeometryConfig>(mesh.config.geometryConfigs, ARRAY, mesh.config.geometryCount);
    mesh.config.geometryConfigs = nullptr;
    mesh.config.geometryCount = 0;
    mesh.config.resource.destroy();

    return true;
}

bool MeshUtils::unloadMesh(Mesh &mesh) {
    for (unsigned int i = 0; i < mesh.geometryCount; i++) {
        SystemManager::getSystem<GeometrySystem>(SYSTEM_TYPE_GEOMETRY)->releaseGeometry(*mesh.geometries[i]);
    }

    mesh.geometries.shutdown();
    mesh.generation = INVALID_ID_U8;
    freeMesh(mesh.id, &mesh);

    return true;
}

bool MeshUtils::destroyMesh(Mesh &mesh) {
    if (mesh.geometries.getCapacity() == 0) return false;

    if (!unloadMesh(mesh)) {
        Logger::logError("Failed to unload mesh.");
        return false;
    }

    return true;
}
