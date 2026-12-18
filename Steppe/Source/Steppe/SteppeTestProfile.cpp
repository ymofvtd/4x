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

bool ASteppeController::TestLevel(int32 Plot,int32 Level)
{
    using namespace SteppeCity;
    if (!CanTest() || !bTestProfile || (!bChecking && CitySlot!=TestSlot()) || bReadOnlySave) return false;
    Settle();
    auto* State=Progress.Find(Plot);
    if (!State || Level<1 || Level>Catalog[Layout[Plot]].MaxLevel) return false;
    *State=FSteppeBuild{};
    State->Level=Level;
    if (Layout[Plot]==int32(EBuilding::Headquarters)) RewardedHQ=FMath::Max(RewardedHQ,Level);
    UpdateBuildingMaterial(Plot);
    Commit(FGuid::NewGuid());
    return !bSaveFailed;
}

bool ASteppeController::TestDeveloped()
{
    using namespace SteppeCity;
    if (!CanTest() || !bTestProfile || (!bChecking && CitySlot!=TestSlot()) || bReadOnlySave) return false;
    ResetCity(true);
    if (bReadOnlySave) return false;
    const int32 HQ=int32(EBuilding::Headquarters);
    RewardedHQ=Catalog[HQ].MaxLevel;
    const int32 HQPlot=Layout.IndexOfByKey(HQ);
    Progress.FindChecked(HQPlot).Level=RewardedHQ;
    UpdateBuildingMaterial(HQPlot);
    Progress.FindChecked(TowerPlot).Level=Catalog[TowerPlan].MaxLevel;
    UpdateBuildingMaterial(TowerPlot);
    // Preserve generous spacing between buildings for worker route inspection.
    for (int32 Plan=0; Plan<Count; ++Plan)
    {
        if (!IsSettlement(Plan) || Plan==HQ || Plan==TowerPlan) continue;
        FSteppeBuild State;
        State.Level=Catalog[Plan].MaxLevel;
        for (int32 Copy=0; Copy<Catalog[Plan].Limit; ++Copy)
        {
            int32 Best=INDEX_NONE;
            for (int32 Margin=1; Margin>=0 && Best==INDEX_NONE; --Margin)
                for (int32 Id=0; Id<Capacity; ++Id)
                {
                    if (!IsClear(Id,Plan)) continue;
                    const int32 Side=Catalog[Plan].Size;
                    const int32 X=Id%Columns-Side/2,Y=Id/Columns-Side/2;
                    bool Free=true;
                    for (int32 J=Y-Margin; J<Y+Side+Margin && Free; ++J)
                        for (int32 I=X-Margin; I<X+Side+Margin && Free; ++I)
                            Free=I>=0 && J>=0 && I<Columns && J<Rows && PlotAt(J*Columns+I)<0;
                    if (Free) { Best=Id; break; }
                }
            if (Best==INDEX_NONE || !InstallPlot(Best,Plan,State))
            {
                LoadLayout();
                UpdatePlots();
                return false;
            }
        }
    }
    UpdatePlots();
    Commit(FGuid::NewGuid());
    return !bSaveFailed && CheckCityStats();
}

bool ASteppeController::TestModifier(bool Enable)
{
    if (!CanTest() || !bTestProfile || (!bChecking && CitySlot!=TestSlot()) || bReadOnlySave) return false;
    Settle();
    BoostUntil=Enable ? LastSettled+300 : 0;
    RestoreTestBoost();
    Commit(FGuid::NewGuid());
    return !bSaveFailed;
}

void ASteppeController::RestoreTestBoost()
{
    using namespace SteppeCity;
    const FName Source(TEXT("SandboxBoost"));
    ModifierSources.Remove(Source);
    if (!bTestProfile || BoostUntil<=LastSettled) return;
    auto& Effects=ModifierSources.Add(Source);
    auto Boost=[&](EAttribute Key,int64 Percent) {
        Effects.Add({Key,{TEXT("Test boost"),TEXT("Туршилтын нэмэгдэл"),0,Percent,BoostUntil}});
    };
    Boost(EAttribute::BuildSpeed,100);
    Boost(EAttribute::BuildReduction,10);
    Boost(EAttribute::TemporaryProduction,25);
}

bool ASteppeController::CheckCityStats() const
{
    using namespace SteppeCity;
    if (!CanTest() || bReadOnlySave) return false;
    Stats.PowerSerial=Stats.AttributeSerial=-1;
    int64 Total=0,Pending=0;
    int32 Plots=0;
    for (int32 Id=0; Id<Layout.Num(); ++Id)
    {
        const int32 Plan=Layout[Id];
        if (!IsSettlement(Plan)) continue;
        if (!Progress.Contains(Id) || PlotAt(Id)!=Id) return false;
        const auto& Rule=Catalog[Plan];
        const int32 Level=LevelAt(Id);
        if (Level<0 || Level>Rule.MaxLevel || (!Level && !RemainingAt(Id))) return false;
        Total+=Rule.PowerAt(Level);
        if (RemainingAt(Id)) Pending+=Rule.PowerAt(Level+1)-Rule.PowerAt(Level);
        ++Plots;
    }
    if (Plots!=Progress.Num() || InstanceCount(TowerPlan)!=1 || LevelAt(TowerPlot)<1 || Owners.Contains(TowerPlot) ||
        Power(EPower::Building)!=Total || PendingPower()!=Pending) return false;
    int64 RowPower=0;
    for (const auto& Row:PowerRows())
    {
        RowPower+=Row.Total;
        Plots-=Row.Instances;
    }
    if (Plots || RowPower!=Total) return false;
    for (int32 R=0; R<ResourceCount; ++R)
    {
        const auto* Rate=Attributes().FindByPredicate([=](const FAttribute& A) {
            return A.Resource==R && A.Format==EAttributeFormat::Hour && A.Id==FName(*FString::Printf(
                TEXT("EffectiveProduction.%s"),Resources[R].Name));
        });
        if (!Rate || Rate->Base!=BaseProduction(R) || Rate->Value!=Production(R)) return false;
    }
    // Independent reachability check, including cross-plan prerequisites and implicit HQ edges.
    int32 Reached[Count]{};
    for (int32 Pass=0; Pass<SettlementCount*21; ++Pass)
    {
        bool Advanced=false;
        for (int32 Plan=0; Plan<Count; ++Plan)
        {
            if (!IsSettlement(Plan) || Reached[Plan]==Catalog[Plan].MaxLevel) continue;
            const auto Row=Catalog[Plan].At(Reached[Plan]+1);
            bool Ready=Reached[int32(EBuilding::Headquarters)]>=Row.HQRequired;
            for (const auto& Need:Row.RequiredBuildings)
                Ready&=IsSettlement(Need.Plan) && Reached[Need.Plan]>=Need.Level;
            if (Ready) { ++Reached[Plan]; Advanced=true; }
        }
        if (!Advanced) break;
    }
    for (int32 Plan=0; Plan<Count; ++Plan)
        if (IsSettlement(Plan) && Reached[Plan]!=Catalog[Plan].MaxLevel) return false;
    return true;
}
#endif
