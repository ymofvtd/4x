#include "SteppeHUD.h"
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
#include "SteppeWatchtower.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "UnrealClient.h"

// Drives actual camera projections, HUD hit regions and paid orders. Never uses a player slot.
void ASteppeController::MilestoneTour(float Dt)
{
    using namespace SteppeCity;
    if (CityTraveling() || bTowardCity!=bCity || FScreenshotRequest::IsScreenshotRequested()) return;
    TestClock+=FMath::Min(.1f,Dt);
    if (TestClock<(TestStage==0 ? 1.5 : .35)) return;
    TestClock=0;
    auto* HUD=CastChecked<ASteppeHUD>(GetHUD());
    auto Check=[](bool OK,const TCHAR* What) {
        if (!OK)
        {
            UE_LOG(LogTemp,Error,TEXT("Steppe check failed: %s"),What);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
        else { UE_LOG(LogTemp,Display,TEXT("Steppe check passed: %s"),What); }
        return OK;
    };
    auto Capture=[](const TCHAR* What) {
        FScreenshotRequest::RequestScreenshot(FString(TEXT("Milestone_"))+What+TEXT(".png"),false,false);
    };
    const int32 HQPlan=int32(EBuilding::Headquarters);
    const int32 HQ=Layout.IndexOfByKey(HQPlan),Tower=Layout.IndexOfByKey(TowerPlan);
    auto Towers=[&]() {
        if (Tower!=TowerPlot || InstanceCount(TowerPlan)!=1 || Owners.Contains(TowerPlot)) return false;
        const auto* Base=Buildings[Tower]->GetStaticMeshComponent();
        if (Base->GetStaticMesh()) return false;
        int32 Copies=0;
        TInlineComponentArray<UStaticMeshComponent*> Meshes(Buildings[Tower].Get());
        for (auto* Component:Meshes) Copies+=Component->GetStaticMesh()==Model(TEXT("Watchtower"));
        if (Copies!=TowerCount) return false;
        for (int32 I=0; I<TowerCount; ++I)
        {
            const auto* Part=TowerMesh(Buildings[Tower],I);
            if (!Part || Part->GetMaterial(0)!=Base->GetMaterial(0) || Part->IsCollisionEnabled()) return false;
        }
        return true;
    };
    auto Look=[&](FVector2D At,double Span) {
        CityGoal=CityFocus=At;
        CitySpan=CityTarget=Span;
        bZoomToPoint=false;
    };
    int32 Width,Height;
    GetViewportSize(Width,Height);
    auto Pan=[&](FVector Location) {
        FVector2D P=FVector2D::ZeroVector;
        if (!ProjectWorldLocationToScreen(Location,P) || HUD->OverHUD(P)) return false;
        const FVector2D Before=CityGoal;
        CityPointer(*HUD,P,Height,true,false);
        if (SelectedPlot>=0) return false;
        CityPointer(*HUD,P+FVector2D(64,15),Height,false,false);
        CityPointer(*HUD,P+FVector2D(140,20),Height,false,true);
        const bool OK=bMoved && !bDrag && SelectedPlot<0 && !Before.Equals(CityGoal);
        CityGoal=Before;
        return OK;
    };
    switch (TestStage++)
    {
    case 0:
        if (!Check(CitySlot.IsEmpty(),TEXT("milestone starts with isolated save"))) return;
        CitySlot=TEXT("CityMilestone_")+FGuid::NewGuid().ToString();
        ResetCity(true);
        ToggleCity();
        bTowardCity=true;
        if (!Check(DebugCity({TEXT("developed")}) && Progress.Num()==43 && CheckCityStats(),
            TEXT("43 completed logical instances and valid dependencies"))) return;
        Look({0,-3},62.);
        break;
    case 1:
    {
        if (!Check(Towers(),TEXT("four permanent non-colliding lookouts with shared palette and no lawn footprint"))) return;
        if (!Check(WorkerChecks(),TEXT("delivery simulation and pooling"))) return;
        const int64 Before=Power();
        LoadLayout();
        LoadLayout();
        UpdatePlots();
        Check(Towers() && Power()==Before && !bSaveFailed && CheckCityStats(),TEXT("two reloads retain one tower contribution"));
        break;
    }
    case 2:
        Check(HUD->PowerDisplay.Gain==0,TEXT("loading is silent"));
        Capture(TEXT("Watchtowers"));
        break;
    case 3:
    {
        for (int32 I=0; I<TowerCount; ++I)
        {
            const auto* Mesh=TowerMesh(Buildings[Tower],I);
            FVector2D P=FVector2D::ZeroVector;
            if (!Check(Mesh && ProjectWorldLocationToScreen(Mesh->Bounds.Origin,P) &&
                !HUD->OverHUD(P) && Pan(Mesh->Bounds.Origin),TEXT("tower drag pans without selecting"))) return;
            CityPointer(*HUD,P,Height,true,false);
            Check(SelectedPlot<0,TEXT("press defers selection"));
            CityPointer(*HUD,P,Height,false,true);
            Check(SelectedPlot==Tower && TowerCorner==I && LevelAt(Tower)==21,TEXT("corner click selects the shared tower progression"));
            ShowPlan(INDEX_NONE);
        }
        const int32 Mine=Layout.IndexOfByKey(int32(EBuilding::GoldMine));
        Check(Pan(Location(HQ)) && Pan(Location(Mine)),TEXT("HQ and resource building drags move camera"));
        Check(Pan(Workers.People[0].Body->GetActorLocation()),TEXT("resident drag moves camera"));
        Check(Pan(Origin+FVector(0,3780,0)),TEXT("pan from decorative perimeter"));
        const FVector2D Before=CityGoal;
        const double S=SteppeCity::Scale(Width,Height);
        CityPointer(*HUD,{Width-52.*S,Height-122.*S},Height,true,false);
        CityPointer(*HUD,{Width-206.,Height-160.},Height,false,true);
        Check(CityGoal.Equals(Before) && !bCatalog,TEXT("drag over Build button neither pans nor opens menu"));
        Check(TestLevel(HQ,20) && TestAction(ESteppeTest::Billion),TEXT("test level and wallet tools"));
        Look({0,-1},31);
        break;
    }
    case 4:
    {
        FVector2D P=FVector2D::ZeroVector;
        ProjectWorldLocationToScreen(Location(HQ),P);
        CityPointer(*HUD,P,Height,true,false);
        FlushPressedKeys();
        CityPointer(*HUD,P,Height,false,true);
        Check(SelectedPlot<0 && !bDrag,TEXT("focus loss cancels pending click"));
        SamplePointer(); // Clear suppression after the simulated focus change.
        auto Touch=[&](ETouchIndex::Type Contact,ETouchType::Type Type,double DX) {
            InputTouch(FTouchId(FInputDeviceId::CreateFromInternalId(0),Contact),Type,
                P+FVector2D(DX,0),Type==ETouchType::Ended ? 0.f : 1.f,FPlatformTime::Cycles64());
            SamplePointer();
            if (PointerInput.Valid)
                CityPointer(*HUD,PointerInput.Pixel,Height,PointerInput.Pressed,PointerInput.Released);
        };
        const double InitialZoom=CityTarget;
        Touch(ETouchIndex::Touch1,ETouchType::Began,0);
        Touch(ETouchIndex::Touch2,ETouchType::Began,60);
        Touch(ETouchIndex::Touch2,ETouchType::Moved,110);
        Touch(ETouchIndex::Touch1,ETouchType::Ended,0);
        Touch(ETouchIndex::Touch2,ETouchType::Ended,110);
        Check(CityTarget<InitialZoom && !bDrag && SelectedPlot<0,TEXT("pinch zoom consumes staggered releases"));
        Look({0,-1},31);
        Touch(ETouchIndex::Touch1,ETouchType::Began,0);
        Touch(ETouchIndex::Touch1,ETouchType::Moved,60);
        Touch(ETouchIndex::Touch1,ETouchType::Ended,60);
        Check(!CityGoal.Equals(CityFocus) && SelectedPlot<0,TEXT("touch drag from HQ pans without a click"));
        Look({0,-1},31);
        Touch(ETouchIndex::Touch1,ETouchType::Began,0);
        Touch(ETouchIndex::Touch1,ETouchType::Ended,0);
        Check(SelectedPlot==HQ,TEXT("press and release selects HQ"));
        break;
    }
    case 5:
        if (GetWorld()->GetTimeSeconds()-HUD->PowerDisplay.Changed<1.3) { --TestStage; return; }
        Capture(TEXT("Headquarters")); break;
    case 6: Check(HUD->TapAction(EMapAction::Attributes,0),TEXT("HQ city attributes hit")); break;
    case 7: Capture(TEXT("Attributes")); break;
    case 8:
        Check(HUD->TapAction(EMapAction::Ledger,2),TEXT("economy tab"));
        break;
    case 9:
        Capture(TEXT("Production"));
        break;
    case 10:
        Check(HUD->TapAction(EMapAction::Ledger,104),TEXT("gold filter"));
        break;
    case 11:
    {
        const int32 Row=Attributes().IndexOfByPredicate([](const FAttribute& A){ return A.Id==TEXT("Hourly.Gold"); });
        Check(Row>=0 && HUD->TapAction(EMapAction::Ledger,200+Row),TEXT("production detail hit"));
        break;
    }
    case 12:
        Capture(TEXT("Detail"));
        break;
    case 13:
        Check(HUD->TapAction(EMapAction::Ledger,0),TEXT("dismiss paper window"));
        break;
    case 14:
        Check(HUD->TapAction(EMapAction::Power,0),TEXT("power emblem hit"));
        break;
    case 15: Capture(TEXT("Power")); break;
    case 16:
        Check(HUD->TapAction(EMapAction::Ledger,10) && HUD->Ledger.First==1,TEXT("power table scroll"));
        HUD->LedgerTap(0);
        break;
    case 17:
        Check(HUD->TapAction(EMapAction::BuildingInfo,0),TEXT("info preview"));
        break;
    case 18: Capture(TEXT("Info")); break;
    case 19:
        Check(HUD->TapAction(EMapAction::ViewUpgrade,0),TEXT("upgrade action"));
        break;
    case 20: Capture(TEXT("Upgrade")); break;
    case 21:
        Check(TestAction(ESteppeTest::Empty) && NeedsResources(UpgradeBlock(HQ)),TEXT("unaffordable HQ triggers replenishment"));
        break;
    case 22: Capture(TEXT("Replenish")); break;
    case 23: TestAction(ESteppeTest::Billion); break;
    case 24:
    {
        const int64 Before=Power();
        if (!Check(HUD->TapAction(EMapAction::Upgrade,0) && RemainingAt(HQ)>0 && Power()==Before && PendingPower()>0,
            TEXT("paid upgrade retains old power"))) return;
        const auto Paid=Wallet;
        const auto Timer=JobAt(HQ);
        LoadLayout();
        UpdatePlots();
        Check(JobAt(HQ)==Timer && Wallet==Paid && Power()==Before,TEXT("paid job reload retains identity, cost and completed power"));
        Look({0,-1},21);
        Workers.Simulate(Layout.IndexOfByKey(int32(EBuilding::Academy)),21);
        Workers.Tick(*this,1./30);
        Check(Workers.Active+Workers.ActiveDeliveries==WorkerBudget,TEXT("two expensive sites share the global worker cap"));
        Workers.Simulate(INDEX_NONE,0);
        for (int32 I=0; I<240; ++I) Workers.Tick(*this,1./30);
        break;
    }
    case 25:
        Check(Workers.ActiveDeliveries==22,TEXT("delivery activity restored from paid job"));
        Capture(TEXT("Workers"));
        break;
    case 26:
    {
        bool Found=false;
        for (int32 Frame=0; Frame<360 && !Found; ++Frame)
        {
            Workers.Tick(*this,1./30);
            for (const auto& P:Workers.Carriers)
            {
                if (!P.HasCart || P.Returning || P.Unloading || P.Body->IsHidden()) continue;
                const auto& Path=Workers.Supplies[P.Job].Routes[P.Resource][P.Route].Points;
                if (FVector2D::Distance(P.Position,Path.Last())<2.2) continue;
                Look(P.Position,8.5);
                Found=true;
                break;
            }
        }
        Check(Found,TEXT("close inspection of a loaded cart in transit"));
        break;
    }
    case 27: Capture(TEXT("Delivery")); break;
    case 28:
        Look({0,-1},25);
        ShowPlan(INDEX_NONE,HQ);
        break;
    case 29: Capture(TEXT("Speed")); break;
    case 30:
    {
        const int64 Before=Power(),Gain=PendingPower();
        Check(DebugCity({TEXT("finish")}) && Gain>0 && Power()==Before+Gain && !RemainingAt(HQ),
            TEXT("instant completion grants exact net increase"));
        ShowPlan(INDEX_NONE);
        break;
    }
    case 31:
        Check(!Workers.ActiveDeliveries && HUD->PowerDisplay.Gain==Catalog[HQPlan].PowerAt(21)-Catalog[HQPlan].PowerAt(20),
            TEXT("completion cleans up deliveries and animates exact gain"));
        Check(Workers.Completions.ContainsByPredicate([](const FCityCompletion& Effect) {
            return Effect.Headquarters && Effect.Level==21 && Effect.Glints.IsValid() &&
                Effect.Ring.IsValid() && Effect.Echo.IsValid();
        }),TEXT("headquarters upgrade creates sparks and two expanding gold waves"));
        Capture(TEXT("Gain"));
        break;
    case 32:
        Check(DebugCity({TEXT("boost")}) && DebugCity({TEXT("validate")}),TEXT("production and modifier tools"));
        HUD->OpenLedger(false);
        HUD->LedgerTap(3);
        break;
    case 33:
        Capture(TEXT("Development"));
        break;
    case 34: HUD->LedgerTap(0); break;
    case 35:
        Check(DebugCity({TEXT("clearboost")}) && TestLevel(Tower,20) && StartUpgrade(Tower) && Towers(),
            TEXT("upgrading the tower synchronizes all four visual materials"));
        Look({0,-3},62.);
        break;
    case 36: Capture(TEXT("TowerUpgrade")); break;
    case 37:
        Check(DebugCity({TEXT("finish")}) && Towers() && CheckCityStats(),TEXT("tower completion leaves a single logical contribution"));
        Check(UGameplayStatics::DeleteGameInSlot(CitySlot,0),TEXT("removed isolated milestone fixture"));
        CitySlot.Reset();
        UE_LOG(LogTemp,Display,TEXT("Steppe checks complete"));
        FPlatformMisc::RequestExit(false);
        break;
    }
}
#endif
