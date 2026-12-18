#include "SteppeGame.h"

#if !UE_BUILD_SHIPPING
#include "SteppeHUD.h"
#include "SteppeWatchtower.h"
#include "Kismet/GameplayStatics.h"
#include "SteppeCity.h"
#include "Engine/Font.h"
#include "EngineFontServices.h"
#include "Fonts/FontCache.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"

bool ASteppeHUD::HasHudTypeface() const
{
    if (!HudFont || !HasCityIcons() || CityGlyphs->GetSizeX()!=4*CityGlyphs->GetSizeY() ||
        UpgradeItems->GetSizeX()!=1536 || UpgradeItems->GetSizeY()!=1024) return false;
    const auto& Faces=HudFont->GetInternalCompositeFont().DefaultTypeface.Fonts;
    if (Faces.Num()!=1 || !Faces[0].Font.GetFontFilename().EndsWith(TEXT("AGFuturaMon.ttf"))) return false;
    const auto Cache=FEngineFontServices::Get().GetFontCache();
    for (TCHAR Ch:FStringView(TEXT("GATHER+0123456789,·/МОНГОЛӨөҮүХүнсТөмөр")))
        if (!Cache->CanLoadCodepoint(Faces[0].Font,Ch,EFontFallback::FF_NoFallback)) return false;
    return true;
}

