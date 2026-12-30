#include "RenderManager.h"
#include "Render.h"
#include "world/World.h"
#include "blocks/Block.h"
#include "FontRenderer.h"
#include "RenderEngine.h"
#include "items/ItemRenderer.h"
#include "core/GameSettings.h"
#include "entities/EntityLivingBase.h"
#include "entities/EntityMob.h"
#include "entities/EntityAnimal.h"
#include "entities/EntityCreature.h"
#include "entities/EntityFlying.h"
#include "entities/EntityWaterMob.h"
#include "entities/EntityWeatherEffect.h"
#include "entities/Entity.h"
#include "util/MathHelper.h"

#include "entities/EntitySpider.h"
#include "RenderSpider.h"
#include "entities/EntityPig.h"
#include "entities/EntityHorse.h"
#include "RenderHorse.h"
#include "models/ModelHorse.h"
#include "RenderPig.h"
#include "models/ModelPig.h"
#include "entities/EntitySheep.h"
#include "RenderSheep.h"
#include "models/ModelSheep2.h"
#include "models/ModelSheep1.h"
#include "entities/EntityCow.h"
#include "RenderCow.h"
#include "models/ModelCow.h"
#include "entities/EntityWolf.h"
#include "RenderWolf.h"
#include "models/ModelWolf.h"
#include "entities/EntityOcelot.h"
#include "RenderOcelot.h"
#include "models/ModelOcelot.h"
#include "entities/EntityChicken.h"
#include "RenderChicken.h"
#include "models/ModelChicken.h"
#include "entities/EntityCreeper.h"
#include "RenderCreeper.h"
#include "entities/EntityBat.h"
#include "entities/EntityWitch.h"
#include "entities/EntityWither.h"
#include "entities/EntityWitherSkull.h"
#include "RenderWither.h"
#include "RenderWitherSkull.h"
#include "entities/EntityAmbientCreature.h"
#include "RenderBat.h"
#include "RenderWitch.h"
#include "RenderZombie.h"
#include "RenderSkeleton.h"
#include "entities/EntitySkeleton.h"
#include "RenderBiped.h"
#include "models/ModelSkeleton.h"
#include "entities/EntityZombie.h"
#include "entities/EntityPigZombie.h"
#include "models/ModelZombie.h"
#include "entities/EntitySlime.h"
#include "RenderSlime.h"
#include "models/ModelSlime.h"
#include "entities/EntityPlayer.h"
#include "entities/EntityPlayerSP.h"
#include "entities/EntityClientPlayerMP.h"
#include "entities/EntityOtherPlayerMP.h"
#include "RenderPlayer.h"
#include "entities/EntityGiantZombie.h"
#include "RenderGiantZombie.h"
#include "entities/EntityGhast.h"
#include "RenderGhast.h"
#include "entities/EntitySquid.h"
#include "RenderSquid.h"
#include "models/ModelSquid.h"
#include "models/ModelBiped.h"
#include "entities/EntityPainting.h"
#include "entities/EntityItemFrame.h"
#include "RenderPainting.h"
#include "RenderItemFrame.h"
#include "entities/EntityLeashKnot.h"
#include "RenderLeashKnot.h"
#include "entities/EntityHanging.h"
#include "entities/EntityArrow.h"
#include "RenderArrow.h"
#include "entities/EntitySpectralArrow.h"
#include "entities/EntitySnowball.h"
#include "RenderSnowball.h"
#include "entities/EntityEgg.h"
#include "items/Item.h"
#include "entities/EntityFireball.h"
#include "RenderFireball.h"
#include "entities/EntityItem.h"
#include "RenderItem.h"
#include "entities/EntityTNTPrimed.h"
#include "RenderTNTPrimed.h"
#include "entities/EntityFallingSand.h"
#include "RenderFallingSand.h"
#include "entities/EntityMinecart.h"
#include "RenderMinecart.h"
#include "entities/EntityMinecartTNT.h"
#include "entities/EntityMinecartHopper.h"
#include "RenderTntMinecart.h"
#include "entities/EntityBoat.h"
#include "RenderBoat.h"
#include "entities/EntityFish.h"
#include "RenderFish.h"
#include "entities/EntityLightningBolt.h"
#include "RenderLightningBolt.h"
#include "RenderEntity.h"
#include "entities/EntityBlaze.h"
#include "RenderBlaze.h"
#include "entities/EntityMagmaCube.h"
#include "RenderMagmaCube.h"
#include "entities/EntitySilverfish.h"
#include "RenderSilverfish.h"
#include "entities/EntitySnowman.h"
#include "RenderSnowMan.h"
#include "entities/EntityVillager.h"
#include "RenderVillager.h"
#include "entities/EntityMooshroom.h"
#include "RenderMooshroom.h"
#include "entities/EntityEnderCrystal.h"
#include "RenderEnderCrystal.h"
#include "entities/EntityGolem.h"
#include "entities/EntityAgeable.h"
#include "entities/EntityEnderman.h"
#include "entities/EntityIronGolem.h"
#include "entities/EntityXPOrb.h"
#include "RenderEnderman.h"
#include "RenderIronGolem.h"
#include "RenderXPOrb.h"
#include "entities/EntityDragonBase.h"
#include "entities/EntityDragon.h"
#include "RenderDragon.h"
#include "entities/EntityCaveSpider.h"
#include "entities/EntityEnderPearl.h"
#include "entities/EntityEnderEye.h"
#include "entities/EntityPotion.h"
#include "entities/EntityExpBottle.h"
#include "entities/EntitySmallFireball.h"
#include "entities/EntityFireworkRocket.h"
#include "mods/herobrine/EntityHerobrine.h"
#include "mods/herobrine/RenderHerobrine.h"
#include "mods/chococraft/EntityChocobo.h"
#include "mods/chococraft/RenderChocobo.h"
#include "entities/EntityHoglin.h"
#include "entities/EntityZoglin.h"
#include "RenderHoglin.h"
#include "entities/EntityPiglin.h"
#include "RenderPiglin.h"
#include "entities/EntityStrider.h"
#include "RenderStrider.h"
#include "mods/ModManager.h"
#include "OpenGlHelper.h"
#include <unordered_set>

