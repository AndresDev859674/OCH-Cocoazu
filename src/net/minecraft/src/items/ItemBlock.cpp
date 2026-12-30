#include "ItemBlock.h"
#include "ItemStack.h"
#include "blocks/Block.h"
#include "blocks/BlockDeadBush.h"
#include "blocks/BlockTallGrass.h"
#include "blocks/BlockVine.h"
#include "world/World.h"
#include "blocks/Material.h"
#include "blocks/StepSound.h"
#include "entities/EntityPlayer.h"
#include "render/Texture152Atlas.h"
#include "features/NewFeatures.h"
#include "mods/ModManager.h"

ItemBlock::ItemBlock(int i)
    : Item(i) {
    blockID = i + 256;
    Block *block = blockID >= 0 && blockID < Block::BLOCK_REGISTRY_SIZE ? Block::blocksList[blockID] : nullptr;
    if (block != nullptr && block->getItemIconName() != nullptr) {
        setIconIndex(Texture152::itemIcon(block->getItemIconName()));
    } else if (block != nullptr) {
        setIconIndex(block->getBlockTextureFromSide(2));
    }
}

int ItemBlock::getIconFromDamage(int damage) {
    Block *block = blockID >= 0 && blockID < Block::BLOCK_REGISTRY_SIZE ? Block::blocksList[blockID] : nullptr;
    if (block != nullptr && block->getItemIconName() != nullptr) {
        return iconIndex;
    }
    return Item::getIconFromDamage(damage);
}

int ItemBlock::getBlockID() const {
    return blockID;
}

bool ItemBlock::onItemUse(ItemStack* itemstack, EntityPlayer* entityplayer, World* world, int i, int j, int k, int l) {
    if (!ModManager::isBlockAllowed(blockID) || !NewFeatures::isBlockAllowedInCurrentWorld(blockID)) {
        return false;
    }
    int targetId = world->getBlockId(i, j, k);
    if (Block::snow != nullptr && targetId == Block::snow->blockID && (world->getBlockMetadata(i, j, k) & 7) < 1) {
        l = 1;
    } else if ((Block::vine == nullptr || targetId != Block::vine->blockID) &&
               (Block::tallGrass == nullptr || targetId != Block::tallGrass->blockID) &&
               (Block::deadBush == nullptr || targetId != Block::deadBush->blockID)) {
        if (l == 0) j--;
        if (l == 1) j++;
        if (l == 2) k--;
        if (l == 3) k++;
        if (l == 4) i--;
        if (l == 5) i++;
    }
    if (itemstack->stackSize == 0) {
        return false;
    }
    if (entityplayer != nullptr && !entityplayer->canPlayerEdit(i, j, k)) {
        return false;
    }
    Block* placedBlock = blockID >= 0 && blockID < Block::BLOCK_REGISTRY_SIZE ? Block::blocksList[blockID] : nullptr;
    if (placedBlock == nullptr) {
        return false;
    }
    if (j == 255 && placedBlock->blockMaterial->isSolid()) {
        return false;
    }
    if (world->canBlockBePlacedAt(blockID, i, j, k, false, l)) {
        if (world->setBlockAndMetadataWithNotify(i, j, k, blockID, getMetadata(itemstack->getItemDamage()))) {
            if (world->getBlockId(i, j, k) == blockID) {
                placedBlock->onBlockPlaced(world, i, j, k, l);
                placedBlock->onBlockPlacedBy(world, i, j, k, entityplayer);
            }
            // getPlaceSound as in 1.5.2 ItemBlock (and 1.16.5 BlockItem: the SoundType place event).
            world->playSoundEffect((float)i + 0.5f, (float)j + 0.5f, (float)k + 0.5f, placedBlock->stepSound->getPlaceSound(), (placedBlock->stepSound->getVolume() + 1.0f) / 2.0f, placedBlock->stepSound->getPitch() * 0.8f);
            itemstack->stackSize--;
        }
        return true;
    }
    return false;
}

std::string ItemBlock::getItemNameIS(ItemStack* itemstack) {
    return Block::blocksList[blockID]->getBlockName();
}

std::string ItemBlock::getItemName() {
    return Block::blocksList[blockID]->getBlockName();
}

CreativeTabs *ItemBlock::getCreativeTab() const {
    Block *b = blockID >= 0 && blockID < Block::BLOCK_REGISTRY_SIZE ? Block::blocksList[blockID] : nullptr;
    return b != nullptr ? b->getCreativeTabToDisplayOn() : nullptr;
}

void ItemBlock::getSubItems(int id, CreativeTabs *tab, std::vector<ItemStack *> &list) {
    Block *b = blockID >= 0 && blockID < Block::BLOCK_REGISTRY_SIZE ? Block::blocksList[blockID] : nullptr;
    if (b != nullptr) {
        b->getSubBlocks(id, tab, list);
    } else {
        Item::getSubItems(id, tab, list);
    }
}