// Opt-in only. Run in an independent game process with -SteppeCheck.
void ASteppeController::SmokeTest(float Dt)
{
    static constexpr int32 WorksiteIds[]={29*384+29,183*384+216,197*384+187,183*384+191,188*384+183};
    constexpr int32 GoldWash=53*384+56;
    // Move after capture so the previous rendered frame stays on the requested site.
    if (TestStage>=2 && TestClock==0 && FParse::Param(FCommandLine::Get(),TEXT("SiteTour")))
    {
        if (FScreenshotRequest::IsScreenshotRequested()) return;
        Action(EMapAction::CycleSite,1);
    }
    const bool bPassTour=FParse::Param(FCommandLine::Get(),TEXT("PassTour"));
    if (bPassTour && TestStage>0 && TestClock==0)
    {
        if (FScreenshotRequest::IsScreenshotRequested()) return;
        if (TestStage<=Grid.Gates.Num()) Action(EMapAction::Gate,TestStage-1);
        else if (TestStage==Grid.Gates.Num()+1) Travel(Grid.Gates[4],295,true);
    }
    if (CityTraveling() || bTowardCity!=bCity) return;
    const double PreviousClock=TestClock;
    TestClock+=FMath::Min(.1f,Dt);
    // Resource visits use separate camera, tap, capture and close steps. The HUD
    // has at least 450 ms of game time to finish opening before each capture.
    constexpr int32 FirstResourceStage=26;
    const bool bCityTour=FParse::Param(FCommandLine::Get(),TEXT("CityTour"));
    constexpr int32 EndOfBuildingTour=6+3*SteppeCity::SettlementCount;
    // Record the actual opening frames with -CityTour -PopupFrames -UseFixedTimeStep -FPS=30.
    if (bCityTour && TestStage==EndOfBuildingTour+4 && FParse::Param(FCommandLine::Get(),TEXT("PopupFrames")))
    {
        static int32 Frame=0;
        if (FScreenshotRequest::IsScreenshotRequested()) return;
        static const int32 Subject=SelectedPlot;
        if (Frame<180)
        {
            TestClock=0;
            auto* HUD=CastChecked<ASteppeHUD>(GetHUD());
            if (Frame==0) ShowPlan(INDEX_NONE);
            if (Frame==12) ShowPlan(INDEX_NONE,Subject);
            if (Frame==35 || Frame==68) Action(EMapAction::BuildingInfo);
            if (Frame==80 || Frame==118) Action(EMapAction::ViewUpgrade);
            if (Frame==136) ShowPlan(INDEX_NONE);
            if (Frame==148) HUD->OpenPacks();
            if (Frame==172) HUD->BackpackPointer({2,2},true,true);
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("PopupFrame%03d.png"),Frame++),false,false);
            return;
        }
        if (Frame==180)
        {
            ShowPlan(INDEX_NONE,Subject);
            ++Frame;
        }
    }
    if (bCityTour && TestStage==EndOfBuildingTour+4 && TestClock>=.26 && PreviousClock<.26)
    {
        FScreenshotRequest::RequestScreenshot(TEXT("BuildingActions.png"),false,false);
        return;
    }
    // Optional motion proof for -CityTour -WorksiteFrames -UseFixedTimeStep -FPS=30.
    // Advance the isolated economy clock along with the animation for four seconds.
    if (bCityTour && TestStage==EndOfBuildingTour+6 && FParse::Param(FCommandLine::Get(),TEXT("WorksiteFrames")))
    {
        static int32 Frame=0;
        if (FScreenshotRequest::IsScreenshotRequested()) return;
        if (Frame<120)
        {
            if (Frame>0 && Frame%30==0)
            {
                Clock=[Time=LastSettled+1]() { return Time; };
                Settle();
            }
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("WorksiteFrame%03d.png"),Frame++),false,false);
            return;
        }
    }
    const double CityDelay=TestStage==9 ? .28 : TestStage<8 || TestStage==EndOfBuildingTour ? .85 :
        TestStage>EndOfBuildingTour ? .32 : .08;
    const double Delay=TestStage==0 ? 3.0 : bCityTour ? CityDelay :
        TestStage>=FirstResourceStage ? .45 : 1.15;
    if (TestClock<Delay || FScreenshotRequest::IsScreenshotRequested()) return;
    TestClock=0;
    auto Require=[](bool Condition,const TCHAR* Check)
    {
        if (!Condition)
        {
            UE_LOG(LogTemp,Error,TEXT("Steppe check failed: %s"),Check);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
        else UE_LOG(LogTemp,Display,TEXT("Steppe check passed: %s"),Check);
    };
    auto Key=[this](FKey K,EInputEvent Event=IE_Pressed)
    {
        InputKey(FInputKeyEventArgs(GetLocalPlayer()->ViewportClient->Viewport,
            FInputDeviceId::CreateFromInternalId(0),K,Event,FPlatformTime::Cycles64()));
    };
    auto Capture=[](const FString& Name)
    {
        FScreenshotRequest::RequestScreenshot(Name+TEXT(".png"),false,false);
    };
    constexpr const TCHAR* Kinds[]={
#define SITE(Id, English, Mongolian, Type, Story) TEXT(#Id),
#define PLACE(Key, Id, Scale)
#include "Sites.inl"
#undef PLACE
#undef SITE
    };
    // Verify the actual rendered groups as well as the grid and text table.
    if (TestStage==0)
    {
        Require(CastChecked<ASteppeHUD>(GetHUD())->HasHudTypeface(),
            TEXT("resource icons and AGFutura Mon English, Mongolian and numbers without fallback"));
        TSet<int32> Matched, Worksites, Passes;
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
        {
            auto* Group=Cast<UInstancedStaticMeshComponent>(It->GetRootComponent());
            if (!Group || !Group->GetStaticMesh()) continue;
            const FString Mesh=Group->GetStaticMesh()->GetName();
            if (Mesh==TEXT("SM_RiverGate")) Require(false,TEXT("legacy river gates removed"));
            if (Mesh==TEXT("SM_MountainPass") && Group->GetStaticMesh()->GetNumLODs()==2)
            {
                for (int32 I=0; I<Group->GetInstanceCount(); ++I)
                {
                    FTransform T;
                    Group->GetInstanceTransform(I,T,true);
                    const int32 Gate=Grid.Gates.IndexOfByPredicate([&](FVector2D P) {
                        return FVector::Dist(Grid.World(P),T.GetLocation())<1;
                    });
                    if (Gate!=INDEX_NONE) Passes.Add(Gate);
                }
            }
            if (Mesh.StartsWith(TEXT("SM_Node")) && Group->GetStaticMesh()->GetNumLODs()==2)
            {
                for (int32 I=0; I<Group->GetInstanceCount(); ++I)
                {
                    FTransform T;
                    Group->GetInstanceTransform(I,T,true);
                    FVector P=T.GetLocation()/100.;
                    const int32 Id=Grid.CellAt({P.Y,P.X});
                    if (Grid.Cells.IsValidIndex(Id) && Grid.Cells[Id].Level &&
                        Grid.Cells[Id].Resource<SteppeCity::ResourceCount &&
                        Mesh==SteppeCity::Resources[Grid.Cells[Id].Resource].Mesh &&
                        FVector::Dist(Grid.World(Grid.Centre(Id)),T.GetLocation())<1)
                        Worksites.Add(Id);
                }
            }
            if (!Mesh.StartsWith(TEXT("SM_Site"))) continue;
            for (int32 I=0; I<Group->GetInstanceCount(); ++I)
            {
                FTransform T;
                Group->GetInstanceTransform(I,T,true);
                int32 Id=Grid.Sites.IndexOfByPredicate([&](const FSteppeSite& S) {
                    return Mesh==FString(TEXT("SM_Site_"))+Kinds[int32(S.Kind)] &&
                        FVector::Dist(Grid.World(S.Point),T.GetLocation())<1 &&
                        FMath::IsNearlyEqual(T.GetScale3D().X,double(S.Scale),.001);
                });
                if (Id!=INDEX_NONE) Matched.Add(Id);
            }
        }
        Require(Worksites.Num()==2220,TEXT("all resource types, positions and detail levels"));
        Require(Matched.Num()==43,TEXT("all 43 landmarks match their grid positions, designs and scales"));
        Require(Passes.Num()==18,TEXT("18 mountain passes match the travel grid and both detail levels"));
        bool bSealed=true;
        for (int32 I=0; I<Grid.Cells.Num(); ++I)
        {
            const auto& C=Grid.Cells[I];
            if (C.Travel<=0 || C.IsPass()) continue;
            const int32 W=Grid.Width;
            if (I%W==0 || I%W==W-1 || I<W || I>=W*(W-1)) { bSealed=false; break; }
            for (int32 Offset : {1,W-1,W,W+1})
            {
                const auto& Next=Grid.Cells[I+Offset];
                if (Next.Zone!=C.Zone && Next.Travel>0 && !Next.IsPass()) bSealed=false;
            }
        }
        Require(bSealed,TEXT("outer rim and all eight travel directions sealed outside the gates"));
    }
    if (bCityTour)
    {
        using namespace SteppeCity;
        auto* HUD=CastChecked<ASteppeHUD>(GetHUD());
        const int32 Stage=TestStage++;
        constexpr int32 Pasture=int32(EBuilding::LivestockPasture), Quarry=int32(EBuilding::StoneQuarry);
        constexpr int32 GoldMine=int32(EBuilding::GoldMine), Hospital=int32(EBuilding::Hospital);
        auto Plot=[](int32 I,int32 Copy=0) {
            if (I==TowerPlan) return TowerPlot;
            // The five producers occupy clusters of four on the outskirts.
            // Leave a second HQ-sized space open to exercise moves at capacity.
            constexpr struct { int32 X,Y; } Town[]={
                {20,17},{18,22},{27,22},{13,22},{22,22},{27,17},{27,13}, // Main
                {10,8},{14,8},{18,3},{13,3},{22,3},{27,3},{14,13},{13,27},{22,27},{18,27}, // Military
                {6,8},{6,22},{6,13},{33,22},{33,13},{27,8},{32,8},{32,3}, // Economic
                {27,27},{37,3},{37,8} // Special
            };
            static_assert(UE_ARRAY_COUNT(Town)==SettlementCount);
            const int32 X=Town[I].X,Y=Town[I].Y;
            return Y*Columns+X+(Copy%2)*(X<20 ? -4 : 4)+(Copy/2)*(Y==8 ? -5 : Y==13 ? 4 : 5)*Columns;
        };
        constexpr int32 Dest=11*Columns+20;
        auto TapTile=[&](int32 Id) {
            // Pick occupied tiles at their centres, and place even-sized plots
            // at the grid intersection between their four middle tiles.
            const FVector Aim=Preview<0 ? Location(Id) : Location(Id,Preview);
            FVector2D Pixel;
            if (!ProjectWorldLocationToScreen(Aim,Pixel) || CityPick(Pixel,false)!=Id || HUD->OverHUD(Pixel))
                Require(false,TEXT("project a clickable city tile"));
            else HUD->Tap(Pixel);
        };
        // Exercise the same press, motion and release path as real city input.
        int32 Width,Height;
        GetViewportSize(Width,Height);
        auto Pointer=[&](int32 Id,bool Down=false,bool Up=false,double Drift=0.) {
            FVector2D Pixel;
            if (!ProjectWorldLocationToScreen(Location(Id),Pixel) || HUD->OverHUD(Pixel))
                Require(false,TEXT("project an unobstructed pointer position"));
            else CityPointer(*HUD,Pixel+FVector2D(Drift,0),Height,Down,Up);
        };
        auto Footprint=[&](int32 Id,int32 Plan,bool bEmpty=false) {
            if (!Fits(Id,Plan)) return false;
            const int32 Size=Catalog[Plan].Size;
            const int32 First=Id-(Size/2)*(Columns+1);
            for (int32 Y=0; Y<Size; ++Y)
                for (int32 X=0; X<Size; ++X)
                {
                    const int32 Cell=First+Y*Columns+X;
                    if (PlotAt(Cell)!=(bEmpty ? INDEX_NONE : Id) || PlanAt(Cell)!=(bEmpty ? INDEX_NONE : Plan))
                        return false;
                }
            return true;
        };
        auto Advance=[&](int64 Seconds) {
            Clock=[Time=LastSettled+Seconds]() { return Time; };
            Settle();
        };
        auto Paid=[&](const TArray<int64>& Before,int32 Plan,int32 Level) {
            const auto Cost=Catalog[Plan].Cost(Level);
            for (int32 R=0; R<ResourceCount; ++R)
                if (Before[R]-Stock(R)!=Cost[R]) return false;
            return true;
        };
        // The camera tour uses a funded, staged town. EconomyChecks builds each prerequisite normally.
        auto PrepareHQUpgrade=[&](int32 Level) {
            for (const auto& Need:Catalog[0].At(Level).RequiredBuildings)
            {
                auto& State=Progress.FindChecked(Plot(Need.Plan));
                State.Level=FMath::Max(State.Level,Need.Level);
            }
        };
        auto Look=[&](int32 Plan,double Widths=1.5) {
            const double Span=Widths*Catalog[Plan].Size*TileSize;
            CityFocus=CityGoal=PlotCentre(Plot(Plan),Plan)+FVector2D(0,Span*.11);
            CityTarget=CitySpan=Span;
        };
        constexpr int32 End=EndOfBuildingTour;
        if (Stage==0) Capture(TEXT("CityWorld"));
        else if (Stage==1) Travel(Grid.Centre(WorksiteIds[0]),65,true);
        else if (Stage==2)
        {
            Select(WorksiteIds[0]);
            Key(EKeys::SpaceBar);
        }
        else if (Stage==3)
        {
            Key(EKeys::SpaceBar,IE_Released);
            bool Ready=bCity && CityTrip==1 && CityGround && !bCatalog && Display && Display->IsHidden();
            for (auto& Actor:CityActors) Ready&=Actor->GetStaticMeshComponent()->GetStaticMesh()!=nullptr;
            for (int32 I=0; I<Capacity; ++I) Ready&=TileAt(TileCentre(I))==I;
            Require(Ready && Columns==40 && Rows==30 && FMath::IsNearlyEqual(TileSize,1.6) &&
                Progress.Num()==2 && LevelAt(Layout.IndexOfByKey(0))==1 && LevelAt(TowerPlot)==1 && !Owners.Contains(TowerPlot),
                TEXT("Space opens a 1,200 tile city with the starter headquarters and four permanent lookouts"));
            Require(TileAt({-32,-24})==0 && TileAt({32,0})<0 && TileAt({0,24})<0 &&
                TileAt({0,-24.01})<0 && TileAt({-32.01,0})<0,TEXT("grid boundaries"));
            EconomyChecks();
            // Neither legacy grid stored levels, timers or resource balances.
            // Neighbouring plots may overlap after enlarging the buildings.
            for (bool V2 : {false,true})
            {
                CitySlot=TEXT("CityTest_")+FGuid::NewGuid().ToString();
                const FString OldSlot=CitySlot+TEXT("_Legacy");
                auto* Old=NewObject<USteppeCitySave>();
                const TCHAR* Keys[]={TEXT("Headquarters"),TEXT("WarCouncil"),TEXT("WarCouncil"),
                    TEXT("HorseRanch"),TEXT("SacredOvoo"),TEXT("AllianceCapital"),TEXT("SilverMine"),
                    TEXT("SilverMine"),TEXT("SilverMine"),TEXT("SilverMine"),TEXT("SilverMine")};
                for (int32 I=0; I<UE_ARRAY_COUNT(Keys); ++I)
                    Old->Plots.Add(V2 ? 3*48+3+4*I : I,FName(Keys[I]));
                Old->Plots.Add(V2 ? 33*48+45 : 191,FName(Catalog[0].Key));
                Require(UGameplayStatics::SaveGameToSlot(Old,OldSlot,0),TEXT("create isolated legacy layout"));
                if (V2) LoadLayout(FString(),OldSlot);
                else LoadLayout(OldSlot);
                bool Migrated=InstanceCount(0)==1 && InstanceCount(1)==2 && InstanceCount(GoldMine)==5 &&
                    BuildBlock(GoldMine) && Production(int32(EResource::Gold))==5*Catalog[GoldMine].ProductionAt(1);
                int32 Restored=0;
                for (int32 I=0; I<Capacity; ++I)
                    if (Buildings[I])
                    {
                        Migrated&=LevelAt(I)==1 && RemainingAt(I)==0 && Footprint(I,Layout[I]);
                        ++Restored;
                    }
                auto* Original=Cast<USteppeCitySave>(UGameplayStatics::LoadGameFromSlot(OldSlot,0));
                auto* Converted=Cast<USteppeCitySave>(UGameplayStatics::LoadGameFromSlot(CitySlot,0));
                Require(Migrated && Restored==8 && Original && Original->Plots.OrderIndependentCompareEqual(Old->Plots) &&
                    Converted && Converted->Plots.Num()==Restored+1 && Converted->Progress.Num()==Restored+1 && LevelAt(TowerPlot)==1,
                    V2 ? TEXT("V2 migration preserves original, maps gold and keeps excess copies but no world plans or second HQ") :
                    TEXT("V1 migration preserves original, maps gold and keeps excess copies but no world plans or second HQ"));
                LoadLayout();
                Require(!bSaveFailed && Progress.Num()==Restored+1 && InstanceCount(GoldMine)==5,
                    TEXT("grandfathered city reloads without trimming or granting extra plots"));
                ClearCity();
                if (V2 && Converted)
                {
                    // A damaged current save must not be replaced with the empty
                    // layout or auto-migrated again from a still-present old slot.
                    TGuardValue<bool> Protect(bReadOnlySave,false), Warning(bSaveFailed,false);
                    auto& Corrupt=Converted->Progress.CreateIterator().Value();
                    Corrupt.SecondsLeft=-1;
                    Require(UGameplayStatics::SaveGameToSlot(Converted,CitySlot,0),TEXT("create invalid timer"));
                    LoadLayout();
                    Require(bReadOnlySave && Progress.IsEmpty() && !GatherAmount(WorksiteIds[0]),
                        TEXT("invalid timer protects the save and disables gathering"));
                    bReadOnlySave=bSaveFailed=false;
                    Converted->Progress.Reset();
                    Require(UGameplayStatics::SaveGameToSlot(Converted,CitySlot,0),TEXT("write isolated incomplete save"));
                    LoadLayout(FString(),OldSlot);
                    SaveLayout();
                    auto* Preserved=Cast<USteppeCitySave>(UGameplayStatics::LoadGameFromSlot(CitySlot,0));
                    Require(bReadOnlySave && bSaveFailed && !SetPlot(Dest,0) && Progress.IsEmpty() && Preserved &&
                        Preserved->Plots.Num()==Restored+1 && Preserved->Progress.IsEmpty(),
                        TEXT("incomplete save rejected and protected against overwrite"));
                }
                Require(UGameplayStatics::DeleteGameInSlot(OldSlot,0) && UGameplayStatics::DeleteGameInSlot(CitySlot,0),
                    TEXT("remove isolated legacy and converted saves"));
                CitySlot.Reset();
            }
            ResetCity();
            Require(SetPlot(Plot(0),0,Layout.IndexOfByKey(0)),TEXT("move starter HQ into the visual tour layout"));
            UpdatePlots();
            Capture(TEXT("CityStarter"));
        }
        else if (Stage==4)
        {
            const double S=SteppeCity::Scale(Width,Height);
            Require(HUD->OverHUD({Width-40*S,34*S}),
                TEXT("stock counters at the upper right"));
            for (int32 I=0; I<ResourceCount; ++I)
            {
                const FVector2D Counter(Width-(86+145*I)*S,37*S);
                Require(HUD->OverHUD(Counter) && HUD->OverHUD(Counter-FVector2D(54,23)*S) &&
                    !HUD->OverHUD(Counter+FVector2D(0,65*S)),
                    TEXT("counter and overhanging icon block clicks without a detail popup"));
                HUD->Tap(Counter);
            }
            Require(SelectedPlot<0 && !bCatalog && !HUD->BackpackActive(),TEXT("wallet taps leave the city unobstructed"));
            Require(HUD->OverHUD({Width-122*S,Height-52*S}) && HUD->OverHUD({Width-52*S,Height-122*S}) &&
                HUD->OverHUD({Width-52*S,Height-52*S}) && !HUD->OverHUD({Width-52*S,Height-192*S}),
                TEXT("backpack beside the globe with build above and the old position clear"));
            HUD->Tap({Width-122*S,Height-52*S});
            Require(HUD->BackpackActive(),TEXT("tapping beside the world button opens the backpack"));
            HUD->BackpackTap(1);
            Require(HUD->TapAction(EMapAction::Catalog,0),TEXT("open build drawer"));
        }
        else if (Stage==5)
        {
            Require(bCatalog && HUD->HasCityIcons() && SettlementCount==28 && Groups==4 && ResourceCount==5,
                TEXT("28 settlement designs in four categories and five economic resources"));
            bool Filtered=true;
            for (int32 I=SettlementCount; I<Count; ++I)
            {
                Action(EMapAction::Preview,I);
                Filtered&=!IsSettlement(I) && !HUD->TapAction(EMapAction::Preview,I) &&
                    Preview<0 && BuildBlock(I) && !SetPlot(Dest,I);
            }
            Require(Filtered,TEXT("alliance, neutral, holy and retired plans rejected by menu and placement"));
            Require(!HUD->TapAction(EMapAction::Preview,1) && !SetPlot(Dest,1),TEXT("headquarters unlock required"));
            const double S=SteppeCity::Scale(Width,Height);
            HUD->Tap({Width-200*S,180*S});
            Require(Preview==int32(EBuilding::Warehouse) && InspectedPlan<0 && ActivePlots().IsEmpty() &&
                Stock(1)==StarterWallet[1],TEXT("first row starts warehouse placement directly without charging"));
            Action(EMapAction::Cancel);
            Capture(TEXT("CityMenu"));
        }
        else if (Stage<9)
        {
            // The full economic replay above starts at HQ 1. Use a funded HQ 15
            // for the camera, placement, gesture and visual regression tour.
            if (Stage==6)
            {
                auto* Mesh=Model(Catalog[0].Key);
                Require(Footprint(Plot(0),0) && Mesh && Mesh->GetNumLODs()==2 && BuildBlock(0) &&
                    !SetPlot(Dest,0) && !SetPlot(Plot(0),INDEX_NONE),TEXT("starter HQ cannot be duplicated or demolished"));
                Progress.FindChecked(Plot(0)).Level=RewardedHQ=15;
                Wallet.Init(1'000'000'000,ResourceCount);
                ShowPlan(INDEX_NONE,Plot(0));
                Action(EMapAction::ViewUpgrade);
            }
            else if (Stage==7)
            {
                Require(UpgradeBlock(Plot(0)) && !HUD->TapAction(EMapAction::Upgrade,0),
                    TEXT("missing required buildings disable the HQ upgrade button"));
                Capture(TEXT("CityRequirements"));
            }
            else
            {
                Require(HUD->TapAction(EMapAction::GoToBuilding,TowerPlan) && !bUpgradeOpen && !bCatalog &&
                    SelectedPlot==TowerPlot && Preview<0 && Stock(1)==1'000'000'000,
                    TEXT("Go to the permanent tower requirement selects its corner without placing it"));
                ShowPlan(INDEX_NONE);
                bCatalog=true;
                CityFocus=CityGoal=Centre;
                CityTarget=CitySpan=DefaultSpan;
                Action(EMapAction::Category,int32(EGroup::Main));
            }
        }
        else if (Stage<End)
        {
            // Give the drawer a frame to react between selection, placement and
            // checking that the newly capped row is no longer clickable.
            const int32 Index=(Stage-6)/3;
            const auto& Plan=Catalog[Index];
            if (Index==TowerPlan)
            {
                Require(InstanceCount(Index)==1 && LevelAt(TowerPlot)==1 && !HUD->TapAction(EMapAction::Preview,Index) &&
                    !SetPlot(Dest,Index) && !Owners.Contains(TowerPlot),TEXT("perimeter towers require no buildable lawn plot"));
                if (Stage%3==2) Require(HUD->TapAction(EMapAction::Category,int32(Catalog[Index+1].Group)),
                    TEXT("switch to economic category"));
                return;
            }
            const bool Producer=Index>=Pasture && Index<=GoldMine;
            const int32 Copies=Producer ? 4 : 1;
            if (Stage%3==0)
            {
                Require(IsSettlement(Index) && Plan.Limit==Copies &&
                    Plan.Size==(Plan.Group==EGroup::Economic ? 3 : Index==0 ? 6 : 4) &&
                    Plan.Output==(Producer ? EResource(Index-Pasture) : EResource::None) &&
                    InstanceCount(Index)==0 && HUD->TapAction(EMapAction::Preview,Index),Plan.Name);
                if (Index==Pasture)
                {
                    Capture(TEXT("CityEconomy"));
                    Key(EKeys::LeftShift);
                }
            }
            else if (Stage%3==1)
            {
                auto* Mesh=Model(Plan.Key);
                Require(Preview==Index && Mesh && Mesh->GetNumLODs()==2 && CanPlace(Plot(Index)) &&
                    !CanPlace(INDEX_NONE) && !CanPlace(Capacity),Plan.Name);
                if (!Mesh) return;
                const auto Bounds=Mesh->GetBoundingBox();
                const double HalfSpan=Plan.Size*TileSize*50.;
                const double Reach=FMath::Max(FMath::Max(-Bounds.Min.X,-Bounds.Min.Y),FMath::Max(Bounds.Max.X,Bounds.Max.Y));
                Require(Reach*ModelScale(Index)<=HalfSpan+.1,
                    TEXT("scaled model fits inside the placement footprint"));
                if (Index<2 || Index==Pasture)
                {
                    const int32 Half=Plan.Size/2, Far=Plan.Size-Half;
                    const int32 SW=Half*Columns+Half, NE=(Rows-Far)*Columns+Columns-Far;
                    Require(CanPlace(SW) && CanPlace(NE) &&
                        !CanPlace(SW-1) && !CanPlace(SW-Columns) && !CanPlace(NE+1) && !CanPlace(NE+Columns),
                        TEXT("footprint can touch all four edges but cannot cross them"));
                    if (Index==Pasture)
                    {
                        const int32 Id=Plot(Pasture);
                        Require(PlotCentre(Id,Pasture)==TileCentre(Id) && CanPlace(Id) && !CanPlace(Id+1),
                            TEXT("3x3 plots centre on a tile and stop at the barracks edge"));
                    }
                    if (Index==1)
                    {
                        const int32 Corner=Plot(0)+4*(Columns+1);
                        Require(!CanPlace(Corner) && CanPlace(Corner+1) && CanPlace(Corner+Columns),
                            TEXT("one shared corner tile blocks construction beside headquarters"));
                    }
                }
                for (int32 Copy=0; Copy<Copies; ++Copy)
                {
                    if (Copy>0)
                    {
                        if (Index==Pasture) Require(Preview==Index && CanPlace(Plot(Index,Copy)),
                            TEXT("Shift keeps the blueprint ready during construction"));
                        else Action(EMapAction::Preview,Index);
                    }
                    const auto Before=Wallet;
                    const int32 Id=Plot(Index,Copy);
                    UpdateGhost(Id);
                    Require(Preview==Index && !Display->IsHidden() &&
                        Display->GetActorLocation().Equals(Location(Id,Index)) &&
                        Display->GetActorScale3D().Equals(FVector(ModelScale(Index)),.001),
                        TEXT("ghost centred and scaled to the footprint"));
                    TapTile(Id);
                    auto* Built=Buildings[Id].Get();
                    Require(Footprint(Id,Index) && Built && !Built->IsHidden() &&
                        Built->GetStaticMeshComponent()->GetStaticMesh()==Mesh &&
                        Built->GetActorLocation().Equals(Location(Id,Index)) &&
                        Built->GetActorScale3D().Equals(FVector(ModelScale(Index)),.001) &&
                        InstanceCount(Index)==Copy+1 && LevelAt(Id)==0 && RemainingAt(Id)==Plan.Duration(1) &&
                        ActivePlots().Num()==Copy+1 && !SetPlot(Id,Index) && Paid(Before,Index,1),
                        TEXT("each simultaneous placement reserves its footprint, takes one slot and charges once"));
                }
                if (Index==Pasture) Key(EKeys::LeftShift,IE_Released);
                Require(Preview<0 && Footprint(Dest,Index,true) && BuildBlock(Index) && !SetPlot(Dest,Index),
                    TEXT("cap ends placement and rejects another building"));
                if (Index==1) Capture(TEXT("CityConstruction"));
                if (Index==Hospital) Capture(TEXT("CityHospitals"));
                if (Index==GoldMine) Capture(TEXT("CityLimit"));
            }
            else
            {
                Action(EMapAction::Preview,Index);
                Require(Preview<0 && !HUD->TapAction(EMapAction::Preview,Index),TEXT("capped row has no build action"));
                if (Producer) Require(!Production(Index-Pasture),
                    TEXT("no pending copy contributes production"));
                Advance(Plan.Duration(1));
                Require(LevelAt(Plot(Index))==1 && RemainingAt(Plot(Index))==0 && InstanceCount(Index)==Copies &&
                    !SetPlot(Dest,Index),TEXT("completion retains the limit"));
                if (Producer)
                {
                    const auto Before=Wallet;
                    Advance(3600);
                    bool Correct=true;
                    for (int32 R=0; R<ResourceCount; ++R)
                    {
                        const int64 Output=Pasture+R<=Index ? 4*Catalog[Pasture+R].ProductionAt(1) : 0;
                        Correct&=Production(R)==Output && Stock(R)-Before[R]==Output;
                    }
                    Require(Correct,TEXT("one hour of independent output per completed producer"));
                }
                if (Index+1==SettlementCount) Require(HUD->TapAction(EMapAction::Catalog,0),TEXT("close drawer"));
                else if (const int32 Next=int32(Catalog[Index+1].Group); Next!=CityGroup)
                    Require(HUD->TapAction(EMapAction::Category,Next),TEXT("switch category"));
            }
        }
        else if (Stage==End)
        {
            int32 Built=0, Occupied=0;
            for (int32 Plan:Layout) Built+=Plan>=0;
            for (int32 PlotId:Owners) Occupied+=PlotId>=0;
            Require(Built==43 && Occupied==531 && Footprint(Dest,0,true),
                TEXT("42 lawn buildings fit on 531 tiles beside the permanent perimeter towers"));
            Capture(TEXT("CityBuilt"));
        }
        else if (Stage==End+1)
        {
            const int32 HQ=Plot(0), Corner=HQ-3*(Columns+1);
            Pointer(HQ);
            Require(PlotAt(HoverTile)==HQ && CityGround->K2_GetVectorParameterValue(TEXT("Cursor")).B==0,
                TEXT("hovering alone leaves the selection outline off"));
            Pointer(HQ,true);
            Pointer(Dest);
            Require(!MovingPlot() && Display->IsHidden(),TEXT("a first press cannot lift an unselected building"));
            Pointer(Dest,false,true);
            Require(Footprint(HQ,0) && Footprint(Dest,0,true) && !CityGoal.Equals(CityFocus) && SelectedPlot<0,
                TEXT("first drag on building pans, cancels selection and never relocates"));
            CityGoal=CityFocus;
            Pointer(Corner,true,true);
            Pointer(Dest);
            const auto Outline=CityGround->K2_GetVectorParameterValue(TEXT("Cursor"));
            Require(SelectedPlot==HQ && Preview<0 && Display->IsHidden() && !Buildings[HQ]->IsHidden() &&
                Outline.R==HQ%Columns && Outline.G==HQ/Columns && Outline.B==-2,
                TEXT("a corner click keeps the whole building highlighted as the cursor moves away"));
            Pointer(HQ,true);
            Pointer(HQ,false,true,DragThreshold()*.6);
            Require(!bMoved && SelectedPlot==HQ && Preview<0 && Footprint(HQ,0),
                TEXT("small pointer drift on a second press is a click"));
            Pointer(Plot(5),true,true);
            Require(SelectedPlot==Plot(5) && Preview<0 && Footprint(HQ,0) && Footprint(Plot(5),5),
                TEXT("clicking another building switches selection without a move"));
            Pointer(HQ,true);
            Pointer(Dest,false,true);
            Require(SelectedPlot<0 && Preview<0 && Footprint(HQ,0) && Footprint(Plot(5),5),
                TEXT("a drag off the selection closes actions without moving a building"));
            CityGoal=CityFocus;
            Pointer(Plot(5),true,true);
            Pointer(Dest,true,true);
            Require(SelectedPlot<0 && Footprint(Dest,0,true),TEXT("clicking clear ground only deselects"));
            Pointer(HQ,true,true);
            Pointer(HQ,true);
            PressedTime-=HoldSeconds+.1;
            const int32 Blocked=Plot(0)+3;
            Pointer(Blocked);
            Require(MovingPlot() && PlanAt(Blocked)<0 && CanPlace(Blocked-1) && !CanPlace(Blocked),
                TEXT("clear centre still blocked by one column of overlap"));
            Pointer(Blocked,false,true);
            Require(SelectedPlot==HQ && Preview<0 && Display->IsHidden() && Footprint(HQ,0) && Footprint(Plot(5),5),
                TEXT("invalid move preserves both footprints"));
            Pointer(HQ,true);
            PressedTime-=HoldSeconds+.1;
            Pointer(Dest);
            const double S=SteppeCity::Scale(Width,Height);
            CityPointer(*HUD,{Width-52*S,Height-122*S},Height,false,true);
            Require(!bCatalog && SelectedPlot==HQ && Preview<0 && !Buildings[HQ]->IsHidden() && Footprint(HQ,0),
                TEXT("dropping over Build restores the selection without opening the drawer"));
            Pointer(HQ,true);
            PressedTime-=HoldSeconds+.1;
            Pointer(Blocked);
            Capture(TEXT("CityOccupied"));
        }
        else if (Stage==End+2)
        {
            Require(HUD->TapAction(EMapAction::Cancel,0) && SelectedPlot<0 && Preview<0 && !Buildings[Plot(0)]->IsHidden(),
                TEXT("cancel keeps original building"));
            TapTile(Plot(0));
            const int32 Corner=Plot(0)-3*(Columns+1);
            Pointer(Corner,true);
            PressedTime-=HoldSeconds+.1;
            Pointer(Corner+1);
            Require(MovingPlot() && !Display->IsHidden() && HoverTile==Plot(0)+1,
                TEXT("dragging from a corner preserves the grab point"));
            Pointer(Corner+1,false,true);
            bool bMovedOne=Preview<0 && Footprint(Plot(0)+1,0) && !Buildings[Plot(0)] && Buildings[Plot(0)+1];
            for (int32 Y=-3; Y<3; ++Y)
                bMovedOne&=PlanAt(Plot(0)-3+Y*Columns)<0;
            Require(bMovedOne,TEXT("one-tile move reuses the shared area and releases the old edge"));
            Pointer(Plot(0)+1,true,true);
            Pointer(Plot(0)+1,true);
            PressedTime-=HoldSeconds+.1;
            Pointer(Dest);
            Require(MovingPlot() && !Display->IsHidden() && Display->GetActorLocation().Equals(Location(Dest,0)),
                TEXT("move preview at destination"));
            Capture(TEXT("CityMove"));
        }
        else if (Stage==End+3)
        {
            // No physical mouse button is down between test stages.
            Require(SelectedPlot==Plot(0)+1 && Preview<0 && Display->IsHidden() && !Buildings[SelectedPlot]->IsHidden(),
                TEXT("losing the press cancels the preview and restores the selected building"));
            Pointer(Plot(0)+1,true);
            PressedTime-=HoldSeconds+.1;
            Pointer(Plot(0)+1-Columns);
            Pointer(Dest,false,true);
            Require(Footprint(Plot(0)+1,0,true) && !Buildings[Plot(0)+1] && Footprint(Dest,0) && Preview<0,
                TEXT("relocate without duplicating"));
            Require(!SetPlot(Plot(0),0) && !UpgradeBlock(Plot(Quarry)),
                TEXT("cannot duplicate HQ and can upgrade a quarry with all its slots occupied"));
            PrepareHQUpgrade(16);
            Require(!UpgradeBlock(Dest),TEXT("the funded HQ upgrade unlocks after the required buildings reach level 15"));
            const auto Before=Wallet;
            for (const auto Missing:{EResource::Stone,EResource::Gold})
            {
                Wallet[int32(Missing)]=0;
                const auto Insufficient=Wallet;
                Require(UpgradeBlock(Dest) && !StartUpgrade(Dest) && Wallet==Insufficient,
                    TEXT("missing stone or gold blocks upgrade without spending other resources"));
                Wallet=Before;
            }
            TapTile(Dest);
            Capture(TEXT("BuildingOpening"));
        }
        else if (Stage==End+4)
        {
            Require(HUD->TapAction(EMapAction::ViewUpgrade,0) && bUpgradeOpen && !RemainingAt(Dest),
                TEXT("upgrade icon previews the next level before payment"));
            Capture(TEXT("CityUpgrade"));
        }
        else if (Stage==End+5)
        {
            const auto Before=Wallet;
            Require(SelectedPlot==Dest && HUD->TapAction(EMapAction::Upgrade,0) && Paid(Before,0,16) &&
                LevelAt(Dest)==15 && RemainingAt(Dest)>0 && InstanceCount(0)==1 && !StartUpgrade(Dest) &&
                !StartUpgrade(Plot(Quarry)),TEXT("HQ upgrade charges once, reserves its slot and takes the builder"));
            const int32 Tower=int32(EBuilding::Watchtower);
            const auto AfterPayment=Wallet;
            Action(EMapAction::GoToBuilding,Tower);
            Require(SelectedPlot==TowerPlot && CityGoal.Equals(TowerCentre(TowerCorner)) && !bUpgradeOpen &&
                Wallet==AfterPayment,TEXT("Go selects and centers the built prerequisite without charging"));
            ShowPlan(INDEX_NONE,Dest);
            CityFocus=CityGoal=PlotCentre(Dest,0)+FVector2D(0,2);
            CityTarget=CitySpan=19;
            Advance(Catalog[0].Duration(16)/2);
            Require(Buildings[Dest]->FindComponentByTag<UStaticMeshComponent>(TEXT("Worksite"))!=nullptr,
                TEXT("active upgrade carries a worksite"));
            Capture(TEXT("CityUpgrading"));
        }
        else if (Stage==End+6)
        {
            Capture(TEXT("CityUpgradingMotion"));
        }
        else if (Stage==End+7)
        {
            Require(GrantItem(40,12,FGuid::NewGuid()) && GrantItem(41,6,FGuid::NewGuid()) &&
                HUD->TapAction(EMapAction::Timer,Dest) && HUD->BackpackActive(),
                TEXT("building countdown opens its speedups"));
            Capture(TEXT("CitySpeedups"));
        }
        else if (Stage==End+8)
        {
            const int64 Before=RemainingAt(Dest);
            const FGuid Job=JobAt(Dest);
            Require(HUD->TapAction(EMapAction::Backpack,SatchelUI::Accept) && RemainingAt(Dest)==Before-42*60 &&
                JobAt(Dest)==Job && !Owned(40) && !Owned(41),TEXT("one confirmation spends both stacks on a partial speedup"));
        }
        else if (Stage==End+9)
        {
            Require(!HUD->BackpackActive() && SelectedPlot==Dest,
                TEXT("closing speedups returns to the same active building"));
            Capture(TEXT("CitySpeedupUsed"));
        }
        else if (Stage==End+10)
        {
            Advance(RemainingAt(Dest));
            Require(!Buildings[Dest]->FindComponentByTag<UStaticMeshComponent>(TEXT("Worksite")),
                TEXT("worksite removed on completion"));
            CityFocus=CityGoal=SteppeCity::Centre;
            CitySpan=CityTarget=SteppeCity::DefaultSpan;
            Require(LevelAt(Dest)==16 && InstanceCount(0)==1 && !UpgradeBlock(Plot(Quarry)),TEXT("HQ upgrade releases builder"));
            ShowPlan(INDEX_NONE,Plot(GoldMine));
        }
        else if (Stage==End+11)
        {
            Require(HUD->TapAction(EMapAction::BuildingInfo,0) && bBuildingInfo,TEXT("open selected building info"));
            Capture(TEXT("BuildingInfo"));
        }
        else if (Stage==End+12)
        {
            const int32 Id=Plot(GoldMine);
            Require(SelectedPlot==Id && !SetPlot(Id,INDEX_NONE) && Footprint(Id,GoldMine) &&
                Buildings[Id] && InstanceCount(GoldMine)==4 && BuildBlock(GoldMine),
                TEXT("a built producer keeps its footprint and slot permanently"));
            ShowPlan(INDEX_NONE);
            // Restore the pending construction fixture for the mixed-job save test.
            auto& Construction=Progress.FindChecked(Id);
            Construction={};
            Construction.Duration=Construction.SecondsLeft=Catalog[GoldMine].Duration(1);
            Construction.JobId=FGuid::NewGuid();
            UpdateBuildingMaterial(Id);
            Require(Buildings[Id]->GetStaticMeshComponent()->GetMaterial(0)!=
                Buildings[Plot(GoldMine,1)]->GetStaticMeshComponent()->GetMaterial(0),
                TEXT("producer construction highlights one plot"));
            Require(StartUpgrade(Plot(Quarry)) && InstanceCount(Quarry)==4 && !StartUpgrade(Plot(Quarry)) &&
                ActivePlots().Num()==2,TEXT("upgrade one of four quarries while building the gold mine"));
            const auto* QuarryMaterial=Buildings[Plot(Quarry)]->GetStaticMeshComponent()->GetMaterial(0);
            Require(QuarryMaterial!=Buildings[Plot(Quarry,1)]->GetStaticMeshComponent()->GetMaterial(0) &&
                QuarryMaterial!=Buildings[Id]->GetStaticMeshComponent()->GetMaterial(0),
                TEXT("construction and upgrade highlights stay on their own buildings"));
            Advance(1);
            UpdatePlots();
            Capture(TEXT("CityProgress"));
        }
        else if (Stage==End+13)
        {
            const auto Balances=Wallet;
            const auto Fractions=Remainders;
            const auto UpgradeId=JobAt(Plot(Quarry));
            const auto ConstructionId=JobAt(Plot(GoldMine));
            const int32 TowerLevel=LevelAt(TowerPlot);
            CitySlot=TEXT("CityTest_")+FGuid::NewGuid().ToString();
            SaveLayout();
            ClearCity();
            LoadLayout();
            UpdatePlots();
            bool bRestored=!bSaveFailed && Footprint(Plot(0),0,true) && Wallet==Balances && Remainders==Fractions &&
                LevelAt(Dest)==16 && LevelAt(Plot(Quarry))==1 && LevelAt(Plot(GoldMine))==0 &&
                RemainingAt(Plot(GoldMine))==Catalog[GoldMine].Duration(1)-1 && JobAt(Plot(GoldMine))==ConstructionId &&
                RemainingAt(Plot(Quarry))==Catalog[Quarry].Duration(2)-1 && JobAt(Plot(Quarry))==UpgradeId;
            for (int32 I=0; I<SettlementCount; ++I)
            {
                if (I==TowerPlan) continue;
                for (int32 Copy=0; Copy<Catalog[I].Limit; ++Copy)
                {
                    const int32 Id=I==0 ? Dest : Plot(I,Copy);
                    bRestored&=Buildings[Id] && Footprint(Id,I);
                }
            }
            const auto* TowerRoot=Buildings[TowerPlot].Get();
            bRestored&=TowerRoot && !TowerRoot->GetStaticMeshComponent()->GetStaticMesh() &&
                LevelAt(TowerPlot)==TowerLevel && !Owners.Contains(TowerPlot);
            for (int32 Corner=0; Corner<TowerCount; ++Corner)
                bRestored&=TowerMesh(Buildings[TowerPlot],Corner)!=nullptr;
            Require(UGameplayStatics::DeleteGameInSlot(CitySlot,0) && bRestored,
                TEXT("restore 42 lawn footprints, perimeter towers, wallet, remainders, levels and both timers from an isolated save"));
            CitySlot.Reset();
            Advance(3600);
            Require(Buildings[Plot(Quarry)]->GetStaticMeshComponent()->GetMaterial(0)==
                Buildings[Plot(Quarry,1)]->GetStaticMeshComponent()->GetMaterial(0),
                TEXT("completed work returns to normal material"));
            for (int32 I:{Quarry,GoldMine})
            {
                const int32 R=int32(Catalog[I].Output);
                const int32 Level=I==Quarry ? 2 : 1;
                const int64 Seconds=Catalog[I].Duration(Level)-1;
                const int64 Yield=Catalog[I].ProductionAt(1)*3*3600 + Catalog[I].ProductionAt(Level-1)*Seconds +
                    Catalog[I].ProductionAt(Level)*(3600-Seconds)+Fractions[R];
                Require(LevelAt(Plot(I))==Level && InstanceCount(I)==4 && Stock(R)-Balances[R]==Yield/3600 &&
                    Remainders[R]==Yield%3600,
                    TEXT("production accounts for time before and after job completion"));
            }
            for (int32 I:{0,Quarry})
            {
                const int32 Id=I==0 ? Dest : Plot(I);
                for (int32 Level=LevelAt(Id)+1; Level<=Catalog[I].MaxLevel; ++Level)
                {
                    if (I==0) PrepareHQUpgrade(Level);
                    Require(StartUpgrade(Id),TEXT("start next upgrade"));
                    Advance(Catalog[I].Duration(Level));
                }
                Require(LevelAt(Id)==Catalog[I].MaxLevel && !StartUpgrade(Id),TEXT("enforce maximum level"));
            }
            Require(SetPlot(Plot(0),0,Dest) && LevelAt(Plot(0))==Catalog[0].MaxLevel,
                TEXT("moving a fully upgraded HQ preserves its level"));
            Wallet.Init(WalletMaxEach-1,ResourceCount);
            Advance(3600);
            bool Full=true;
            for (int64 Amount:Wallet) Full&=Amount==WalletMaxEach;
            Require(Full,TEXT("all producers stop at the technical cap"));
            UpdatePlots();
            Look(10,3.5);
        }
        else if (Stage==End+14) Capture(TEXT("CityClose"));
        else if (Stage==End+15) Capture(TEXT("CityMotion"));
        else if (Stage==End+16) Look(0);
        else if (Stage==End+17) Capture(TEXT("Plan_Headquarters"));
        else if (Stage==End+18) Look(10);
        else if (Stage==End+19) Capture(TEXT("Plan_MountedArcheryCamp"));
        else if (Stage==End+20) Look(Quarry);
        else if (Stage==End+21) Capture(TEXT("Plan_StoneQuarry"));
        else if (Stage==End+22) Look(GoldMine);
        else if (Stage==End+23) Capture(TEXT("Plan_GoldMine"));
        else if (Stage==End+24) Key(EKeys::SpaceBar);
        else if (Stage==End+25)
        {
            Key(EKeys::SpaceBar,IE_Released);
            Require(!bCity && CityTrip==0 && !bCatalog && Preview<0 && Selected<0 && Shrine<0 &&
                Focus.Equals(SteppeCity::Home,.01) && Goal.Equals(Focus,.01) &&
                FMath::IsNearlyEqual(Distance,ExteriorRange/FMath::Min(1.,Aspect),.01) && Distance==Target,
                TEXT("Space from a distant resource lands at the city exterior without a popup"));
            Capture(TEXT("CityExterior"));
            Require(HUD->TapAction(EMapAction::City,0),TEXT("enter by clicking the exterior"));
        }
        else if (Stage==End+26)
        {
            Require(bCity && PlanAt(Plot(0))==0 && !Buildings[Plot(0)]->IsHidden(),
                TEXT("city persists across map visits"));
            UpdateGhost(Plot(Pasture));
            Capture(TEXT("CityHover"));
        }
        else if (Stage==End+27)
        {
            Require(HUD->TapAction(EMapAction::City,0),TEXT("return using world button"));
        }
        else if (Stage==End+28)
        {
            Require(!bCity && Buildings[Plot(0)]->IsHidden() && Workers.People[0].Body->IsHidden() &&
                Workers.People[0].Shadow->IsHidden() && Focus.Equals(SteppeCity::Home,.01),
                TEXT("world button hides the city and workers and centres the exterior"));
            Travel({1024,1024},Limit,true);
            Key(EKeys::SpaceBar);
        }
        else if (Stage==End+29)
        {
            Key(EKeys::SpaceBar,IE_Released);
            Require(bCity,TEXT("enter from atlas"));
            ShowPlan(INDEX_NONE,Plot(GoldMine));
            Action(EMapAction::ViewUpgrade);
            Capture(TEXT("ProducerUpgrade"));
        }
        else if (Stage==End+30)
        {
            Require(bUpgradeOpen && !UpgradeBlock(Plot(GoldMine)) && HUD->TapAction(EMapAction::ViewUpgrade,0) &&
                !bUpgradeOpen && !RemainingAt(Plot(GoldMine)),TEXT("close single-requirement preview without paying"));
            // Use the longest camp name and all three rows in the isolated, capped city.
            const int32 Camp=int32(EBuilding::MountedArcheryCamp);
            Progress.FindChecked(Plot(Camp)).Level=20;
            HUD->Mongolian=true;
            ShowPlan(INDEX_NONE,Plot(Camp));
            Action(EMapAction::ViewUpgrade);
            Capture(TEXT("CityUpgradeMN"));
        }
        else if (Stage==End+31)
        {
            const int32 Range=int32(EBuilding::ArcheryRange);
            Require(!HUD->TapAction(EMapAction::Upgrade,0) && HUD->TapAction(EMapAction::GoToBuilding,Range) &&
                SelectedPlot==Plot(Range) && !bUpgradeOpen,TEXT("Mongolian upgrade preview links the last unmet requirement"));
            HUD->Mongolian=false;
            ShowPlan(INDEX_NONE,Plot(Pasture));
            Action(EMapAction::ViewUpgrade);
            Capture(TEXT("PastureUpgrade"));
        }
        else if (Stage==End+32)
        {
            Require(!HUD->TapAction(EMapAction::Packs,int32(EResource::Food)) &&
                HUD->TapAction(EMapAction::Packs,int32(EResource::Wood)) && HUD->BackpackActive(),
                TEXT("single-cost pasture links only to wood packs"));
        }
        else if (Stage==End+33)
        {
            Require(HUD->TapAction(EMapAction::Backpack,1) && bUpgradeOpen,TEXT("close packs on pasture preview"));
            Progress.FindChecked(Plot(Pasture)).Level=20;
            Capture(TEXT("PastureUpgradeLate"));
        }
        else if (Stage==End+34)
        {
            Require(HUD->TapAction(EMapAction::Packs,int32(EResource::Iron)) && HUD->BackpackActive(),
                TEXT("late pasture includes third cost link"));
        }
        else if (Stage==End+35)
        {
            Require(HUD->TapAction(EMapAction::Backpack,1),TEXT("close iron packs"));
            RequestCity();
        }
        else
        {
            Require(!bCity && !Overhead() && Focus.Equals(SteppeCity::Home,.01) && Previous.Equals(Focus,.01),
                TEXT("a city visit from the atlas also ends at the exterior"));
            Travel({1024,1024},Limit,true);
            RequestCity();
            AdvanceCityTrip(.06);
            Require(CityTraveling() && !bCity,TEXT("Space starts a camera animation"));
            RequestCity();
            AdvanceCityTrip(.08);
            Require(!CityTraveling() && !bCity && !bTowardCity && Overhead() &&
                Focus.Equals(FVector2D(1024,1024),.01),TEXT("reverse mid-flight back to the original atlas view"));
            UE_LOG(LogTemp,Display,TEXT("Steppe checks complete"));
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (bPassTour)
    {
        if (TestStage>Grid.Gates.Num()+1)
        {
            UE_LOG(LogTemp,Display,TEXT("Steppe checks complete"));
            FPlatformMisc::RequestExit(false);
        }
        else if (TestStage>0) Capture(FString::Printf(TEXT("Pass_%02d"),TestStage));
        ++TestStage;
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("SiteTour")))
    {
        if (TestStage==0)
            Action(EMapAction::Tier,3);
        else if (TestStage<=UE_ARRAY_COUNT(Kinds))
        {
            const int32 Index=TestStage-1;
            Require(Grid.Sites.IsValidIndex(Shrine) && int32(Grid.Sites[Shrine].Kind)==Index,Kinds[Index]);
            Capture(FString(TEXT("Site_"))+Kinds[Index]);
        }
        else
        {
            Require(Shrine==0,TEXT("tour wraps to the central cairn"));
            UE_LOG(LogTemp,Display,TEXT("Steppe checks complete"));
            FPlatformMisc::RequestExit(false);
        }
        ++TestStage;
        return;
    }
    if (TestStage>=FirstResourceStage)
    {
        constexpr const TCHAR* Shots[]={TEXT("Node_Farm"),TEXT("Node_Logging"),TEXT("Node_Quarry"),
            TEXT("Node_Iron"),TEXT("Node_Gold"),TEXT("Bubble_RightNode"),TEXT("Bubble_LeftNode")};
        const int32 Step=TestStage++-FirstResourceStage;
        const int32 Shot=Step/4;
        auto* HUD=CastChecked<ASteppeHUD>(GetHUD());
        const FBox2D Bounds=HUD->GetResourceBounds();
        if (Shot>=int32(UE_ARRAY_COUNT(Shots)))
        {
            const int32 Farm=WorksiteIds[0];
            // Keep the same popup open while the reason for disabling Gather changes.
            if (Step%4==0)
            {
                Require(!Bounds.bIsValid,TEXT("resource popup hidden after close"));
                Select(Farm);
                Wallet[0]=SteppeCity::WalletMaxEach;
                return;
            }
            Require(Bounds.bIsValid && !HUD->TapAction(EMapAction::Gather,Farm),
                TEXT("disabled node status has no gather action"));
            if (Step%4==1)
            {
                Wallet[0]=0;
                bReadOnlySave=true;
                return;
            }
            if (Step%4==2)
            {
                bReadOnlySave=false;
                Gathered.Add(Farm,Grid.Cells[Farm].Capacity);
                return;
            }
            HUD->Tap({4,4});
            Require(Selected==INDEX_NONE,TEXT("outside tap dismisses even a depleted popup"));
            Gathered.Remove(Farm);
            const int64 Available=Reserves(Farm);
            Wallet[0]=SteppeCity::WalletMaxEach-3;
            Require(Gather(Farm)==3 && Stock(0)==SteppeCity::WalletMaxEach && Gather(Farm)==0 &&
                Reserves(Farm)==Available-3 && Gather(INDEX_NONE)==0,
                TEXT("gather only whole units up to the exact technical ceiling"));
            const auto Balances=Wallet;
            const auto Depletion=Gathered;
            CitySlot=TEXT("CityTest_")+FGuid::NewGuid().ToString();
            SaveLayout();
            Wallet.Init(0,SteppeCity::ResourceCount);
            Gathered.Reset();
            LoadLayout();
            Require(UGameplayStatics::DeleteGameInSlot(CitySlot,0) && !bSaveFailed && Balances==Wallet &&
                Gathered.OrderIndependentCompareEqual(Depletion),TEXT("gathered resources and site reserves survive reload"));
            CitySlot.Reset();
            Gathered.Add(Farm,Grid.Cells[Farm].Capacity-2);
            Wallet[0]=0;
            Require(Gather(Farm)==2 && Gather(Farm)==0 && Reserves(Farm)==0 && Stock(0)==2,
                TEXT("a depleted worksite cannot yield more than its reserves"));
            const int32 NextFarm=Grid.Nearest(0,Grid.Centre(Farm),Gathered);
            Require(NextFarm!=Farm && Reserves(NextFarm)>0,TEXT("atlas skips depleted worksites"));
            UE_LOG(LogTemp,Display,TEXT("Steppe checks complete"));
            FPlatformMisc::RequestExit(false);
            return;
        }
        const bool Edge=Shot>=int32(UE_ARRAY_COUNT(WorksiteIds));
        const int32 Type=Edge ? 0 : Shot;
        const int32 Id=WorksiteIds[Type];
        int32 Width,Height;
        GetViewportSize(Width,Height);
        const double Scale=FMath::Max(.55,FMath::Min(Height/900.,Width/880.));
        const FVector2D Point=Grid.Centre(Id);
        if (Step%4==0)
        {
            Require(!Bounds.bIsValid,TEXT("no popup before resource visit"));
            // Shift by a quarter of the view width, accounting for aspect ratio.
            const double Offset=Edge ? (Shot==5 ? -1. : 1.)*23*.21224*Aspect : 0.;
            Travel(Point+FVector2D(Offset,0),23,true);
            return;
        }
        FVector2D Pixel=FVector2D::ZeroVector;
        Require(ProjectWorldLocationToScreen(Grid.World(Point),Pixel),TEXT("project resource location"));
        if (Step%4==1)
        {
            if (Shot==0)
            {
                // Tap the level on the lower-right rim of the farm.
                const FVector Tag=Grid.World(Point)+FVector(-.6,.6,0)*Grid.Cells[Id].NodeRadius()*100;
                Require(ProjectWorldLocationToScreen(Tag,Pixel),TEXT("project farm tag"));
            }
            const FVector2D Before=Goal;
            WorldPointer(Pixel,true,false);
            Require(Selected<0 && !bPressOnUI && PressIndex==Id,TEXT("world press captures resource without selecting"));
            WorldPointer(Pixel+FVector2D(60,0),false,true);
            Require(!Goal.Equals(Before) && Selected<0 && !bDrag,TEXT("a drag starting on the worksite pans only"));
            Goal=Before;
            WorldPointer(Pixel,true,true);
            Require(Selected==Id && Grid.Cells[Id].Resource==Type,Shots[Shot]);
            if (Shot==0)
                Require(Grid.Cells[Id].Level==1 && Grid.Cells[Id].Capacity==78000,
                    TEXT("level 1 farm tag selects 78,000 food"));
        }
        else if (Step%4==2)
        {
            Require(Selected==Id && Bounds.bIsValid && Bounds.Min.X>=0 && Bounds.Min.Y>=0 &&
                Bounds.Max.X<=Width && Bounds.Max.Y<=Height,TEXT("popup fits viewport"));
            if (Edge)
            {
                Require(Shot==5 ? Pixel.X>Width*.65 && Bounds.Max.X<Pixel.X :
                    Pixel.X<Width*.35 && Bounds.Min.X>Pixel.X,TEXT("popup opposite off-centre farm"));
                Require(Bounds.GetCenter().Y<Pixel.Y-20*Scale,TEXT("popup raised above node centre"));
            }
            Capture(Shots[Shot]);
        }
        else
        {
            if (!Edge)
            {
                const int64 Amount=10*Grid.Cells[Id].Level;
                const int64 Available=Reserves(Id);
                auto Expected=Wallet;
                Expected[Type]+=Amount;
                Require(HUD->TapAction(EMapAction::Gather,Id) && Wallet==Expected &&
                    Reserves(Id)==Available-Amount,TEXT("gather into the matching resource from its world popup"));
            }
            const auto AfterGather=Wallet;
            if (Edge) HUD->Tap(Pixel);
            else
            {
                const FVector2D Before=Goal;
                WorldPointer(Bounds.GetCenter(),true,false);
                WorldPointer(Bounds.GetCenter()+FVector2D(24,0),false,true);
                Require(Goal.Equals(Before),TEXT("world popup blocks camera panning"));
            }
            Require(Selected==INDEX_NONE && Wallet==AfterGather,TEXT("drag or repeat node tap closes without gathering"));
        }
        return;
    }
    switch (const int32 Stage=TestStage++)
    {
        case 0:
            Require(Ground && Grid.Nodes.Num()==2220 && Grid.Sites.Num()==43 && Grid.Gates.Num()==18 &&
                Grid.Cells.Num()==147456,TEXT("seed 1206 world"));
            Require(Grid.Cells[WorksiteIds[1]].Capacity==3000000,TEXT("logging camp capacity"));
            for(int32 Type=0; Type<SteppeCity::ResourceCount; ++Type)
                Require(Grid.Nearest(Type,Focus,Gathered)!=INDEX_NONE,TEXT("resource search"));
            Capture(TEXT("River"));
            break;
        case 1: Key(EKeys::W); break;
        case 2:
            Key(EKeys::W,IE_Released);
            Require(Focus.Y>10,TEXT("keyboard pan"));
            Travel(Grid.Centre(WorksiteIds[1]),39,true);
            break;
        case 3:
        {
            int32 Width,Height;
            GetViewportSize(Width,Height);
            CastChecked<ASteppeHUD>(GetHUD())->Tap({Width*.5,Height*.5});
            Require(Selected==WorksiteIds[1],TEXT("click logging camp"));
            break;
        }
        case 4:
            Require(CastChecked<ASteppeHUD>(GetHUD())->GetResourceBounds().bIsValid,TEXT("logging popup visible"));
            Capture(TEXT("LoggingCamp"));
            break;
        case 5: Key(EKeys::M); break;
        case 6:
        {
            Key(EKeys::M,IE_Released);
            Require(Overhead() && Selected<0,TEXT("atlas shortcut"));
            bool bReachable=true;
            for (FVector2D Gate:Grid.Gates)
            {
                FVector2D Pixel;
                if (!ProjectWorldLocationToScreen(Grid.World(Gate),Pixel)) { bReachable=false; break; }
                CastChecked<ASteppeHUD>(GetHUD())->Tap(Pixel);
                bReachable &= Goal.Equals(Gate,1.) && Target<100;
            }
            Require(bReachable,TEXT("all pass icons lead to their own doors"));
            Travel({1024,1024},Limit,true);
            Capture(TEXT("Atlas"));
            break;
        }
        case 7: Key(EKeys::M); break;
        case 8:
            Key(EKeys::M,IE_Released);
            Require(Distance<40 && (Focus-Grid.Centre(WorksiteIds[1])).Size()<1,TEXT("return to previous view"));
            Zoom(-2,{700,412});
            break;
        case 9:
            Require(Distance>55,TEXT("zoom"));
            Action(EMapAction::Tier,3);
            break;
        case 10:
            Require(Shrine==0 && Grid.Sites[0].Kind==ESiteKind::Heaven,TEXT("visit central cairn"));
            Capture(TEXT("Heaven"));
            break;
        case 11: Key(EKeys::Two); break;
        case 12:
            Key(EKeys::Two,IE_Released);
            Require((Focus-FVector2D(894,2004)).Size()<1,TEXT("region shortcut"));
            Capture(TEXT("Taiga"));
            break;
        case 13: Key(EKeys::Home); break;
        case 14:
            Require((Focus-FVector2D(-10,4)).Size()<1,TEXT("home"));
            Key(EKeys::Home,IE_Released);
            Key(EKeys::F1);
            break;
        case 15:
            Key(EKeys::F1,IE_Released);
            Require(bSurvey,TEXT("F1 survey"));
            Key(EKeys::G);
            Key(EKeys::Tab);
            break;
        case 16:
            Key(EKeys::G,IE_Released);
            Key(EKeys::Tab,IE_Released);
            Require(bLines && Layer==1 && Overlay,TEXT("grid and zone overlay"));
            Capture(TEXT("Survey"));
            break;
        case 17:
            Layer=2;
            UpdateMaterial();
            Travel({1024,1024},Limit,true);
            break;
        case 18:
            Capture(TEXT("Regions"));
            Layer=3;
            UpdateMaterial();
            break;
        case 19:
            Capture(TEXT("Resources"));
            Layer=4;
            UpdateMaterial();
            break;
        case 20:
            Capture(TEXT("Travel"));
            break;
        case 21:
            bSurvey=bLines=false;
            Layer=0;
            UpdateMaterial();
            Travel(Grid.Centre(GoldWash),85,true);
            break;
        case 22:
        case 23:
        case 24:
        case 25:
        {
            const bool ExpectTag=Stage!=23;
            const FVector Base=Grid.World(Grid.Centre(GoldWash));
            FVector2D Pixel=FVector2D::ZeroVector,Rim=FVector2D::ZeroVector;
            Require(ProjectWorldLocationToScreen(Base,Pixel) &&
                ProjectWorldLocationToScreen(Base+FVector(0,Grid.Cells[GoldWash].NodeRadius()*100,0),Rim),
                TEXT("project gold wash footprint"));
            // The tag lies inside the model hit box. Check which one is on top before tapping.
            auto* HUD=CastChecked<ASteppeHUD>(GetHUD());
            const double Radius=Rim.X-Pixel.X;
            const FVector2D Face=Pixel+FVector2D(.62,.50)*Radius;
            const FBox2D Hit=HUD->GetHitBounds(Face);
            Require(Hit.bIsValid && FMath::IsNearlyEqual(Hit.GetSize().Y/Radius,ExpectTag ? .52 : 2.,.005),
                ExpectTag ? TEXT("tag scales with projected node radius") : TEXT("only model hit remains after zooming out"));
            HUD->Tap(Face);
            Require(Selected==GoldWash,TEXT("gold wash clickable across zoom levels"));
            Select();
            if (Stage==25) Capture(TEXT("ResourceTag"));
            else if (Stage==24) Travel(Grid.Centre(GoldWash),36,true);
            else
            {
                Capture(ExpectTag ? TEXT("ResourceTagMid") : TEXT("ResourceTagFar"));
                Zoom(ExpectTag ? -1 : 1,Pixel);
            }
            break;
        }
    }
}
#endif