RenderManager* RenderManager::instance = nullptr;
double RenderManager::renderPosX = 0.0;
double RenderManager::renderPosY = 0.0;
double RenderManager::renderPosZ = 0.0;

RenderManager::RenderManager() {
    instance      = this;
    renderEngine  = nullptr;
    fontRenderer  = nullptr;
    worldObj      = nullptr;
    livingPlayer  = nullptr;
    itemRenderer  = nullptr;
    options       = nullptr;
    playerViewY   = 0.0f;
    playerViewX   = 0.0f;
    field_1222_l  = 0.0;
    field_1221_m  = 0.0;
    field_1220_n  = 0.0;
    registerRenderers();
}

RenderManager::~RenderManager()
{
    std::unordered_set<Render *> uniqueRenderers;
    for (const auto &pair : entityRenderMap)
    {
        if (pair.second != nullptr)
            uniqueRenderers.insert(pair.second);
    }
    for (Render *render : uniqueRenderers)
        delete render;
    entityRenderMap.clear();
    delete itemRenderer;
    itemRenderer = nullptr;
    if (instance == this)
        instance = nullptr;
}


void RenderManager::registerRenderers() {
    entityRenderMap[std::type_index(typeid(EntitySpider))] = new RenderSpider();
    entityRenderMap[std::type_index(typeid(EntityCaveSpider))] = new RenderSpider();
    entityRenderMap[std::type_index(typeid(EntityPig))] = new RenderPig(new ModelPig(), new ModelPig(0.5f), 0.7f);
    // Java 1.6.4 RenderManager: new RenderHorse(new ModelHorse(), 0.75F).
    entityRenderMap[std::type_index(typeid(EntityHorse))] = new RenderHorse(new ModelHorse(), 0.75f);
    entityRenderMap[std::type_index(typeid(EntitySheep))] = new RenderSheep(new ModelSheep2(), new ModelSheep1(), 0.7f);
    entityRenderMap[std::type_index(typeid(EntityCow))] = new RenderCow(new ModelCow(), 0.7f);
    entityRenderMap[std::type_index(typeid(EntityWolf))] = new RenderWolf(new ModelWolf(), new ModelWolf(), 0.5f);
    entityRenderMap[std::type_index(typeid(EntityOcelot))] = new RenderOcelot(new ModelOcelot(), 0.4f);
    entityRenderMap[std::type_index(typeid(EntityChicken))] = new RenderChicken(new ModelChicken(), 0.3f);
    entityRenderMap[std::type_index(typeid(EntityCreeper))] = new RenderCreeper();
    entityRenderMap[std::type_index(typeid(EntitySkeleton))] = new RenderSkeleton();
    Render *zombieRenderer = new RenderZombie();
    entityRenderMap[std::type_index(typeid(EntityZombie))] = zombieRenderer;
    entityRenderMap[std::type_index(typeid(EntityPigZombie))] = zombieRenderer;
    entityRenderMap[std::type_index(typeid(EntityBat))] = new RenderBat();
    entityRenderMap[std::type_index(typeid(EntityWitch))] = new RenderWitch();
    entityRenderMap[std::type_index(typeid(EntityWither))] = new RenderWither();
    entityRenderMap[std::type_index(typeid(EntityWitherSkull))] = new RenderWitherSkull();
    entityRenderMap[std::type_index(typeid(EntitySlime))] = new RenderSlime(new ModelSlime(16), new ModelSlime(0), 0.25f);
    entityRenderMap[std::type_index(typeid(EntityMagmaCube))] = new RenderMagmaCube();
    entityRenderMap[std::type_index(typeid(EntityBlaze))] = new RenderBlaze();
    entityRenderMap[std::type_index(typeid(EntitySilverfish))] = new RenderSilverfish();
    entityRenderMap[std::type_index(typeid(EntitySnowman))] = new RenderSnowMan();
    entityRenderMap[std::type_index(typeid(EntityVillager))] = new RenderVillager();
    entityRenderMap[std::type_index(typeid(EntityMooshroom))] = new RenderMooshroom(new ModelCow(), 0.7f);
    entityRenderMap[std::type_index(typeid(EntityEnderman))] = new RenderEnderman();
    entityRenderMap[std::type_index(typeid(EntityIronGolem))] = new RenderIronGolem();
    entityRenderMap[std::type_index(typeid(EntityXPOrb))] = new RenderXPOrb();
    entityRenderMap[std::type_index(typeid(EntityDragon))] = new RenderDragon();
    RenderPlayer *renderPlayer = new RenderPlayer();
    entityRenderMap[std::type_index(typeid(EntityPlayer))]         = renderPlayer;
    entityRenderMap[std::type_index(typeid(EntityPlayerSP))]       = renderPlayer;
    entityRenderMap[std::type_index(typeid(EntityClientPlayerMP))] = renderPlayer;
    entityRenderMap[std::type_index(typeid(EntityOtherPlayerMP))]  = renderPlayer;
    entityRenderMap[std::type_index(typeid(EntityGiantZombie))] = new RenderGiantZombie(new ModelZombie(), 0.5f, 6.0f);
    entityRenderMap[std::type_index(typeid(EntityGhast))] = new RenderGhast();
    entityRenderMap[std::type_index(typeid(EntitySquid))] = new RenderSquid(new ModelSquid(), 0.7f);
    entityRenderMap[std::type_index(typeid(EntityLivingBase))] = new RenderLiving(new ModelBiped(), 0.5f);
    entityRenderMap[std::type_index(typeid(Entity))] = new RenderEntity();
    entityRenderMap[std::type_index(typeid(EntityPainting))] = new RenderPainting();
    entityRenderMap[std::type_index(typeid(EntityItemFrame))] = new RenderItemFrame();
    // Java 1.6.4 RenderManager: new RenderLeashKnot().
    entityRenderMap[std::type_index(typeid(EntityLeashKnot))] = new RenderLeashKnot();
    entityRenderMap[std::type_index(typeid(EntityArrow))] = new RenderArrow();
    entityRenderMap[std::type_index(typeid(EntitySpectralArrow))] = new RenderSpectralArrow();
    entityRenderMap[std::type_index(typeid(EntitySnowball))] = new RenderSnowball(Item::snowball->getIconFromDamage(0));
    entityRenderMap[std::type_index(typeid(EntityEnderPearl))] = new RenderSnowball(Item::enderPearl->getIconFromDamage(0));
    entityRenderMap[std::type_index(typeid(EntityEnderEye))] = new RenderSnowball(Item::eyeOfEnder->getIconFromDamage(0));
    entityRenderMap[std::type_index(typeid(EntityEgg))] = new RenderSnowball(Item::egg->getIconFromDamage(0));
    entityRenderMap[std::type_index(typeid(EntityPotion))] = new RenderSnowball(154);
    entityRenderMap[std::type_index(typeid(EntityExpBottle))] = new RenderSnowball(Item::expBottle->getIconFromDamage(0));
    entityRenderMap[std::type_index(typeid(EntityFireworkRocket))] = new RenderSnowball(Item::firework->getIconFromDamage(0));
    entityRenderMap[std::type_index(typeid(EntityFireball))] = new RenderFireball(2.0f);
    entityRenderMap[std::type_index(typeid(EntitySmallFireball))] = new RenderFireball(0.5f);
    entityRenderMap[std::type_index(typeid(EntityItem))] = new RenderItem();
    entityRenderMap[std::type_index(typeid(EntityTNTPrimed))] = new RenderTNTPrimed();
    entityRenderMap[std::type_index(typeid(EntityFallingSand))] = new RenderFallingSand();
    entityRenderMap[std::type_index(typeid(EntityMinecart))] = new RenderMinecart();
    entityRenderMap[std::type_index(typeid(EntityMinecartTNT))] = new RenderTntMinecart();
    entityRenderMap[std::type_index(typeid(EntityBoat))] = new RenderBoat();
    entityRenderMap[std::type_index(typeid(EntityFish))] = new RenderFish();
    entityRenderMap[std::type_index(typeid(EntityLightningBolt))] = new RenderLightningBolt();
    entityRenderMap[std::type_index(typeid(EntityEnderCrystal))] = new RenderEnderCrystal();
    entityRenderMap[std::type_index(typeid(EntityHerobrine))] = new RenderHerobrine();
    entityRenderMap[std::type_index(typeid(EntityChocobo))] = new RenderChocobo();
    entityRenderMap[std::type_index(typeid(EntityHoglin))] = new RenderHoglin(false);
    entityRenderMap[std::type_index(typeid(EntityZoglin))] = new RenderHoglin(true);
    entityRenderMap[std::type_index(typeid(EntityPiglin))] = new RenderPiglin(false);
    entityRenderMap[std::type_index(typeid(EntityPiglinBrute))] = new RenderPiglin(true);
    entityRenderMap[std::type_index(typeid(EntityStrider))] = new RenderStrider();

    for (auto& pair : entityRenderMap) {
        pair.second->setRenderManager(this);
    }
}

