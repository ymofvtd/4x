#include "SteppeGame.h"

#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
#include "Engine/World.h"
#include "Misc/CommandLine.h"

bool ASteppeController::CanTest() const
{
    return IsLocalController() && GetWorld() && GetWorld()->GetNetMode()==NM_Standalone;
}

FString ASteppeController::TestSlot() const
{
    return bUnlimitedLaunch ? TEXT("SteppeUnlimitedV4") : TEXT("SteppeLocalTestV4");
}

bool ASteppeController::StartUnlimitedCity()
{
    if (bChecking || !CanTest() || !FParse::Param(FCommandLine::Get(),TEXT("UnlimitedSpeedups"))) return false;
    bUnlimitedLaunch=true;
    bTestProfile=true;
    CitySlot=TestSlot();
    LoadLayout();
    if (!bReadOnlySave && !bUnlimitedSpeedups) TestAction(ESteppeTest::ToggleUnlimited);
    UE_LOG(LogTemp,Display,TEXT("Unlimited speedups %s in %s"),UnlimitedSpeedups() && !bReadOnlySave ? TEXT("enabled") : TEXT("unavailable"),*CitySlot);
    return true;
}

void ASteppeController::FillStacks()
{
    for (const auto& Def:SteppeCity::Items)
        Stacks.Add(FName(Def.Id),SteppeCity::StackMax);
}

bool ASteppeController::SwitchProfile(bool Test)
{
    if (!CanTest() || (bChecking && CheckSlotPrefix.IsEmpty()) || Test==bTestProfile) return false;
    Settle();
    if (bEconomyDirty) SaveLayout();
    if (bEconomyDirty) return false;
    bTestProfile=Test;
    bCatalog=false;
    CitySlot=Test ? TestSlot() : FString(TEXT("CityLayoutV4"));
    if (bChecking)
    {
        CitySlot=CheckSlotPrefix+CitySlot;
        LoadLayout();
    }
    else LoadLayout(TEXT("CityLayout"),TEXT("CityLayoutV2"),TEXT("CityLayoutV3"));
    UpdatePlots();
    return !bSaveFailed;
}

bool ASteppeController::TestAction(ESteppeTest Action,int32 Item,FGuid JobId,int64 Seconds)
{
    using namespace SteppeCity;
    if (!CanTest() || !bTestProfile || (!bChecking && CitySlot!=TestSlot())) return false;
    Settle();
    if (bReadOnlySave && Action!=ESteppeTest::Reset) return false;
    switch (Action)
    {
    case ESteppeTest::Fill: FillStacks(); break;
    case ESteppeTest::ToggleUnlimited: bUnlimitedSpeedups=!bUnlimitedSpeedups; break;
    case ESteppeTest::Refill:
        if (Item<0 || Item>=ItemCount) return false;
        Stacks.Add(FName(Items[Item].Id),StackMax);
        break;
    case ESteppeTest::Billion:
    case ESteppeTest::Maximum:
    case ESteppeTest::Empty:
        Wallet.Init(Action==ESteppeTest::Maximum ? WalletMaxEach :
            Action==ESteppeTest::Billion ? 1'000'000'000 : 0,ResourceCount);
        Remainders.Init(0,ResourceCount);
        break;
    case ESteppeTest::Clear:
        Stacks.Reset();
        PendingStacks.Reset();
        break;
    case ESteppeTest::Advance:
        if (Seconds<=0 || Seconds>FDateTime::MaxValue().ToUnixTimestamp()-Now()-604800) return false;
        ClockOffset+=Seconds;
        Settle();
        break;
    case ESteppeTest::Finish:
    {
        const int32 Plot=FindJob(JobId);
        if (Plot<0) return false;
        Progress.FindChecked(Plot).SecondsLeft=0;
        CompleteJob(Plot);
        break;
    }
    case ESteppeTest::Reset:
        ResetCity(true);
        UpdatePlots();
        break;
    default: return false;
    }
    Commit(FGuid::NewGuid());
    return !bSaveFailed;
}
#endif
