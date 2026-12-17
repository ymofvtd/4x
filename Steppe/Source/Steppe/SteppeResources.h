#pragma once

#include "CoreMinimal.h"

namespace SteppeCity
{
    // These byte values are part of Steppe.grid, including the empty-cell sentinel.
    enum class EResource : uint8 { Food, Wood, Stone, Iron, Gold, None };
    inline constexpr int32 ResourceCount=int32(EResource::None);
    struct FResource
    {
        const TCHAR *Name, *Mongolian, *Worksite, *WorksiteMN, *Mesh;
        uint32 SurveyColor;
    };
    // Mesh names are historical package paths in SteppeWorld, independent of display names.
    inline constexpr FResource Resources[]={
        {TEXT("Food"), TEXT("Хүнс"), TEXT("Grain Farm"), TEXT("Тариалангийн талбай"), TEXT("SM_NodeFood"), 0xffc520},
        {TEXT("Wood"), TEXT("Мод"), TEXT("Logging Camp"), TEXT("Мод бэлтгэлийн газар"), TEXT("SM_NodeWood"), 0x2ad068},
        {TEXT("Stone"), TEXT("Чулуу"), TEXT("Stone Quarry"), TEXT("Чулууны уурхай"), TEXT("SM_NodeStone"), 0xced8ff},
        {TEXT("Iron"), TEXT("Төмөр"), TEXT("Iron Mine"), TEXT("Төмрийн уурхай"), TEXT("SM_NodeMetal"), 0xf8774c},
        {TEXT("Gold"), TEXT("Алт"), TEXT("Gold Wash"), TEXT("Алт угаах газар"), TEXT("SM_NodeGold"), 0xff9e1b}
    };
    static_assert(UE_ARRAY_COUNT(Resources)==ResourceCount);
    struct FCost
    {
        int64 Units[ResourceCount]{};
        constexpr int64 operator[](int32 I) const { return Units[I]; }
    };
}