namespace
{
std::type_index parentEntityType(std::type_index type)
{
#define PARENT_OF(Derived, Base) if (type == std::type_index(typeid(Derived))) return std::type_index(typeid(Base))
    PARENT_OF(EntityCaveSpider, EntitySpider);
    PARENT_OF(EntitySpider, EntityMob);
    PARENT_OF(EntityPig, EntityAnimal);
    PARENT_OF(EntityHorse, EntityAnimal);
    PARENT_OF(EntitySheep, EntityAnimal);
    PARENT_OF(EntityCow, EntityAnimal);
    PARENT_OF(EntityWolf, EntityAnimal);
    PARENT_OF(EntityOcelot, EntityAnimal);
    PARENT_OF(EntityChicken, EntityAnimal);
    PARENT_OF(EntityCreeper, EntityMob);
    PARENT_OF(EntitySkeleton, EntityMob);
    PARENT_OF(EntityPigZombie, EntityZombie);
    PARENT_OF(EntityZombie, EntityMob);
    PARENT_OF(EntityBat, EntityAmbientCreature);
    PARENT_OF(EntityAmbientCreature, EntityLivingBase);
    PARENT_OF(EntityWitch, EntityMob);
    PARENT_OF(EntityWither, EntityMob);
    PARENT_OF(EntityWitherSkull, EntityFireball);
    PARENT_OF(EntityGiantZombie, EntityMob);
    PARENT_OF(EntityMob, EntityCreature);
    PARENT_OF(EntityAnimal, EntityCreature);
    PARENT_OF(EntityWaterMob, EntityCreature);
    PARENT_OF(EntityCreature, EntityLivingBase);
    PARENT_OF(EntityGhast, EntityFlying);
    PARENT_OF(EntityFlying, EntityLivingBase);
    PARENT_OF(EntitySlime, EntityLivingBase);
    PARENT_OF(EntityMagmaCube, EntitySlime);
    PARENT_OF(EntityBlaze, EntityMob);
    PARENT_OF(EntitySilverfish, EntityMob);
    PARENT_OF(EntitySnowman, EntityGolem);
    PARENT_OF(EntityIronGolem, EntityGolem);
    PARENT_OF(EntityGolem, EntityCreature);
    PARENT_OF(EntityVillager, EntityAgeable);
    PARENT_OF(EntityAgeable, EntityCreature);
    PARENT_OF(EntityMooshroom, EntityCow);
    PARENT_OF(EntityEnderman, EntityMob);
    PARENT_OF(EntityDragon, EntityDragonBase);
    PARENT_OF(EntityDragonBase, EntityLivingBase);
    PARENT_OF(EntityXPOrb, Entity);
    PARENT_OF(EntityEnderCrystal, Entity);
    PARENT_OF(EntityPlayer, EntityLivingBase);
    PARENT_OF(EntitySquid, EntityWaterMob);
    PARENT_OF(EntityLivingBase, Entity);
    PARENT_OF(EntityHanging, Entity);
    PARENT_OF(EntityPainting, EntityHanging);
    PARENT_OF(EntityItemFrame, EntityHanging);
    PARENT_OF(EntityLeashKnot, EntityHanging);
    PARENT_OF(EntityArrow, Entity);
    PARENT_OF(EntitySpectralArrow, EntityArrow);
    PARENT_OF(EntitySnowball, Entity);
    PARENT_OF(EntityEnderPearl, Entity);
    PARENT_OF(EntityEnderEye, Entity);
    PARENT_OF(EntityEgg, Entity);
    PARENT_OF(EntityPotion, Entity);
    PARENT_OF(EntityExpBottle, Entity);
    PARENT_OF(EntityFireworkRocket, Entity);
    PARENT_OF(EntitySmallFireball, EntityFireball);
    PARENT_OF(EntityFireball, Entity);
    PARENT_OF(EntityItem, Entity);
    PARENT_OF(EntityTNTPrimed, Entity);
    PARENT_OF(EntityFallingSand, Entity);
    PARENT_OF(EntityMinecart, Entity);
    PARENT_OF(EntityMinecartTNT, EntityMinecart);
    PARENT_OF(EntityMinecartHopper, EntityMinecart);
    PARENT_OF(EntityBoat, Entity);
    PARENT_OF(EntityFish, Entity);
    PARENT_OF(EntityLightningBolt, EntityWeatherEffect);
    PARENT_OF(EntityWeatherEffect, Entity);
#undef PARENT_OF
    return std::type_index(typeid(void));
}
}

