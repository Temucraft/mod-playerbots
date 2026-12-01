/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef _PLAYERBOT_MOUNTFACTION_H
#define _PLAYERBOT_MOUNTFACTION_H

#include "Define.h"

class Player;

// Temucraft: which faction may ride a mount spell (Playerbots.OwnFactionMountsOnly).
// A mount is Alliance or Horde only when every item that teaches or casts it is: the item's faction flag, its
// allowed races or the reputation it needs. Mounts no item names (class mounts, quest rewards) count as neutral.
namespace PlayerbotMountFaction
{
    // true when the setting is on and the mount belongs to the other faction than the bot's
    bool IsOtherFaction(Player const* bot, uint32 spellId);
}

#endif
