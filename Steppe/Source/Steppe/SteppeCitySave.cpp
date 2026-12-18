#include "SteppeGame.h"
#include "Engine/StaticMeshActor.h"
#include "HAL/PlatformFileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

namespace
{
// Keep the installed slot names so existing profiles and the local sandbox remain discoverable.
constexpr int32 CityRevision=6;

int32 SavedPlan(FName Key)
{
    using namespace SteppeCity;
    if (Key==TEXT("SilverMine")) return int32(EBuilding::GoldMine);
    for (int32 I=0; I<Count; ++I)
        if (Key==FName(Catalog[I].Key)) return I;
    return INDEX_NONE;
}

bool ValidStacks(const TMap<FName,int64>& Values,int64 Max)
{
    for (const auto& Entry:Values)
    {
        if (Entry.Value<=0 || Entry.Value>Max) return false;
        bool Found=false;
        for (const auto& Item:SteppeCity::Items)
            if (Entry.Key==FName(Item.Id)) { Found=true; break; }
        if (!Found) return false;
    }
    return true;
}

bool WriteSnapshot(USteppeCitySave* Data,const FString& Slot)
{
    TArray<uint8> Bytes;
    if (!UGameplayStatics::SaveGameToMemory(Data,Bytes)) return false;
    const FString Path=FPaths::ProjectSavedDir()/TEXT("SaveGames")/(Slot+TEXT(".sav"));
    const FString Scratch=Path+TEXT(".tmp");
    auto& Files=IFileManager::Get();
    if (!Files.MakeDirectory(*FPaths::GetPath(Path),true) || !FFileHelper::SaveArrayToFile(Bytes,*Scratch)) return false;
    // Replace in the same directory. The generic file manager's Move may
    // delete the old file before renaming the new one on Windows.
#if PLATFORM_WINDOWS
    const FString From=Files.ConvertToAbsolutePathForExternalAppForWrite(*Scratch);
    const FString To=Files.ConvertToAbsolutePathForExternalAppForWrite(*Path);
    return !!::MoveFileExW(*From,*To,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
#else
    return FPlatformFileManager::Get().GetPlatformFile().MoveFile(*Path,*Scratch);
#endif
}
}

void ASteppeController::ClearCity()
{
    using namespace SteppeCity;
    ++LoadEpoch;
    Stats={};
    BoostUntil=0;
    ModifierSources.Reset();
    Workers.Reset();
    for (auto& Actor:Buildings)
    {
        if (Actor) Actor->Destroy();
        Actor=nullptr;
    }
    Layout.Init(INDEX_NONE,Capacity+1);
    Owners.Init(INDEX_NONE,Capacity);
    Progress.Reset();
    ShowPlan(INDEX_NONE);
    Gathered.Reset();
    Wallet.Reset();
    for (int32 I=0; I<ResourceCount; ++I) Wallet.Add(StarterWallet[I]);
    Remainders.Init(0,ResourceCount);
    Stacks.Reset();
    PendingStacks.Reset();
    Transactions.Reset();
    RewardedHQ=1;
    Serial=0;
    bReadOnlySave=bSaveFailed=bEconomyDirty=false;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    ClockOffset=0;
    bUnlimitedSpeedups=true;
#endif
    LastSettled=0;
    LastSaved=LastSettled=Now();
}

void ASteppeController::ResetCity(bool Test)
{
    using namespace SteppeCity;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    bTestProfile=Test && CanTest();
#endif
    ClearCity();
    FSteppeBuild Starter;
    Starter.Level=1;
    if (!InstallPlot(Rows/2*Columns+Columns/2,int32(EBuilding::Headquarters),Starter) ||
        !InstallPlot(TowerPlot,TowerPlan,Starter)) bReadOnlySave=bSaveFailed=true;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (bTestProfile) FillStacks();
#endif
}

void ASteppeController::LoadLayout(const FString& LegacySlot,const FString& V2Slot,const FString& V3Slot)
{
    using namespace SteppeCity;
    bool Test=false;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    Test=bTestProfile;
#endif
    auto Exists=[](const FString& Name){ return !Name.IsEmpty() && UGameplayStatics::DoesSaveGameExist(Name,0); };
    // On the first unlimited launch the regular save is a read-only seed.
    // CitySlot remains the separate sandbox destination, even during settlement.
    FString Source=CitySlot;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (Test && bUnlimitedLaunch && !Exists(CitySlot) && Exists(TEXT("CityLayoutV4")))
        Source=TEXT("CityLayoutV4");
#endif
    const bool Seed=Source!=CitySlot;
    const int32 Version=Exists(Source) ? CityRevision : (Test || CitySlot.IsEmpty()) ? 0 :
        Exists(V3Slot) ? 3 : Exists(V2Slot) ? 2 : Exists(LegacySlot) ? 1 : 0;
    if (!Version)
    {
        ResetCity(Test);
        SaveLayout();
        return;
    }
    ClearCity();
    const FString& Slot=Version==CityRevision ? Source : Version==3 ? V3Slot : Version==2 ? V2Slot : LegacySlot;
    auto* Data=Cast<USteppeCitySave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
    auto Protect=[this,&Slot]() {
        bSaveFailed=bReadOnlySave=true;
        UE_LOG(LogTemp,Warning,TEXT("City save %s incompatible or incomplete. Writes disabled."),*Slot);
    };
    const bool LegacyCurrent=Data && Version==CityRevision && (Data->Revision==4 || Data->Revision==5);
    if (!Data || Data->Sandbox!=(Test && !Seed) || (Version>=3 &&
        ((!LegacyCurrent && Data->Revision!=Version) || Data->Plots.Num()!=Data->Progress.Num()))) { Protect(); return; }

    if (Version==CityRevision)
    {
        const int64 Latest=FDateTime::MaxValue().ToUnixTimestamp();
        if (Data->Wallet.Num()!=ResourceCount || Data->Remainders.Num()!=ResourceCount ||
            Data->LastSettled<0 || Data->LastSettled>Latest || Data->ClockOffset<0 || Data->ClockOffset>Latest ||
            Data->BoostUntil<0 || Data->BoostUntil>Latest || (!Data->Sandbox && Data->BoostUntil!=0) ||
            (!Data->Sandbox && Data->ClockOffset!=0) || Data->Serial<0 || Data->Serial>MAX_int64/2 ||
            Data->RewardedHQ<1 || Data->RewardedHQ>Catalog[int32(EBuilding::Headquarters)].MaxLevel ||
            !ValidStacks(Data->Stacks,StackMax) || !ValidStacks(Data->PendingStacks,MAX_int64))
        {
            Protect();
            return;
        }
        for (int32 I=0; I<ResourceCount; ++I)
            if (Data->Wallet[I]<0 || Data->Wallet[I]>WalletMaxEach ||
                Data->Remainders[I]<0 || Data->Remainders[I]>=3600 ||
                (Data->Wallet[I]==WalletMaxEach && Data->Remainders[I]!=0)) { Protect(); return; }
        Wallet=Data->Wallet;
        Remainders=Data->Remainders;
        Gathered=Data->Harvested;
        Stacks=Data->Stacks;
        PendingStacks=Data->PendingStacks;
        RewardedHQ=Data->RewardedHQ;
        Transactions=Data->Transactions;
        Serial=Data->Serial;
        LastSaved=LastSettled=Data->LastSettled;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        ClockOffset=Data->ClockOffset;
        BoostUntil=Data->BoostUntil;
        RestoreTestBoost();
        bUnlimitedSpeedups=!Data->Sandbox || !Data->FiniteTestSpeedups;
#endif
    }
    else if (Version==3)
    {
        if (Data->Stockpile.Num()!=ResourceCount) { Protect(); return; }
        for (int32 I=0; I<ResourceCount; ++I)
        {
            const double Legacy=Data->Stockpile[I];
            if (!FMath::IsFinite(Legacy) || Legacy<0 || Legacy>double(WalletMaxEach)) { Protect(); return; }
            const int64 Whole=FMath::FloorToInt64(Legacy);
            const int64 Fraction=FMath::RoundToInt64((Legacy-double(Whole))*3600.);
            Wallet[I]=Whole+Fraction/3600;
            Remainders[I]=Fraction%3600;
        }
        for (const auto& Node:Data->Gathered) Gathered.Add(Node.Key,Node.Value);
    }
    for (const auto& Node:Gathered)
        if (!Grid.Cells.IsValidIndex(Node.Key) || !Grid.Cells[Node.Key].Level ||
            Node.Value<0 || Node.Value>Grid.Cells[Node.Key].Capacity) { Protect(); return; }

    // Limits apply to new placements only. Preserve paid copies over today's
    // limit, including legacy hospitals, and keep every lawn building in place.
    struct FRestore { int32 Plot, Plan; FVector2D Centre; FSteppeBuild State; };
    TArray<FRestore> Pending;
    TSet<FGuid> Jobs;
    bool HasHQ=false,HasTower=false;
    FSteppeBuild TowerState;
    TowerState.Level=1;
    Data->Plots.KeySort([](int32 A,int32 B){return A<B;});
    for (const auto& Pair:Data->Plots)
    {
        const int32 Id=Pair.Key, Plan=SavedPlan(Pair.Value);
        const bool PermanentTowerRecord=Version==CityRevision && !LegacyCurrent;
        const int32 MaxPlots=Version==1 ? 16*12 : Version==2 ? 48*36 : Capacity;
        const bool IsHQ=Plan==int32(EBuilding::Headquarters);
        const bool IsTower=Plan==int32(EBuilding::Watchtower);
        const bool ValidPosition=PermanentTowerRecord && IsTower ? Id==TowerPlot : Id>=0 && Id<MaxPlots;
        if (!ValidPosition || !IsSettlement(Plan) || (IsHQ && HasHQ) || (IsTower && HasTower))
        {
            if (Version>=3) { Protect(); return; }
            UE_LOG(LogTemp,Display,TEXT("Leaving invalid or non-city plot %d (%s) in %s"),Id,*Pair.Value.ToString(),*Slot);
            continue;
        }
        HasHQ|=IsHQ;
        HasTower|=IsTower;
        FSteppeBuild State;
        State.Level=1;
        FVector2D CentrePoint=FVector2D::ZeroVector;
        if (Version==1) CentrePoint=FVector2D(Id%16-7.5,Id/16-5.5)*4.;
        else if (Version==2) CentrePoint=FVector2D(Id%48-24,Id/48-18)*(64./48);
        else
        {
            const auto* Saved=Data->Progress.Find(Id);
            if (!Saved || Saved->Level<0 || Saved->Level>Catalog[Plan].MaxLevel) { Protect(); return; }
            State=*Saved;
            if (Version==3)
            {
                if (!FMath::IsFinite(State.Remaining) || State.Remaining<0 || State.Remaining>=double(MAX_int64))
                    { Protect(); return; }
                State.SecondsLeft=FMath::CeilToInt64(State.Remaining);
                State.Remaining=0;
                State.JobId=State.SecondsLeft ? FGuid::NewGuid() : FGuid();
                if (IsHQ) RewardedHQ=FMath::Max(1,State.Level);
            }
            if (State.Remaining!=0 || State.SecondsLeft<0 || State.Duration<0 ||
                (State.Level==0 && !State.SecondsLeft) || (State.Level==Catalog[Plan].MaxLevel && State.SecondsLeft) ||
                State.JobId.IsValid()!=(State.SecondsLeft>0) || Jobs.Contains(State.JobId)) { Protect(); return; }
            static_assert(WalletMaxEach<=MAX_int64/ResourceCount);
            if (!State.PaidCosts.IsEmpty() && (!State.SecondsLeft || State.PaidCosts.Num()!=ResourceCount ||
                State.PaidCosts.ContainsByPredicate([](int64 Amount){ return Amount<0 || Amount>WalletMaxEach; })))
                { Protect(); return; }
            if (State.JobId.IsValid()) Jobs.Add(State.JobId);
            // Older saves did not store the original progress-bar denominator.
            // Never recalculate or recharge the remaining work itself.
            if (State.SecondsLeft && !State.Duration)
                State.Duration=FMath::Max(State.SecondsLeft,Catalog[Plan].Duration(State.Level+1));
            if (!IsTower) CentrePoint=PlotCentre(Id,Plan);
        }
        if (IsTower)
        {
            // Remove the old ground reservation. Retain completed levels and any
            // paid upgrade. A previously unfinished level-one build is now free.
            if (State.Level>0) TowerState=State;
            else if (PermanentTowerRecord) { Protect(); return; }
        }
        else Pending.Add({Id,Plan,CentrePoint,State});
    }
    // Plan all positions before spawning. If scattered legacy plots fragment
    // the lawn, pack largest first in rows so every permitted copy survives.
    auto Arrange=[&](bool bCompact) {
        TBitArray<> Occupied(false,Capacity);
        for (auto& Entry:Pending)
        {
            int32 Best=INDEX_NONE;
            double BestDistance=DBL_MAX;
            for (int32 I=0; I<Capacity; ++I)
            {
                if (Version>=3 && I!=Entry.Plot) continue;
                if (!Fits(I,Entry.Plan)) continue;
                const double D=FVector2D::DistSquared(PlotCentre(I,Entry.Plan),Entry.Centre);
                if (!bCompact && D>=BestDistance) continue;
                bool Free=true;
                ForEachTile(I,Entry.Plan,[&](int32 Tile){ if (Occupied[Tile]) Free=false; });
                if (!Free) continue;
                Best=I;
                BestDistance=D;
                if (bCompact || D==0) break;
            }
            if (Best==INDEX_NONE) return false;
            Entry.Plot=Best;
            ForEachTile(Best,Entry.Plan,[&](int32 Tile){ Occupied[Tile]=true; });
        }
        return true;
    };
    if (!Arrange(false))
    {
        Pending.StableSort([](const FRestore& A,const FRestore& B){ return Catalog[A.Plan].Size>Catalog[B.Plan].Size; });
        if (Version>=3 || !Arrange(true)) { Protect(); return; }
    }
    for (const auto& Entry:Pending)
        if (!InstallPlot(Entry.Plot,Entry.Plan,Entry.State)) { Protect(); return; }
    if (!InstallPlot(TowerPlot,TowerPlan,TowerState)) { Protect(); return; }

    UE_LOG(LogTemp,Display,TEXT("City layout loaded %d lawn buildings and perimeter towers from %s"),Pending.Num(),*Slot);
    if (Version==CityRevision) Settle();
    if (Version!=CityRevision || Seed || LegacyCurrent || !HasTower) SaveLayout();
}

void ASteppeController::SaveLayout()
{
    if (bReadOnlySave) return;
    if (!CitySlot.IsEmpty())
    {
        auto* Data=NewObject<USteppeCitySave>();
        Data->Revision=CityRevision;
        for (const auto& Entry:Progress)
            Data->Plots.Add(Entry.Key,FName(SteppeCity::Catalog[Layout[Entry.Key]].Key));
        Data->Progress=Progress;
        Data->Wallet=Wallet;
        Data->Remainders=Remainders;
        Data->Harvested=Gathered;
        Data->Stacks=Stacks;
        Data->PendingStacks=PendingStacks;
        Data->RewardedHQ=RewardedHQ;
        Data->Transactions=Transactions;
        Data->Serial=Serial;
        Data->LastSettled=LastSettled;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        Data->Sandbox=bTestProfile;
        Data->FiniteTestSpeedups=bTestProfile && !bUnlimitedSpeedups;
        Data->ClockOffset=ClockOffset;
        Data->BoostUntil=BoostUntil;
#endif
        bSaveFailed=!WriteSnapshot(Data,CitySlot);
    }
    bEconomyDirty=bSaveFailed;
    LastSaved=LastSettled;
}

void ASteppeController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (bReady)
    {
        Settle();
        if (bEconomyDirty) SaveLayout();
    }
    Super::EndPlay(Reason);
}