Render* RenderManager::getEntityClassRenderObject(std::type_index classType) {
    auto it = entityRenderMap.find(classType);
    if (it != entityRenderMap.end()) return it->second;
    if (classType == std::type_index(typeid(Entity))) return nullptr;

    const std::type_index parent = parentEntityType(classType);
    if (parent == std::type_index(typeid(void))) return nullptr;
    Render *render = getEntityClassRenderObject(parent);
    if (render != nullptr) entityRenderMap[classType] = render; // Java caches inherited resolution.
    return render;
}

Render* RenderManager::getEntityRenderObject(Entity* entity) {
    if (entity == nullptr) return nullptr;
    const std::type_index type(typeid(*entity));
    auto exact = entityRenderMap.find(type);
    if (exact != entityRenderMap.end()) return exact->second;

    // Java recursively walks the superclass chain and caches the first renderer
    // found. Reproduce that behavior for subclasses not explicitly registered.
    Render *resolved = nullptr;
#define RESOLVE_BASE(T) if (resolved == nullptr && dynamic_cast<T*>(entity) != nullptr) resolved = entityRenderMap[std::type_index(typeid(T))]
    RESOLVE_BASE(EntityCaveSpider);
    RESOLVE_BASE(EntitySpider);
    RESOLVE_BASE(EntityPig);
    RESOLVE_BASE(EntityHorse);
    RESOLVE_BASE(EntitySheep);
    RESOLVE_BASE(EntityCow);
    RESOLVE_BASE(EntityWolf);
    RESOLVE_BASE(EntityOcelot);
    RESOLVE_BASE(EntityChicken);
    RESOLVE_BASE(EntityCreeper);
    RESOLVE_BASE(EntitySkeleton);
    RESOLVE_BASE(EntityPigZombie);
    RESOLVE_BASE(EntityZombie);
    RESOLVE_BASE(EntityBat);
    RESOLVE_BASE(EntityWitch);
    RESOLVE_BASE(EntitySlime);
    RESOLVE_BASE(EntityMagmaCube);
    RESOLVE_BASE(EntityBlaze);
    RESOLVE_BASE(EntitySilverfish);
    RESOLVE_BASE(EntitySnowman);
    RESOLVE_BASE(EntityIronGolem);
    RESOLVE_BASE(EntityVillager);
    RESOLVE_BASE(EntityMooshroom);
    RESOLVE_BASE(EntityEnderman);
    RESOLVE_BASE(EntityDragon);
    RESOLVE_BASE(EntityXPOrb);
    RESOLVE_BASE(EntityEnderCrystal);
    RESOLVE_BASE(EntityPlayer);
    RESOLVE_BASE(EntityGiantZombie);
    RESOLVE_BASE(EntityGhast);
    RESOLVE_BASE(EntitySquid);
    RESOLVE_BASE(EntityPainting);
    RESOLVE_BASE(EntityItemFrame);
    RESOLVE_BASE(EntityLeashKnot);
    RESOLVE_BASE(EntityHanging);
    // Subclass first: dynamic_cast to EntityArrow also matches it.
    RESOLVE_BASE(EntitySpectralArrow);
    RESOLVE_BASE(EntityArrow);
    RESOLVE_BASE(EntitySnowball);
    RESOLVE_BASE(EntityEnderPearl);
    RESOLVE_BASE(EntityEnderEye);
    RESOLVE_BASE(EntityEgg);
    RESOLVE_BASE(EntityPotion);
    RESOLVE_BASE(EntityExpBottle);
    RESOLVE_BASE(EntitySmallFireball);
    RESOLVE_BASE(EntityFireball);
    RESOLVE_BASE(EntityItem);
    RESOLVE_BASE(EntityTNTPrimed);
    RESOLVE_BASE(EntityFallingSand);
    RESOLVE_BASE(EntityMinecart);
    RESOLVE_BASE(EntityBoat);
    RESOLVE_BASE(EntityFish);
    RESOLVE_BASE(EntityLightningBolt);
    RESOLVE_BASE(EntityLivingBase);
    RESOLVE_BASE(Entity);
#undef RESOLVE_BASE
    entityRenderMap[type] = resolved;
    return resolved;
}

