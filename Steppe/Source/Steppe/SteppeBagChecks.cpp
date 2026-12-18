#include "SteppeGame.h"
#if !UE_BUILD_SHIPPING
#include "SteppeHUD.h"
#include "SteppeFormat.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"

// Exercise the actual hit map in either layout, starting on a tile or Use.
bool ASteppeHUD::CheckItemDrag(int32 Control)
{
    const auto* Hit=Hits.FindByPredicate([&](const FHit& H) {
        return H.Action==EMapAction::Backpack && H.Index==Control;
    });
    if (!Hit || !Bag.ListBounds.bIsValid || !Bag.ScrollTrack.bIsValid || Bag.FirstRow!=0) return false;
    const int32 Selected=Bag.Item;
    const FVector2D Start=Hit->Box.GetCenter()*Scale;
    const FVector2D Row(0,Bag.RowHeight*Scale);
    BackpackPointer(Start,true,false);
    BackpackPointer(Start-Row*1.25,false,false);
    if (!Bag.bOpen || Bag.FirstRow!=1 || !FMath::IsNearlyEqual(Bag.RowOffset,.25,.001)) return false;
    BackpackPointer(Start,false,true);
    if (Bag.FirstRow!=0 || Bag.Item!=Selected || Bag.bConfirm) return false;

    // Continue tracking outside the list. At the bottom a reversal should
    // respond immediately, even after moving the pointer beyond the track.
    const FVector2D Track=Bag.ScrollTrack.GetCenter()*Scale;
    BackpackPointer(Track,true,false);
    BackpackPointer(Track+Row*12,false,false);
    const int32 Last=Bag.FirstRow;
    BackpackPointer(Track+Row*12-FVector2D(0,Bag.ThumbStep*Scale),false,false);
    if (Last<=1 || Bag.FirstRow!=Last-1) return false;
    BackpackPointer(Track,false,true);
    if (!Bag.bOpen || Bag.FirstRow!=0 || Bag.Item!=Selected || Bag.bConfirm) return false;

    // Capture a fractional row. With no physical mouse held, the normal input
    // path clears the gesture on the following tick and settles on row zero.
    BackpackPointer(Start,true,false);
    BackpackPointer(Start-Row*.4,false,false);
    return Bag.bTracking && FMath::IsNearlyEqual(Bag.RowOffset,.4,.001);
}

