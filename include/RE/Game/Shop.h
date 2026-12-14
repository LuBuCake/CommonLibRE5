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

// The campaign shop (Steam 2023): the Buy list of the item management screen (uIdItemBox00). Sources: [code] Ghidra.
//
// The Buy table (kBuyTable, 33 entries of 12 bytes) lists what can be bought; entry i is unlocked when bit i of
// cSystemInfo::mShopBuyItem (2 x u32, 64 bits) is set and shows "NEW" while bit i of mShopBuyNew is set. The table
// goes on with 67 sell prices (Shop::GetPrice reads all 100). Bits 33..63 of both masks are never read by the game.
//
// Each player has a panel (kPanelSize) in the uIdItemBox00 at +0x1B0 + 0xA64 * player. BuildShopList fills the
// panel's Buy list (room for exactly 33 entries); ShopListInput moves the cursor (5 rows visible). Buying
// (BuyShopItem) puts the entry's item in the item box through cSystemInfo::AddPurchase and pays the entry's price.
// Unlocks: Shop::CheckUnlocks when the item box opens and at chapter end, Shop::UnlockPickedWeapon on a pickup,
// and the upgrade screen when a weapon is maxed (M92F -> M93R, Ithaca -> Hydra, M29 -> M500, VZ61 -> Gatling,
// S75 -> Long Bow, the last two after the campaign).
//
// Upgrades: only the 18 weapons of kUpgradeTable can be customized; for anything else Shop::CalcUpgradeInfo leaves
// the entry's stat mask (+8) at 0 and the item menu has no "Customize" (Gatling Gun and Long Bow are like that).

#include "RE/Game/GameInfo.h"

namespace RE::Shop
{
    inline constexpr REL::Offset kBuyTable{ 0xD2C4E8 };    // BuyTableEntry[33], then 67 sell prices
    inline constexpr REL::Offset kUpgradeTable{ 0xD318C0 }; // const void*[18], first u16 of each = weapon id
    inline constexpr REL::Offset kCategoryIcons{ 0xD29308 }; // const char*[16] ("icon_19b"...), by BuyTableEntry::category

    inline constexpr std::size_t kBuyCount = 33;
    inline constexpr std::size_t kPriceCount = 100;
    inline constexpr std::size_t kMaskBits = 64; // mShopBuyItem / mShopBuyNew
    inline constexpr std::size_t kUpgradeCount = 18;

    // Unlock condition of a Buy entry (BuyTableEntry::condition).
    inline constexpr std::int8_t kUnlockNever = -1;       // only by code (maxed weapon...)
    inline constexpr std::int8_t kUnlockSpecial8 = -2;    // [code] campaign finished and item 8 of table 0x10CB622 owned
    inline constexpr std::int8_t kUnlockSpecialC = -3;    // [code] campaign finished and item 0xC of table 0x10CB622 owned
    inline constexpr std::int8_t kUnlockSellOnly = 99;    // the sell price part of the table

    // Category / Buy list icon (BuyTableEntry::category). [code] values of the table
    enum class Category : std::uint16_t
    {
        kMagnum = 0,
        kHandgun = 1,
        kMachineGun = 2,
        kRifle = 3,
        kShotgun = 4,
        kThrowable = 5, // grenades, proximity bomb
        kHealing = 6,
        kAmmo = 7,      // sell part only
        kTreasure = 8,  // sell part only; also Shop::GetCategory of an id not in the table
        kArmor = 9,
        kGrenadeLauncher = 0xA,
        kStunRod = 0xB,
        kRocketLauncher = 0xC,
        kGatling = 0xD,
        kBow = 0xE,
        kLauncherRounds = 0xF,
    };

    struct BuyTableEntry
    {
        std::uint16_t itemId;  // 00
        Category category;     // 02
        std::int32_t price;    // 04 per unit: the list multiplies GL rounds by ItemInfo::num, the proximity bomb by its capacity
        std::int8_t condition; // 08 chapter (0..15) from which it unlocks, or kUnlock*
        std::uint8_t pad09[3]; // 09
    };
    static_assert(sizeof(BuyTableEntry) == 0xC);

    // Item entry of the item management screen (Buy list, inventory, item box): 0x48 bytes. [code]
    struct ItemEntry
    {
        std::uint16_t itemId;      // 00
        std::int16_t num;          // 02 Buy list: 1
        std::uint8_t equipped;     // 04 inventory: ItemRecord +0x18
        std::uint8_t owners;       // 05 Buy list: bit per player holding it in slots 0..8
        std::uint8_t bit;          // 06 Buy list: index in the Buy table = bit of mShopBuyItem / mShopBuyNew
        std::uint8_t isNew;        // 07 Buy list: "NEW" label
        std::uint8_t statMask;     // 08 upgradable stats (CalcUpgradeInfo); 0 = no Customize
        std::uint8_t pad09[3];     // 09 more upgrade masks
        std::int32_t price;        // 0C Buy list: price; inventory/box: sell value
        std::uint8_t upgrade[0x20]; // 10 values per stat (CalcUpgradeInfo)
        std::uint8_t levels[8];    // 30 current upgrade levels
        std::uint8_t upgrade2[0x10]; // 38 max levels...
    };
    static_assert(sizeof(ItemEntry) == 0x48);