void RenderManager::cacheActiveRenderInfo(World* world, RenderEngine* renderengine, FontRenderer* fontrenderer, EntityLivingBase* entityliving, GameSettings* gamesettings, float f) {
    worldObj = world;
    renderEngine = renderengine;
    options = gamesettings;
    livingPlayer = entityliving;
    fontRenderer = fontrenderer;
    if (entityliving->isPlayerSleeping()) {
        int i = world->getBlockId(MathHelper::floor_double(entityliving->posX), MathHelper::floor_double(entityliving->posY), MathHelper::floor_double(entityliving->posZ));
        if (i == Block::blockBed->blockID) {
            int j = world->getBlockMetadata(MathHelper::floor_double(entityliving->posX), MathHelper::floor_double(entityliving->posY), MathHelper::floor_double(entityliving->posZ));
            int k = j & 3;
            playerViewY = k * 90 + 180;
            playerViewX = 0.0f;
        }
    } else {
        playerViewY = entityliving->prevRotationYaw + (entityliving->rotationYaw - entityliving->prevRotationYaw) * f;
        playerViewX = entityliving->prevRotationPitch + (entityliving->rotationPitch - entityliving->prevRotationPitch) * f;
    }
    if (gamesettings->thirdPersonView == 2) {
        playerViewY += 180.0f;
    }
    field_1222_l = entityliving->lastTickPosX + (entityliving->posX - entityliving->lastTickPosX) * (double)f;
    field_1221_m = entityliving->lastTickPosY + (entityliving->posY - entityliving->lastTickPosY) * (double)f;
    field_1220_n = entityliving->lastTickPosZ + (entityliving->posZ - entityliving->lastTickPosZ) * (double)f;
}

