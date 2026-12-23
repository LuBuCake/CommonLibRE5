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

// Color grading and the screen filters of Bonus Features (Steam 2023). Mapped 2026-12-11 in Ghidra ([code]).
//
// Grading: each stage's lighting (sLightLinker::ViewFilter, from the light linker file) has a ColorCorrect with
//   mCorrector0..3/10/11, three tone curves and a gamma. Every frame sLightLinker::ApplyViewFilter (per viewport)
//   copies it into that viewport's uColorCorrectFilter (sLightLinker::ColorCorrectFilters) through ApplyColorCorrect.
//   uColorCorrectFilter::Move multiplies the matrices of the enabled correctors (Corrector::GetMatrix, by mType) into
//   ColorMatrix (+0x330); Draw (vfunc 9) queues the matrix, tone curve and gamma passes, each skipped when identity.
//   This grading is the game's usual green/teal tint.
// Screen filters: sLightLinker::OmakeFilterMode (+0xEE0) = the option, 5 = take it from the profile (cSystemInfo::
//   Filter). 1/2 switch on corrector 10/11 (the filter's look) and reset the tone curves; 1..3 turn on the TV noise.
//   They stack on the stage's correctors 0..3; with the filter 0 only the stage's grading is drawn.
// Cutscenes (2026-12-23, [code] + the game's event\*.arc): sLightLinker::set_mIsEventMode turns the stage's correctors
//   0..3 off, and the cutscene's scheduler (ev_scene.sdl / ev_base.sdl) creates its own uColorCorrectFilter with the
//   scene's grading, always 3 or more correctors. Three scenes add a second filter with one corrector: an effect that
//   blinks over the picture, not grading.

#include "RE/Game/GameInfo.h"
#include "RE/IDs_VTABLE.h"
#include "RE/Offsets.h"

#include <algorithm>

namespace RE::ColorFilter
{
    // sLightLinker::OmakeFilterMode values.
    enum class ScreenFilter : std::int32_t
    {
        kNone = 0,         // the stage's grading only
        kCorrector10 = 1,  // corrector 10 + TV noise
        kCorrector11 = 2,  // corrector 11 + TV noise
        kNoise = 3,        // TV noise only
        kFromProfile = 5,  // the option saved in the profile
    };

    inline constexpr std::size_t kViewports = 2;
    inline constexpr std::size_t kCorrectors = 16;
    inline constexpr std::size_t kToneCurveFloats = 16; // point i = (p[i], p[8 + i]); unused points repeat the last

    // uColorCorrectFilter::Corrector (MT properties: mEnable, mType, mFactor, mFactor2).
    struct Corrector
    {
        void* vftable;      // 00
        bool enable;        // 04 mEnable
        std::uint8_t pad05[3];
        std::int32_t type;  // 08 mType: 1 hue rotation, 2 contrast, ... 0x16 (GetMatrix)
        std::uint8_t pad0C[4];
        MtVector4 factor;   // 10 mFactor
        MtVector4 factor2;  // 20 mFactor2
    };
    static_assert(sizeof(Corrector) == 0x30);

    // Draw = the slot hooked to change what is drawn after Move has built ColorMatrix.
    inline constexpr REL::Offset kColorCorrectFilterVTable = VTABLE::uColorCorrectFilter[0];
    inline constexpr std::size_t kDraw = VFUNC::uColorCorrectFilter::Draw;

    inline void* GetLightLinker() { return *reinterpret_cast<void**>(Offset::ColorFilter::LightLinker.GetAddress()); }

    // The screen filter in effect (kFromProfile resolved through the active profile).
    inline ScreenFilter GetScreenFilter()
    {
        auto* LightLinker = GetLightLinker();
        if (!LightLinker)
        {
            return ScreenFilter::kNone;
        }
        auto Mode = static_cast<ScreenFilter>(Field<std::int32_t>(LightLinker, FIELD::sLightLinker::OmakeFilterMode.Offset));
        if (Mode == ScreenFilter::kFromProfile)
        {
            auto* InfoMan = sInfoMan::GetSingleton();
            const auto Option = InfoMan ? InfoMan->System(InfoMan->ActiveIndex() & 1)->Filter() : 0;
            Mode = Option >= 0 && Option <= 3 ? static_cast<ScreenFilter>(Option) : ScreenFilter::kNone;
        }
        return Mode;
    }

    // The uColorCorrectFilter that draws the stage's grading in a viewport (nullptr before a stage loads).
    inline void* GetColorCorrectFilter(std::size_t Viewport)
    {
        auto* LightLinker = GetLightLinker();
        return LightLinker ? Field<void* [kViewports]>(LightLinker, FIELD::sLightLinker::ColorCorrectFilters.Offset)[Viewport] : nullptr;
    }

    inline bool IsStageColorCorrect(const void* Filter)
    {
        for (std::size_t i = 0; i < kViewports; ++i)
        {
            if (Filter && GetColorCorrectFilter(i) == Filter)
            {
                return true;
            }
        }
        return false;
    }

    // A cutscene is playing (sEventPlayer sets the flag at its start and clears it at its end).
    inline bool IsEventMode()
    {
        auto* LightLinker = GetLightLinker();
        return LightLinker && Field<bool>(LightLinker, FIELD::sLightLinker::IsEventMode.Offset);
    }

    // Fields of a uColorCorrectFilter.
    inline Corrector* Correctors(void* Filter) { return &Field<Corrector>(Filter, FIELD::uColorCorrectFilter::mCorrector.Offset); }

    // The uColorCorrectFilter a cutscene brings for its own grading (one enabled corrector = an effect, not grading).
    inline bool IsCutsceneColorCorrect(void* Filter)
    {
        if (!Filter || !IsEventMode() || IsStageColorCorrect(Filter))
        {
            return false;
        }
        const Corrector* First = Correctors(Filter);
        return std::count_if(First, First + kCorrectors, [](const Corrector& Item) { return Item.enable; }) >= 2;
    }

    inline float* ColorMatrix(void* Filter) { return Field<float[16]>(Filter, FIELD::uColorCorrectFilter::ColorMatrix.Offset); }
    inline float* ToneCurve(void* Filter, std::size_t Channel) // 0 R, 1 G, 2 B
    {
        static constexpr std::uint32_t kOffsets[] = { FIELD::uColorCorrectFilter::mToneCurveR.Offset, FIELD::uColorCorrectFilter::mToneCurveG.Offset,
                                                      FIELD::uColorCorrectFilter::mToneCurveB.Offset };
        return Field<float[kToneCurveFloats]>(Filter, kOffsets[Channel]);
    }
    inline MtVector3& Gamma(void* Filter) { return Field<MtVector3>(Filter, FIELD::uColorCorrectFilter::mGamma.Offset); }
    inline const float* IdentityToneCurve() { return reinterpret_cast<const float*>(Offset::ColorFilter::IdentityToneCurve.GetAddress()); }
}