    // A player's panel inside uIdItemBox00 (only what the Buy list uses).
    inline constexpr std::size_t kPanelOffset = 0x1B0;
    inline constexpr std::size_t kPanelSize = 0xA64;
    inline constexpr std::size_t kPanelPlayer = 0x2;      // std::int8_t
    inline constexpr std::size_t kPanelBuyCount = 0x7C;   // std::int32_t
    inline constexpr std::size_t kPanelBuyScroll = 0x80;  // std::int32_t first visible row
    inline constexpr std::size_t kPanelBuyCursor = 0x84;  // std::int32_t row 0..4 inside the view
    inline constexpr std::size_t kPanelBuyList = 0x88;    // ItemEntry[33]
    inline constexpr std::size_t kPanelBuyAnyNew = 0x9D0; // bool
    inline constexpr std::size_t kBuyListCapacity = 33;   // [code] BuildShopList clears 0x948 bytes
    inline constexpr std::size_t kBuyListRows = 5;

    inline ItemEntry* BuyList(void* Panel)
    {
        return reinterpret_cast<ItemEntry*>(reinterpret_cast<std::uintptr_t>(Panel) + kPanelBuyList);
    }

    inline const BuyTableEntry* GetBuyTable()
    {
        return REL::Relocation<const BuyTableEntry*>(kBuyTable).Get();
    }

    // Buy table entry index of an item id, or -1 (only the 33 buyable entries).
    inline std::int32_t FindBuyEntry(std::uint32_t ItemID)
    {
        const auto* Table = GetBuyTable();
        for (std::size_t i = 0; i < kBuyCount; ++i)
        {
            if (Table[i].itemId == ItemID)
            {
                return static_cast<std::int32_t>(i);
            }
        }
        return -1;
    }

    // [code] mShopBuyItem / mShopBuyNew of a profile (cSystemInfo +0x13C / +0x144, 2 x u32 each).
    inline bool IsUnlocked(cSystemInfo* System, std::uint32_t Bit)
    {
        return Bit < kMaskBits && (Field<std::uint32_t>(System, 0x13C + (Bit >> 5) * 4) & (1u << (Bit & 31))) != 0;
    }

    inline bool IsNew(cSystemInfo* System, std::uint32_t Bit)
    {
        return Bit < kMaskBits && (Field<std::uint32_t>(System, 0x144 + (Bit >> 5) * 4) & (1u << (Bit & 31))) != 0;
    }

    // Unlock + "NEW" on the active profile, under sInfoMan's lock, as the game does.
    inline void Unlock(std::uint32_t Bit)
    {
        using Func = void(__thiscall*)(sInfoMan*, std::uint32_t);
        static REL::Relocation<Func> SetItem{ ID::sInfoMan::SetShopBuyItem };
        static REL::Relocation<Func> SetNew{ ID::sInfoMan::SetShopBuyNew };
        auto* Info = sInfoMan::GetSingleton();
        SetItem(Info, Bit);
        SetNew(Info, Bit);
    }

    // -1 while some chapter was never cleared; else the lowest of the best difficulties (0 Amateur .. 3 Professional).
    inline std::int32_t GetClearDifficulty(cSystemInfo* System)
    {
        using Func = std::int32_t(__thiscall*)(cSystemInfo*);
        static REL::Relocation<Func> Call{ ID::cSystemInfo::GetClearDifficulty };
        return Call(System);
    }

    inline std::int32_t CalcUpgradeInfo(ItemEntry* Entry)
    {
        using Func = std::int32_t(__stdcall*)(ItemEntry*);
        static REL::Relocation<Func> Call{ ID::Shop::CalcUpgradeInfo };
        return Call(Entry);
    }

    // Item box of a profile: 54 entries of 12 bytes at cSystemInfo +0x3840, item id in the first u16. [code]
    inline constexpr std::size_t kItemBoxSlots = 54;
    inline std::uint16_t ItemBoxId(cSystemInfo* System, std::size_t Slot)
    {
        return Field<std::uint16_t>(System, 0x3840 + Slot * 0xC);
    }

    // Capacity of a weapon at an upgrade level (0x11C06A0, 0x7A ints per weapon): a bought weapon comes with level 0. [code]
    inline std::int32_t WeaponCapacity(std::uint32_t WeaponID, std::uint32_t Level = 0)
    {
        if (WeaponID >= 0x150 || (WeaponID & 0xFF00) != 0x100)
        {
            return 0;
        }
        return REL::Relocation<const std::int32_t*>(REL::Offset{ 0xDC06A0 }).Get()[(WeaponID & 0xFF) * 0x7A + Level];
    }
}
