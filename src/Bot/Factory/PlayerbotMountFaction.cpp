/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PlayerbotMountFaction.h"

#include <mutex>
#include <unordered_map>

#include "DBCStores.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAIConfig.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{
    constexpr uint8 MASK_ALLIANCE = 1;
    constexpr uint8 MASK_HORDE = 2;
    constexpr uint8 MASK_BOTH = MASK_ALLIANCE | MASK_HORDE;
    constexpr uint32 SPELL_LEARN_MOUNT_OLD = 483;    // "Learning": the mount is in the item's second spell
    constexpr uint32 SPELL_LEARN_MOUNT = 55884;

    std::unordered_map<uint32, uint8> mountTeams;    // mount spell -> who may ride it
    std::once_flag built;

    bool IsMountSpell(uint32 spellId)
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId);
        return info && info->HasAura(SPELL_AURA_MOUNTED);
    }

    // Who the races in an AllowableRace mask belong to
    uint8 TeamsOfRaces(uint32 raceMask)
    {
        if (!raceMask || raceMask == uint32(-1))
            return MASK_BOTH;
        uint8 mask = 0;
        for (uint32 race = 1; race <= 32 && race < sChrRacesStore.GetNumRows(); ++race)
            if ((raceMask & (1u << (race - 1))) && sChrRacesStore.LookupEntry(race))
                mask |= Player::TeamIdForRace(race) == TEAM_HORDE ? MASK_HORDE : MASK_ALLIANCE;
        return mask ? mask : MASK_BOTH;
    }

    // The faction a reputation belongs to: Alliance (469) or Horde (67) somewhere up its parents
    uint8 TeamsOfReputation(uint32 factionId)
    {
        for (uint32 depth = 0; factionId && depth < 8; ++depth)
        {
            if (factionId == 469 || factionId == 891 || factionId == 1037)
                return MASK_ALLIANCE;
            if (factionId == 67 || factionId == 892 || factionId == 1052)
                return MASK_HORDE;
            FactionEntry const* faction = sFactionStore.LookupEntry(factionId);
            if (!faction)
                break;
            factionId = faction->team;
        }
        return MASK_BOTH;
    }

    void Build()
    {
        for (auto const& [entry, proto] : *sObjectMgr->GetItemTemplateStore())
        {
            uint8 teams = MASK_BOTH;
            if (proto.HasFlag2(ITEM_FLAG2_FACTION_HORDE))
                teams &= MASK_HORDE;
            if (proto.HasFlag2(ITEM_FLAG2_FACTION_ALLIANCE))
                teams &= MASK_ALLIANCE;
            teams &= TeamsOfRaces(proto.AllowableRace);
            if (proto.RequiredReputationFaction)
                teams &= TeamsOfReputation(proto.RequiredReputationFaction);
            if (!teams)
                teams = MASK_BOTH;   // contradicting data: don't block anything

            for (uint8 i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
            {
                uint32 spellId = proto.Spells[i].SpellId;
                if (spellId == SPELL_LEARN_MOUNT_OLD || spellId == SPELL_LEARN_MOUNT)
                    continue;
                if (spellId <= 0 || !IsMountSpell(spellId))
                    continue;
                // a mount any item lets a faction have stays allowed for that faction
                auto [itr, added] = mountTeams.emplace(spellId, teams);
                if (!added)
                    itr->second |= teams;
            }
        }
    }
}

bool PlayerbotMountFaction::IsOtherFaction(Player const* bot, uint32 spellId)
{
    if (!sPlayerbotAIConfig.OwnFactionMountsOnly || !bot)
        return false;

    std::call_once(built, Build);

    auto itr = mountTeams.find(spellId);
    if (itr == mountTeams.end())
        return false;
    uint8 own = bot->GetTeamId(true) == TEAM_HORDE ? MASK_HORDE : MASK_ALLIANCE;
    return !(itr->second & own);
}
