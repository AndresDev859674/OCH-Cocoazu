#include "PlayerControllerTest.h"
#include "entities/EntityPlayerSP.h"

#include "blocks/Block.h"
#include "entities/EntityPlayer.h"
#include "inventory/InventoryPlayer.h"
#include "items/ItemStack.h"
#include "core/Minecraft.h"
#include "network/Session.h"
#include "world/World.h"

PlayerControllerTest::PlayerControllerTest(Minecraft *minecraft)
	: PlayerController(minecraft)
{
	field_1064_b = true;
}

void PlayerControllerTest::initializePlayer(EntityPlayer *entityplayer)
{
	for (int_t i = 0; i < 9 && i < (int_t)Session::registeredBlocksList.size(); i++)
	{
		if (entityplayer->inventory->mainInventory[i] == nullptr)
			mc->thePlayer->inventory->mainInventory[i] = new ItemStack(Session::registeredBlocksList[i]);
		else
			mc->thePlayer->inventory->mainInventory[i]->stackSize = 1;
	}
}

bool PlayerControllerTest::shouldDrawHUD()
{
	return false;
}

void PlayerControllerTest::onWorldChanged(World *world)
{
	PlayerController::onWorldChanged(world);
}

void PlayerControllerTest::updateController()
{
}
