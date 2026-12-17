#pragma once

#include "SteppeCity.h"

namespace SteppeCity
{
    struct FPowerRow
    {
        int32 Plan,Level,Instances;
        int64 Total,Gain;
    };

    // Owned by the source system, with an exclusive UTC end time. No end means permanent.
    struct FModifier
    {
        const TCHAR *Name,*Mongolian;
        int64 Flat=0,Percent=0,Expires=0;
    };

    struct FAttributeEffect
    {
        EAttribute Key;
        FModifier Modifier;
        int32 Resource=INDEX_NONE; // INDEX_NONE applies across resources.
    };

    struct FAttribute
    {
        FName Id;
        const TCHAR *Name,*Mongolian;
        EAttributeGroup Group;
        EAttributeFormat Format;
        int32 Resource=INDEX_NONE;
        bool Available=false;
        int64 Base=0,Value=0;
        TArray<FModifier> Modifiers;
    };

    // Rebuilt lazily after orders, completion, profile switches and production ticks.
    struct FCityStats
    {
        int64 PowerSerial=-1,AttributeSerial=-1,AttributeTime=-1;
        int64 Categories[int32(EPower::Count)]{};
        int64 Total=0,Pending=0;
        TArray<FPowerRow> Rows;
        TArray<FAttribute> Attributes;
    };
}
