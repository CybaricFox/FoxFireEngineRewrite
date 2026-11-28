//
// Created by cmorg on 9/12/2026.
//

#include "IRenderView.h"

#include "src/modules/engine/Core/SystemManager.h"
#include "src/modules/engine/Input/EngineEvents.h"

void IRenderView::shutdown() {
    SystemManager::getSystem<EngineEvents>(SYSTEM_TYPE_EVENTS)->unsubscribe(REFRESH_RENDER_TARGETS, "Render_View_System_Refresh_" + name);
    FF_Memory::ff_free_recursive<Renderpass>(renderpasses, ARRAY, renderpassCount);
    renderpasses = nullptr;
}

bool IRenderView::initialize(const unsigned long newSize) {
    size = newSize;

    return true;
};