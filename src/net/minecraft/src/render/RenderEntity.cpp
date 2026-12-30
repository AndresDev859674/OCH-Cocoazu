#include "RenderEntity.h"
#include "entities/Entity.h"
#include "util/AxisAlignedBB.h"
#include "platform/RenderAPI.h"

RenderEntity::RenderEntity() {
}

void RenderEntity::doRender(Entity* entity, double d, double d1, double d2, float f, float f1) {
    renderPushMatrix();
    renderOffsetAABB(entity->boundingBox, d - entity->lastTickPosX, d1 - entity->lastTickPosY, d2 - entity->lastTickPosZ);
    renderPopMatrix();
}