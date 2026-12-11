/*
    This file is part of CommonLibRE5.
    CommonLibRE5 is free software: you can redistribute it
    and/or modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation, either version 3 of
    the License, or (at your option) any later version.
    CommonLibRE5 is distributed in the hope that it will
    be useful, but WITHOUT ANY WARRANTY; without even the implied
    warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
    See the GNU General Public License for more details.
    You should have received a copy of the GNU General Public License
    along with CommonLibRE5. If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

// Melee ("EX attacks") and the co-op melee combo (Steam 2023). Mapped 2026-12-11 in Ghidra ([code]).
//
// Moves: sParameter::EX_ATTACK_STRUCT (0xA0 bytes, MT properties: DebugName, MotNoPl/MotNoEm, HitNo, AtkType...) in one
//   table (Offset::Melee::ExAttackTable), 27 slots per row; the row comes from the character and costume
//   (sParameter::GetExAttackRow). A player's move is a cPlAction id (uPlayer::MeleeMove, +0x10E0): action 0x30 + slot
//   (0xAC/0xAD = slots 23/24; Reunion team-ups use 25/26). cPlAction_pl_act_attack_ex (vf006 0xC8DA00) plays it.
//   Chris's row, for example: 0 HOOK, 1 UPPER, 2 STRAIGHT, 3 KICK, 4 REVERSE KNUCKLE, 5/6 FINISH BLOW, 7 BREAK OFF,
//   8 STOMP, 9 NECK TWIST, 10..14 knife moves, 15..19 COMBO UPPER / STRAIGHT / HOOK / FINISH BLOW / REVERSE KNUCKLE.
// Prompts: an enemy action registers one action-button prompt per player (RegisterActionPrompt 0x764480); its
//   callback (uPlayer::StartExAttack<action>) sets MeleeTarget and starts the action. uEnemy::PromptOn/PromptId keep
//   which players have one.
// Combo: when a player's hit staggers a Majini into a combo state, the enemy's brain (uEmIntel10/20/22, vfunc 35
//   SelectDamageAction) sets bit (1 << (player + 1)) in uEnemy::ActionFlags (+0x1BB4). The damage action that follows
//   (cEm10ActDmgGuard/Fat/GG/GGHead/GGLeg/Yoro_F/Yoro_B vf010, cEm20ActDmg/DmgCombo vf006, cEm22ActDmgActBtn vf006)
//   registers the prompt for every player EXCEPT the marked one, and clears the bit: so only the partner can continue
//   the combo. Clearing the bit right after SelectDamageAction lets the same player continue it.

#include "RE/Game/Character.h"
#include "RE/IDs_VTABLE.h"
#include "RE/Offsets.h"

namespace RE::Melee
{
    inline constexpr std::uint32_t kExAttackSize = 0xA0;      // sizeof(sParameter::EX_ATTACK_STRUCT)
    inline constexpr std::uint32_t kSlotsPerRow = 27;         // one row per character/costume
    inline constexpr std::uint32_t kFirstExAttackAction = 0x30; // action = 0x30 + slot (slots 0..22)
    inline constexpr std::uint32_t kFirstComboSlot = 15;      // slots 15..19: the combo follow-ups
    inline constexpr std::uint32_t kLastComboSlot = 19;

    // Bits 1..4 of uEnemy::ActionFlags on uEm10/uEm20/uEm22: player 0..3 started the combo.
    inline constexpr std::uint32_t kComboStarterMask = 0x1E;
    constexpr std::uint32_t ComboStarterBit(std::uint32_t PlayerIndex) { return 2u << PlayerIndex; }

    // The brains that mark the combo starter (one vtable each); slot = VFUNC::uEmIntel::SelectDamageAction.
    inline constexpr REL::Offset kComboIntelVTables[] = { VTABLE::uEmIntel10[0], VTABLE::uEmIntel20[0], VTABLE::uEmIntel22[0] };
    inline constexpr std::size_t kSelectDamageAction = VFUNC::uEmIntel::SelectDamageAction;
    inline constexpr std::uint32_t kIntelEnemy = 0x280; // [code] uEmIntel: the enemy it drives (uEnemy*)

    // One move: sParameter::EX_ATTACK_STRUCT, every field an MT property (properties dump; names from the game).
    struct ExAttack
    {
        void* vftable;                 // 00
        const char* debugName;         // 04 DebugName: "HOOK", "COMBO_HOOK", "TAG UPPER"...
        bool bEquip;                   // 08
        bool bRevers;                  // 09
        bool bFixHandRight;            // 0A
        float frameSt;                 // 0C FrameSt
        float frameEd;                 // 10 FrameEd
        bool bUseMotBankEx;            // 14
        std::uint32_t motNoPl;         // 18 MotNoPl: the player's motion
        std::uint32_t motNoEm;         // 1C MotNoEm: the enemy's motion; 0 = the enemy keeps its own action [code]
        bool bHoseiPl2Em;              // 20 snaps the player to the enemy
        bool bHoseiPl2Partner;         // 21
        bool bHoseiEm2Pl;              // 22
        std::uint8_t pad23[0xD];       // 23
        MtVector3 posPl;               // 30 PosPl (16 bytes)
        float angYEm;                  // 40 AngYEm
        float hoseiTime;               // 44 HoseiTime
        float frameHeadBreak;          // 48
        float frameDownBlood;          // 4C
        float frameConstSt;            // 50
        float frameConstEd;            // 54
        std::uint32_t effTypeIni;      // 58
        std::uint32_t effTypeHit;      // 5C
        std::uint32_t hitNo;           // 60 HitNo
        std::uint32_t hitParam;        // 64 HitParam
        std::uint32_t atkSeq;          // 68 AtkSeq
        float frameHomingSt;           // 6C
        float frameHomingEd;           // 70
        float angYHoming;              // 74 mAngYHoming
        float delayBlow;               // 78 mDelayBlow
        float frameBlow;               // 7C mFrameBlow
        float frameKillCnt;            // 80 mFrameKillCnt
        float frameHeadSe;             // 84 FrameHeadSe
        std::uint32_t seJointNo;       // 88
        std::uint32_t seHit1P;         // 8C
        std::uint32_t seHitNpc;        // 90
        std::uint32_t seHit2P;         // 94
        std::uint32_t vibNo;           // 98
        std::uint8_t partsDispTblNo;   // 9C mPartsDispTblNo
        std::uint8_t atkType;          // 9D mAtkType: 2 = the enemy plays cEmAction_pl_act_attack_throw, else _neck [code]
        std::uint8_t atkTypeExTblNo;   // 9E mAtkTypeExTblNo
        std::uint8_t pad9F;            // 9F
    };
    static_assert(sizeof(ExAttack) == kExAttackSize);
    static_assert(offsetof(ExAttack, posPl) == 0x30);
    static_assert(offsetof(ExAttack, vibNo) == 0x98);

    inline ExAttack* GetExAttack(std::uint32_t Row, std::uint32_t Slot)
    {
        return reinterpret_cast<ExAttack*>(Offset::Melee::ExAttackTable.GetAddress() + (Row * kSlotsPerRow + Slot) * kExAttackSize);
    }

    inline std::int32_t GetExAttackRow(std::uint32_t Character, std::uint32_t Costume)
    {
        using Func = std::int32_t(__cdecl*)(std::uint32_t, std::uint32_t);
        static REL::Relocation<Func> Call{ ID::sParameter::GetExAttackRow };
        return Call(Character, Costume);
    }

    // Slot of the player's current action in its row (0 when it is not an EX attack).
    inline std::uint32_t GetExAttackSlot(uPlayer* Player)
    {
        using Func = std::uint8_t(__cdecl*)(uPlayer*);
        static REL::Relocation<Func> Call{ ID::cPlAction::GetExAttackSlot };
        return Call(Player);
    }

    inline bool IsComboSlot(std::uint32_t Slot) { return Slot >= kFirstComboSlot && Slot <= kLastComboSlot; }

    inline std::uint32_t& ActionFlags(uEnemy* Enemy) { return Enemy->Get(FIELD::uEnemy::ActionFlags); }
    inline bool IsComboStarter(uEnemy* Enemy, std::uint32_t PlayerIndex) { return (ActionFlags(Enemy) & ComboStarterBit(PlayerIndex)) != 0; }
}