// -SteppeCheck -BagTour exercises the rendered controls on throwaway slots.
// -SampleV3=<path> optionally imports a copy of a real V3 fixture.
void ASteppeController::BagTour(float Dt)
{
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    using namespace SteppeCity;
    if (CityTraveling() || bTowardCity!=bCity || FScreenshotRequest::IsScreenshotRequested()) return;
    const double PreviousClock=TestClock;
    TestClock+=FMath::Min(.1f,Dt);
    if ((TestStage==1 || TestStage==30) && TestClock>=.23 && PreviousClock<.23)
    {
        FScreenshotRequest::RequestScreenshot(TestStage==1 ? TEXT("EmptyBag.png") : TEXT("Speedups.png"),false,false);
        return;
    }
    auto* HUD=CastChecked<ASteppeHUD>(GetHUD());
    auto Check=[](bool OK,const TCHAR* Name) {
        if (!OK)
        {
            UE_LOG(LogTemp,Error,TEXT("Steppe check failed: %s"),Name);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
        else { UE_LOG(LogTemp,Display,TEXT("Steppe check passed: %s"),Name); }
    };
    const bool DragStage=TestStage==1 || TestStage==30;
    if (DragStage && TestClock>=.38 && PreviousClock<.38)
    {
        const bool Speed=TestStage==30;
        Check(HUD->CheckItemDrag(Speed ? 241 : 104),Speed ?
            TEXT("speedups drag both ways without using the item or closing") :
            TEXT("backpack drag and scrollbar preserve selection and keep the menu open"));
        FScreenshotRequest::RequestScreenshot(Speed ? TEXT("SpeedupDrag.png") : TEXT("BackpackDrag.png"),false,false);
        return;
    }
    if (TestClock<(DragStage ? .58 : TestStage ? .26 : 2.)) return;
    TestClock=0;
    auto Tap=[&](int32 Control) { return HUD->TapAction(EMapAction::Backpack,Control); };
    auto Capture=[](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString(Name)+TEXT(".png"),false,false); };
    auto Key=[this](FKey K,EInputEvent Event=IE_Pressed) {
        InputKey(FInputKeyEventArgs(GetLocalPlayer()->ViewportClient->Viewport,
            FInputDeviceId::CreateFromInternalId(0),K,Event,FPlatformTime::Cycles64()));
    };
    constexpr int32 HQPlan=int32(EBuilding::Headquarters), Warehouse=int32(EBuilding::Warehouse);
    constexpr int32 WarehousePlot=4*Columns+12;
    const int32 HQ=Layout.IndexOfByKey(HQPlan);
    switch (TestStage++)
    {
    case 0:
        Check(CitySlot.IsEmpty() && Stacks.IsEmpty() && HQLevel()==1,TEXT("isolated new normal city"));
        CheckSlotPrefix=TEXT("BagCheck_")+FGuid::NewGuid().ToString()+TEXT("_");
        CitySlot=CheckSlotPrefix+TEXT("CityLayoutV4");
        SaveLayout();
        Check(!bSaveFailed && Tap(0) && HUD->BackpackActive(),TEXT("world bag icon opens inventory"));
        Capture(TEXT("BackpackOpening"));
        break;
    case 1:
        Check(!Tap(9) && Tap(3),TEXT("empty bag disables Use and opens speedups"));
        Capture(TEXT("BackpackSpeedups"));
        break;
    case 2:
        Check(!Tap(9),TEXT("no active job disables Use"));
        HUD->BackpackPointer({80,80},true,false);
        HUD->BackpackPointer({180,80},false,true);
        Check(HUD->BackpackActive(),TEXT("dragging across the backdrop leaves the menu open"));
        HUD->BackpackPointer({2,2},true,true);
        Check(!HUD->BackpackActive(),TEXT("a deliberate outside click still closes the menu"));
        Key(EKeys::B);
        break;
    case 3:
        Key(EKeys::B,IE_Released);
        Check(HUD->BackpackActive(),TEXT("desktop B shortcut"));
        Key(EKeys::Escape);
        break;
    case 4:
        Key(EKeys::Escape,IE_Released);
        Check(!HUD->BackpackActive(),TEXT("Escape closes bag"));
        RequestCity();
        break;
    case 5:
        Key(EKeys::F8);
        break;
    case 6:
        Key(EKeys::F8,IE_Released);
        Check(Tap(21) && IsTestProfile() && UnlimitedSpeedups() && Owned(0)==StackMax,TEXT("F8 opens isolated developer profile"));
        Capture(TEXT("TestPanel"));
        break;
    case 7:
        Check(Tap(39) && !UnlimitedSpeedups(),TEXT("disable unlimited speedups in test panel"));
        Check(Tap(34) && !Stock(0),TEXT("empty test wallet"));
        break;
    case 8:
        Check(Tap(39) && UnlimitedSpeedups(),TEXT("enable unlimited speedups in test panel"));
        Check(Tap(0),TEXT("open backpack from test panel"));
        break;
    case 9:
        Check(Tap(107),TEXT("select 5M food stack"));
        break;
    case 10:
        Check(Tap(7),TEXT("select Max quantity"));
        Capture(TEXT("Backpack"));
        break;
    case 11:
        Check(Tap(9) && !Stock(0),TEXT("bulk request waits for confirmation"));
        Capture(TEXT("ConfirmPacks"));
        break;
    case 12:
        Check(!Tap(9) && !Tap(3),TEXT("confirmation blocks the inventory behind it"));
        Check(Tap(10) && Stock(0)==999'999'995'000'000 && Owned(7)==StackMax-199'999'999,
            TEXT("confirm maximum 5M quantity in rendered UI"));
        break;
    case 13:
        Check(Tap(4) && HUD->Mongolian && !Tap(9),TEXT("language switch and insufficient room"));
        Capture(TEXT("BackpackMN"));
        break;
    case 14:
        Check(Tap(4) && Tap(1),TEXT("return to city"));
        ShowPlan(INDEX_NONE,HQ);
        Action(EMapAction::ViewUpgrade);
        Capture(TEXT("Shortage"));
        break;
    case 15:
        Check(HUD->TapAction(EMapAction::Upgrade,0) && bUpgradeOpen && !Stock(1),
            TEXT("upgrade shortage opens a combined pack preview"));
        break;
    case 16:
        Capture(TEXT("Replenish"));
        break;
    case 17:
        Check(!HUD->TapAction(EMapAction::Upgrade,0),TEXT("replenishment owns the complete hit map"));
        HUD->BackpackPointer({80,80},true,false);
        HUD->BackpackPointer({180,80},false,true);
        Check(!HUD->BackpackActive() && !Stock(1) && bUpgradeOpen,TEXT("drag cancels without opening packs"));
        break;
    case 18:
        Check(HUD->TapAction(EMapAction::Packs,1),TEXT("wood card still offers manual use"));
        break;
    case 19:
        Check(Tap(108) && Tap(8),TEXT("wood quantity field can be focused"));
        Key(EKeys::B);
        Key(EKeys::Five);
        break;
    case 20:
        Key(EKeys::B,IE_Released);
        Key(EKeys::Five,IE_Released);
        Check(HUD->BackpackActive() && Tap(9) && Stock(1)==500,TEXT("B ignored in text entry, open five wood packs"));
        break;
    case 21:
        Check(Tap(1) && bUpgradeOpen && SelectedPlot==HQ && !RemainingAt(HQ),TEXT("same upgrade panel, no automatic payment"));
        Wallet[1]=0;
        break;
    case 22:
        HUD->Mongolian=true;
        Check(HUD->TapAction(EMapAction::Upgrade,0),TEXT("open pack confirmation again"));
        break;
    case 23:
        Capture(TEXT("ReplenishMN"));
        break;
    case 24:
        Check(Tap(SatchelUI::Accept) && Stock(1)==500 && bUpgradeOpen && !RemainingAt(HQ) &&
            Owned(8)==StackMax-10,TEXT("confirm opens only five more wood packs and resumes the same upgrade"));
        HUD->Mongolian=false;
        break;
    case 25:
        Capture(TEXT("Payment"));
        break;
    case 26:
        Check(HUD->TapAction(EMapAction::Upgrade,0) && !bUpgradeOpen && RemainingAt(HQ)==Catalog[HQPlan].Duration(2) &&
            Stock(1)==500-Catalog[HQPlan].Cost(2)[1],TEXT("separate upgrade click pays once"));
        Check(SetPlot(WarehousePlot,Warehouse) && ActivePlots().Num()==2,
            TEXT("remaining wood and food can fund construction during an upgrade"));
        UpdatePlots();
        Check(SelectedPlot==HQ,TEXT("keep the active upgrade selected"));
        Capture(TEXT("ActiveUpgrade"));
        break;
    case 27:
        // Exercise both sides of the unused-time limit on the same timer.
        Progress.FindChecked(HQ).SecondsLeft=14*3600+40*60;
        Check(HUD->TapAction(EMapAction::Speed,HQ),TEXT("open speedups from the selected building icon"));
        break;
    case 28:
        Capture(TEXT("QuickSpeed"));
        break;
    case 29:
        Check(Tap(SatchelUI::Manual),TEXT("choose individual speedups instead of the suggested mix"));
        Progress.FindChecked(HQ).SecondsLeft=300;
        Capture(TEXT("SpeedupsOpening"));
        break;
    case 30:
        Check(!Tap(3) && !Tap(15) && Tap(243) && RemainingAt(HQ)==300,
            TEXT("a 15-minute speedup on five minutes left waits for confirmation"));
        Capture(TEXT("ConfirmTime"));
        break;
    case 31:
        Check(Tap(11) && HQLevel()==1 && RemainingAt(HQ)==300,TEXT("declining leaves the timer untouched"));
        break;
    case 32:
        Check(Tap(242) && HQLevel()==2 && !RemainingAt(HQ) && Owned(42)==StackMax &&
            RemainingAt(WarehousePlot)==Catalog[Warehouse].Duration(1),
            TEXT("exactly five minutes unused immediately finishes only the selected job"));
        break;
    case 33:
        Check(!HUD->BackpackActive() && RemainingAt(WarehousePlot)>0 && Tap(0),
            TEXT("completed speedup dismisses the menu without targeting the other job"));
        Progress.FindChecked(WarehousePlot).SecondsLeft=7*3600+56*60;
        break;
    case 34:
        Check(Tap(3),TEXT("select Speedups from the backpack with an active job"));
        break;
    case 35:
        Check(Tap(147),TEXT("select an eight-hour item for 7h 56m of construction"));
        Capture(TEXT("SpeedupPreview"));
        break;
    case 36:
        Check(Tap(9) && LevelAt(WarehousePlot)==1 && !RemainingAt(WarehousePlot),
            TEXT("backpack applies the eight-hour item immediately with four minutes unused"));
        break;
    case 37:
        Check(Tap(1),TEXT("close the backpack after using Max"));
        break;
    case 38:
        Check(Tap(20),TEXT("open the test panel"));
        break;
    case 39:
        Check(Tap(38) && HQLevel()==2,TEXT("test reset awaits confirmation"));
        break;
    case 40:
        HUD->BackpackPointer({80,80},true,false);
        HUD->BackpackPointer({180,80},false,true);
        break;
    case 41:
        Check(HUD->BackpackActive() && !Tap(11) && HQLevel()==2,TEXT("drag dismisses only the reset confirmation"));
        Check(Tap(21) && !IsTestProfile() && HQLevel()==1 && Stacks.IsEmpty() && Stock(0)==StarterWallet[0],
            TEXT("profile switch restores untouched normal wallet and bag"));
        break;
    case 42:
        Check(SwitchProfile(true) && HQLevel()==2 && Owned(40)==StackMax && Owned(7)==StackMax-199'999'999 &&
            SwitchProfile(false) && !UnlimitedSpeedups(),
            TEXT("developer profile persists without automatic refill"));
        break;
    case 43:
        Check(HUD->TapAction(EMapAction::Catalog,0),TEXT("open catalog to verify a placement payment"));
        Wallet[1]=0;
        GrantItem(9,1,FGuid::NewGuid());
        break;
    case 44:
        Check(HUD->TapAction(EMapAction::InspectPlan,Warehouse),TEXT("unfunded building opens pack confirmation"));
        break;
    case 45:
        Capture(TEXT("PlacementShortage"));
        break;
    case 46:
        Check(Tap(SatchelUI::Accept) && Stock(1)==1000 && !Owned(9) && Preview==Warehouse &&
            ActivePlots().IsEmpty(),TEXT("one wood pack resumes placement without charging for the building"));
        break;
    case 47:
        Check(Preview==Warehouse && Stock(1)==1000 && !HUD->BackpackActive(),
            TEXT("payment remains deferred to valid ground"));
        Action(EMapAction::Catalog);
        HUD->Mongolian=true;
        ShowPlan(INDEX_NONE,HQ);
        break;
    case 48:
        Check(HUD->TapAction(EMapAction::BuildingInfo,0),TEXT("building action opens bilingual details"));
        break;
    case 49:
        Capture(TEXT("BuildingInfoMN"));
        break;
    case 50:
        Check(HUD->TapAction(EMapAction::BuildingInfo,0) && !bBuildingInfo,TEXT("close building info"));
        break;
    case 51:
        HUD->Mongolian=false;
        ShowPlan(INDEX_NONE);
        break;
    case 52:
    {
        FString Path;
        if (!FParse::Value(FCommandLine::Get(),TEXT("SampleV3="),Path)) break;
        const FString Old=CheckSlotPrefix+TEXT("CopyV3");
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*Path) || !UGameplayStatics::SaveDataToSlot(Bytes,Old,0))
        {
            Check(false,TEXT("read external V3 fixture"));
            return;
        }
        CitySlot=CheckSlotPrefix+TEXT("CopyV4");
        LoadLayout({},{},Old);
        LoadLayout({},{},Old);
        auto* Original=Cast<USteppeCitySave>(UGameplayStatics::LoadGameFromSlot(Old,0));
        bool Intact=!bReadOnlySave && !bSaveFailed && Original && Stacks.IsEmpty();
        if (Intact)
        {
            bool HadTower=false;
            for (const auto& Pair:Original->Plots)
            {
                const bool WasTower=Pair.Value==FName(Catalog[TowerPlan].Key);
                HadTower|=WasTower;
                const int32 Plot=WasTower ? TowerPlot : Pair.Key;
                const int32 Level=Original->Progress.FindRef(Pair.Key).Level;
                Intact&=PlanAt(Plot)>=0 && FName(Catalog[PlanAt(Plot)].Key)==Pair.Value &&
                    LevelAt(Plot)==(WasTower ? FMath::Max(1,Level) : Level);
            }
            Intact&=Progress.Num()==Original->Plots.Num()+int32(!HadTower) && LevelAt(TowerPlot)>0 && !Owners.Contains(TowerPlot);
            for (int32 I=0; I<ResourceCount; ++I)
                Intact&=Stock(I)==FMath::FloorToInt64(Original->Stockpile[I]);
        }
        Check(Intact,TEXT("actual V3 copy retains lawn plots, levels and wallet while migrating permanent towers"));
        UE_LOG(LogTemp,Display,TEXT("Converted %d plots, HQ %d, food %lld, hospitals %d"),Progress.Num(),HQLevel(),
            Stock(0),InstanceCount(int32(EBuilding::Hospital)));
        UpdatePlots();
        ShowPlan(INDEX_NONE,Layout.IndexOfByKey(0));
        break;
    }
    case 53:
        if (HQLevel()==3 && !UpgradeBlock(HQ))
        {
            Capture(TEXT("MigratedCity"));
            Check(StartUpgrade(HQ) && RemainingAt(HQ)==Catalog[HQPlan].Duration(4),TEXT("existing city pays for HQ 4"));
            Clock=[Time=LastSettled+RemainingAt(HQ)] { return Time; };
            Settle();
            Check(HQLevel()==4 && Stacks.Num()==6,TEXT("migrated HQ 4 receives rewards"));
        }
        break;
    default:
        CitySlot.Reset();
        for (const auto* Suffix:{TEXT("CopyV3"),TEXT("CopyV4"),TEXT("SteppeLocalTestV4"),TEXT("CityLayoutV4")})
        {
            const FString Slot=CheckSlotPrefix+Suffix;
            if (UGameplayStatics::DoesSaveGameExist(Slot,0)) UGameplayStatics::DeleteGameInSlot(Slot,0);
        }
        UE_LOG(LogTemp,Display,TEXT("Steppe checks complete"));
        FPlatformMisc::RequestExit(false);
        break;
    }
#endif
}
#endif
