#include "SteppeHUD.h"
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "SteppeFormat.h"

namespace
{
FAutoConsoleCommandWithWorldAndArgs CityTools(TEXT("Steppe.City"),
    TEXT("power | attributes | validate | animate | input | workers | paths | cargo | low | high | cleanup | level N | hq N | upgrade | finish | developed | boost | clearboost"),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World) {
        auto* PC=World ? Cast<ASteppeController>(World->GetFirstPlayerController()) : nullptr;
        if (PC && !PC->DebugCity(Args))
        {
            UE_LOG(LogTemp,Warning,TEXT("Steppe.City command unavailable. For changes, enter the F8 test profile and close menus."));
        }
    }));
}

void ASteppeController::CityDebugInput(ASteppeHUD& HUD)
{
    if (CanTest() && WasInputKeyJustPressed(EKeys::F9)) bDebugInput=!bDebugInput;
}

bool ASteppeController::DebugCity(const TArray<FString>& Args)
{
    using namespace SteppeCity;
    if (Args.IsEmpty() || !CanTest()) return false;
    const FString Op=Args[0].ToLower();
    auto* HUD=Cast<ASteppeHUD>(GetHUD());
    if (!HUD || !bReady || CityTraveling()) return false;
    if (Op==TEXT("input")) { bDebugInput=!bDebugInput; return true; }
    const auto Log=[&](FString What) {
        DebugMessage=What;
        DebugUntil=GetWorld()->GetTimeSeconds()+3;
        UE_LOG(LogTemp,Display,TEXT("Steppe.City %s"),*What);
    };
    if (Op==TEXT("validate") || Op==TEXT("power"))
    {
        const bool OK=CheckCityStats();
        Log(FString::Printf(TEXT("Power %lld   pending +%lld    dependencies, totals and production %s"),
            Power(),PendingPower(),OK ? TEXT("OK") : TEXT("FAILED")));
        for (int32 I=0; I<int32(EPower::Count); ++I)
        {
            UE_LOG(LogTemp,Display,TEXT("%s %lld"),PowerCategories[I].Id,Power(EPower(I)));
        }
        for (const auto& Row:PowerRows())
        {
            UE_LOG(LogTemp,Display,TEXT("%s L%d x%d = %lld, next +%lld"),Catalog[Row.Plan].Id,
                Row.Level,Row.Instances,Row.Total,Row.Gain);
        }
        return OK;
    }
    if (Op==TEXT("attributes"))
    {
        for (const auto& Row:Attributes())
        {
            if (!Row.Available) continue;
            UE_LOG(LogTemp,Display,TEXT("%s base %lld final %lld"),*Row.Id.ToString(),Row.Base,Row.Value);
            for (const auto& Mod:Row.Modifiers)
            {
                UE_LOG(LogTemp,Display,TEXT("  %s flat %lld percent %lld expires %lld"),Mod.Name,Mod.Flat,Mod.Percent,Mod.Expires);
            }
        }
        Log(TEXT("Live production, attributes and modifiers written to log"));
        return true;
    }
    if (Op==TEXT("animate"))
    {
        HUD->PowerDisplay.Epoch=PowerEpoch();
        HUD->PowerDisplay.To=HUD->PowerDisplay.From=Power()/2;
        HUD->PowerDisplay.Changed=-10;
        HUD->PowerChange(Power(),GetWorld()->GetTimeSeconds());
        return true;
    }
    if (Op==TEXT("workers") || Op==TEXT("paths") || Op==TEXT("cargo"))
    {
        if (Op==TEXT("workers")) { Workers.Enabled=!Workers.Enabled; Workers.Dirty=true; }
        else if (Op==TEXT("paths")) Workers.DebugPaths=!Workers.DebugPaths;
        else Workers.DebugCargo=!Workers.DebugCargo;
        Log(FString::Printf(TEXT("Deliveries %d    routes %d    cargo %d"),Workers.Enabled,Workers.DebugPaths,Workers.DebugCargo));
        return true;
    }
    if (!bTestProfile || !bCity || MovingPlot() || bUpgradeOpen || HUD->BackpackActive() ||
        HUD->Ledger.Motion.IsOpen()) return false;
    const int32 HQ=Layout.IndexOfByKey(int32(EBuilding::Headquarters));
    if (Op==TEXT("low") || Op==TEXT("high") || Op==TEXT("cleanup"))
    {
        const int32 Site=SelectedPlot<0 ? HQ : SelectedPlot;
        if (Site<0) return false;
        Workers.Simulate(Op==TEXT("cleanup") ? INDEX_NONE : Site,
            Op==TEXT("cleanup") ? 0 : Op==TEXT("high") ? 21 : Site==HQ ? 2 : 1);
        return true;
    }
    if (Op==TEXT("level") || Op==TEXT("hq"))
        return Args.Num()==2 && TestLevel(Op==TEXT("hq") ? HQ : SelectedPlot,FCString::Atoi(*Args[1]));
    if (Op==TEXT("upgrade") && SelectedPlot>=0)
        return RemainingAt(SelectedPlot) ? TestAction(ESteppeTest::Finish,-1,JobAt(SelectedPlot)) :
            TestLevel(SelectedPlot,LevelAt(SelectedPlot)+1);
    if (Op==TEXT("finish"))
    {
        for (int32 Id:ActivePlots())
            if (!TestAction(ESteppeTest::Finish,-1,JobAt(Id))) return false;
        return true;
    }
    if (Op==TEXT("developed")) return TestDeveloped();
    if (Op==TEXT("boost") || Op==TEXT("clearboost")) return TestModifier(Op==TEXT("boost"));
    return false;
}

void ASteppeHUD::DrawCityDebug()
{
    if (!Map->bDebugInput && Map->DebugUntil<GetWorld()->GetTimeSeconds()) return;
    const int32 Plot=Map->PressedPlot>=0 ? Map->PressedPlot : Map->SelectedPlot;
    const int32 Plan=Map->PlanAt(Plot);
    const FString Target=Plan>=0 ? FString(SteppeCity::Catalog[Plan].Id) :
        FString::Printf(TEXT("node %d   site %d   hit %d"),Map->Selected,Map->Shrine,Map->PressIndex);
    const FString Text=Map->DebugUntil>GetWorld()->GetTimeSeconds() ? Map->DebugMessage :
        FString::Printf(TEXT("%s   %.1f px    %s    residents %d    deliveries %d / %d"),
            !Map->bDrag ? TEXT("idle") : Map->bPressOnUI ? TEXT("UI") : Map->MovingPlot() ? TEXT("move") :
            Map->bMoved ? TEXT("pan") : TEXT("click"),Map->PointerDistance,*Target,
            Map->Workers.Active,Map->Workers.ActiveDeliveries,SteppeCity::WorkerBudget);
    Panel({W*.5,H-126},W-72,42,Black);
    Label(Text,{W*.5,H-126},19,White,true,W-100);
}
#endif