void RenderManager::renderEntity(Entity* entity, float f) {
    if (entity == nullptr || !ModManager::isEntityAllowed(entity))
        return;
    double d = entity->lastTickPosX + (entity->posX - entity->lastTickPosX) * (double)f;
    double d1 = entity->lastTickPosY + (entity->posY - entity->lastTickPosY) * (double)f;
    double d2 = entity->lastTickPosZ + (entity->posZ - entity->lastTickPosZ) * (double)f;
    float f1 = entity->prevRotationYaw + (entity->rotationYaw - entity->prevRotationYaw) * f;
    int_t brightness = entity->getBrightnessForRender(f);
    if (entity->isBurning())
        brightness = 0xF000F0;
    int_t lightU = brightness % 65536;
    int_t lightV = brightness / 65536;
    OpenGlHelper::setLightmapTextureCoords(OpenGlHelper::lightmapTexUnit, (float)lightU, (float)lightV);
    renderColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    renderEntityWithPosYaw(entity, d - renderPosX, d1 - renderPosY, d2 - renderPosZ, f1, f);
}

void RenderManager::renderEntityWithPosYaw(Entity* entity, double d, double d1, double d2, float f, float f1) {
    Render* render = getEntityRenderObject(entity);
    if (render != nullptr) {
        render->doRender(entity, d, d1, d2, f, f1);
        render->doRenderShadowAndFire(entity, d, d1, d2, f, f1);
    }
}

void RenderManager::setWorld(World* world) {
    // The previous world's player is deleted with it; until the first world frame calls
    // cacheActiveRenderInfo again, livingPlayer would dangle. The Legacy HUD character draws the
    // player (RenderPlayer::renderName -> getDistanceToEntity(livingPlayer)) before that frame,
    // which crashed the first frame after joining a 26.2 server (user 14-12).
    livingPlayer = nullptr;
    worldObj = world;
}

double RenderManager::getDistanceToCamera(double d, double d1, double d2) {
    double d3 = d - field_1222_l;
    double d4 = d1 - field_1221_m;
    double d5 = d2 - field_1220_n;
    return d3 * d3 + d4 * d4 + d5 * d5;
}

FontRenderer* RenderManager::getFontRenderer() {
    return fontRenderer;
}
