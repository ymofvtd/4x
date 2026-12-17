#pragma once

#include "CoreMinimal.h"

namespace SteppeCity
{
    inline FString Exact(int64 Amount)
    {
        FString Digits=LexToString(Amount);
        for (int32 I=Digits.Len()-3; I>(Amount<0 ? 1 : 0); I-=3)
            Digits.InsertAt(I,TEXT(','));
        return Digits;
    }

    inline FString Compact(int64 Amount,bool Mongolian=false)
    {
        if (Amount<10000) return Exact(Amount);
        constexpr const TCHAR* Units[]={TEXT("K"),TEXT("M"),TEXT("B"),TEXT("T")};
        constexpr const TCHAR* UnitsMN[]={TEXT(" мян"),TEXT(" сая"),TEXT(" тэрб"),TEXT(" их наяд")};
        int64 Factor=1000;
        int32 Unit=0;
        while (Unit<3 && Amount/Factor>=1000) { Factor*=1000; ++Unit; }
        const int64 Fraction=(Amount%Factor)/(Factor/10);
        const FString Suffix=Fraction ? TEXT(".")+LexToString(Fraction) : FString();
        return LexToString(Amount/Factor)+Suffix+(Mongolian?UnitsMN[Unit]:Units[Unit]);
    }

    inline FString Countdown(int64 Seconds,bool Mongolian=false)
    {
        Seconds=FMath::Max<int64>(0,Seconds);
        const FString Days=Seconds>=86400 ? LexToString(Seconds/86400)+(Mongolian ? TEXT("ө ") : TEXT("d ")) : FString();
        return Days+FString::Printf(TEXT("%02d:%02d:%02d"),int32(Seconds/3600%24),int32(Seconds/60%60),int32(Seconds%60));
    }

    inline FString DurationText(int64 Seconds,bool Mongolian=false)
    {
        if (Seconds<=0) return Mongolian ? TEXT("0с") : TEXT("0s");
        FString Result;
        auto Append=[&](int64 Unit,const TCHAR* Suffix) {
            if (Seconds>=Unit)
            {
                if (!Result.IsEmpty()) Result+=TEXT(" ");
                Result+=LexToString(Seconds/Unit)+Suffix;
                Seconds%=Unit;
            }
        };
        Append(86400,Mongolian ? TEXT("ө") : TEXT("d"));
        Append(3600,Mongolian ? TEXT("ц") : TEXT("h"));
        Append(60,Mongolian ? TEXT("м") : TEXT("m"));
        Append(1,Mongolian ? TEXT("с") : TEXT("s"));
        return Result;
    }
}
