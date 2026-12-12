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

// Hand-verified addresses (RVA = Ghidra address - 0x400000), runtime Steam 2023. Each one: where it was confirmed.
// Functions are named in data/Names.tsv (RE::ID, tools/gen_functions.py); the ones here are aliases kept for old code.

#include "REL/Relocation.h"
#include "RE/IDs_Functions.h"

namespace RE::Offset
{
    namespace sMain
    {
        // sMain::sMain stores `this` here right after its vftable (0x425F08: mov [0x12340A4], ebx).
        inline constexpr REL::Offset Singleton{ 0xE340A4 };
    }

    namespace MtDTI
    {
        // Parent of DTI::MtObject: the root of the class tree (no name).
        inline constexpr REL::Offset Root{ 0xDAF714 };
    }

    namespace MtProperty
    {
        inline constexpr REL::Offset AddProperty = ID::MtPropertyList::AddProperty; // __thiscall(list, const MtProperty* entry)
        inline constexpr REL::Offset Alloc = ID::MtProperty::Alloc; // pops the free list or takes the next array slot
        inline constexpr REL::Offset FreeList{ 0xE496A8 };   // MtProperty* head, linked through +0x24
        inline constexpr REL::Offset PoolLock{ 0xE4C44C };   // CRITICAL_SECTION taken by Alloc
    }

    namespace MtFile
    {
        // __thiscall(MtFile*, const char* path, uint mode): CreateFileA; on failure calls FatalOpenError (no flag, no
        // fallback). Reached when a resource is not in the loaded ARCs and the game tries the loose file.
        inline constexpr REL::Offset Open = ID::MtFile::Open;
        // Appends "Fail: '<path>' <err>" to re5LoadFails_jim.txt (game folder), then "Failed open file. %s %d" + exit.
        inline constexpr REL::Offset FatalOpenError = ID::MtFile::FatalOpenError;
    }

    namespace Melee
    {
        // sParameter::EX_ATTACK_STRUCT[] (0xA0 bytes, 27 per row = one character/costume), built by the static
        // initializer 0xEAA490 (ctor 0x7EBD00); read by cPlAction_pl_act_attack_ex at base + (row * 27 + slot) * 0xA0.
        inline constexpr REL::Offset ExAttackTable{ 0xCFE430 };
        // {character, costume (0xFF any), flags (bit 0 = Reunion only), row} x 16 bytes, read by sParameter::GetExAttackRow.
        inline constexpr REL::Offset ExAttackRows{ 0xCE9CD0 };
        // Reunion team-ups {character A, costume A, character B, costume B}, ends with 0xFFFF (sParameter::IsTeamUpPair).
        inline constexpr REL::Offset TeamUpPairs{ 0xCE9DB0 };
    }

    namespace ColorFilter
    {
        // sLightLinker* (lighting + screen filters; DTI sLightLinker), read as [0x11B2384] by its own code.
        inline constexpr REL::Offset LightLinker{ 0xDB2384 };
        // The identity tone curve (16 floats) the screen filters copy into uColorCorrectFilter::mToneCurveR/G/B.
        inline constexpr REL::Offset IdentityToneCurve{ 0xDAFA70 };
    }

    namespace Entry
    {
        inline constexpr REL::Offset WinMain = ID::WinMain; // WinMain: app init ("RESIDENT EVIL 5", "MTFramework", &sBioMain::DTI) + main loop
        inline constexpr REL::Offset MainLoop = ID::sApp::MainLoop; // app main loop: PeekMessage + sMain->vfunc[6] per frame
    }
}
