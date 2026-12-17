#include "SteppeGame.h"
#include "SteppeHUD.h"
#include "SteppeCity.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
const FVector2D Home(-10,4), Hub(1024,1024);
const FVector2D Regions[]={{866,1298},{894,2004},{35,963},{2048,1150},{895,-281},Home};
const double Ranges[]={204,204,325,465,204,119};
const FVector2D Zones[]={Home,{1024,68},{866,1390},Hub};
const double ZoneRanges[]={119,236,182,165};
constexpr double Slope=.424474816; // Half of the original 46 degree vertical field of view.
}

ASteppeGameMode::ASteppeGameMode()
{
    PlayerControllerClass=ASteppeController::StaticClass();
    HUDClass=ASteppeHUD::StaticClass();
    DefaultPawnClass=nullptr;
    bStartPlayersAsSpectators=true;
    SpectatorClass=nullptr;
}

ASteppeController::ASteppeController()
{
    bShowMouseCursor=true;
    bAutoManageActiveCameraTarget=false;
}

void ASteppeController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    if (GetWorld()->WorldType==EWorldType::Game) GEngine->SetMaxFPS(90);
    GConfig->GetDouble(TEXT("Steppe.Input"),TEXT("MouseSlop"),MouseSlop,GGameIni);
    GConfig->GetDouble(TEXT("Steppe.Input"),TEXT("TouchSlop"),TouchSlop,GGameIni);
    GConfig->GetDouble(TEXT("Steppe.Input"),TEXT("HoldSeconds"),HoldSeconds,GGameIni);
    SetViewTarget(this);
    SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock)
        .SetHideCursorDuringCapture(false));
    bReady=Grid.Load();
    if (!bReady)
    {
        UE_LOG(LogTemp,Error,TEXT("Steppe.grid is missing or incompatible with this map."));
        return;
    }
    int32 Tiles=0;
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        if (!It->ActorHasTag(TEXT("SteppeTerrain"))) continue;
        auto* Mesh=It->GetStaticMeshComponent();
        if (!Ground) Ground=UMaterialInstanceDynamic::Create(Mesh->GetMaterial(0),this);
        Mesh->SetMaterial(0,Ground);
        ++Tiles;
    }
    UE_LOG(LogTemp,Display,TEXT("Steppe ready: %d tiles, %d cells, %d worksites, %d holy sites, %d gates"),
        Tiles,Grid.Cells.Num(),Grid.Nodes.Num(),Grid.Sites.Num(),Grid.Gates.Num());
#if !UE_BUILD_SHIPPING
    bChecking=FParse::Param(FCommandLine::Get(),TEXT("SteppeCheck"));
#endif
    CreateCity();
    Navigate(0);
}

void ASteppeController::UpdateMaterial()
{
    if (!Ground) return;
    FLinearColor Ring=FLinearColor::Black;
    if (Selected>=0)
    {
        FVector2D P=Grid.Centre(Selected);
        Ring=FLinearColor(P.X,P.Y,Grid.Cells[Selected].NodeRadius());
    }
    if (bSurvey && Layer && PaintedLayer!=Layer)
    {
        static const uint32 ZoneInk[]={0x30c5e1,0x4cca55,0xf9bf32,0xf24c31};
        static const uint32 RegionInk[]={0x9fe03f,0x0c7e5f,0x9b8feb,0xd6372a,0xea7126,0x2bd4ec};
        TArray<uint8> Pixels;
        Pixels.Reserve(Grid.Cells.Num()*4);
        for (const auto& C:Grid.Cells)
        {
            uint32 RGB=0;
            float Alpha=.66f;
            switch (Layer)
            {
            case 1: RGB=ZoneInk[C.Zone-1]; break;
            case 2: RGB=RegionInk[C.Region]; break;
            case 3: RGB=C.Level ? SteppeCity::Resources[C.Resource].SurveyColor : 0x182438; Alpha=C.Level?.95f:.54f; break;
            case 4: RGB=C.IsPass() ? 0x6cf2ff : C.Travel<=0 ? 0xf43035 : C.Travel>1 ? 0xffab26 : 0x32cc64; break;
            }
            // The landscape shader composites the survey in the same palette space as the ground.
            FColor Color=FLinearColor(((RGB>>16)&255)/255.f,((RGB>>8)&255)/255.f,(RGB&255)/255.f,Alpha).ToFColor(true);
            Pixels.Append({Color.B,Color.G,Color.R,Color.A});
        }
        Overlay=UTexture2D::CreateTransient(Grid.Width,Grid.Width,PF_B8G8R8A8,NAME_None,Pixels);
        Overlay->Filter=TF_Nearest;
        Overlay->SRGB=true;
        Overlay->UpdateResource();
        Ground->SetTextureParameterValue(TEXT("Overlay"),Overlay);
        PaintedLayer=Layer;
    }
    Ground->SetVectorParameterValue(TEXT("Selection"),bSurvey?FLinearColor::Black:Ring);
    Ground->SetVectorParameterValue(TEXT("Survey"),FLinearColor(bSurvey && bLines,bSurvey?Layer:0,bSurvey?Inspected+1:0));
}

void ASteppeController::Inspect(int32 Id)
{
    Inspected=Id;
    UpdateMaterial();
}

void ASteppeController::Select(int32 Id,int32 Holy)
{
    Selected=Id;
    Shrine=Holy;
    UpdateMaterial();
}

void ASteppeController::Travel(FVector2D Point,double Range,bool Snap)
{
    Select();
    Goal=Point;
    Target=Range;
    bZoomToPoint=false;
    if (Snap) { Focus=Goal; Distance=Target; }
}

void ASteppeController::Action(EMapAction What,int32 Index)
{
    switch(What)
    {
    case EMapAction::City: RequestCity(); break;
    case EMapAction::Catalog:
        if (!bCity) break;
        bCatalog=!bCatalog;
        ShowPlan(INDEX_NONE);
        break;
    case EMapAction::Category:
        if (bCity && bCatalog && Index>=0 && Index<SteppeCity::Groups)
        {
            CityGroup=Index;
            ShowPlan(INDEX_NONE);
        }
        break;
    case EMapAction::Preview:
        if (bCity && bCatalog && !BuildBlock(Index))
            ShowPlan(Preview==Index && SelectedPlot<0 ? INDEX_NONE : Index);
        break;
    case EMapAction::InspectPlan:
        if (bCity && bCatalog && SteppeCity::IsSettlement(Index) && BuildBlock(Index))
        {
            ShowPlan(INDEX_NONE);
            InspectedPlan=Index;
            if (SteppeCity::NeedsResources(BuildBlock(Index)))
                if (auto* HUD=Cast<ASteppeHUD>(GetHUD())) HUD->OpenReplenish(Index);
        }
        break;
    case EMapAction::GoToBuilding:
        GoToBuilding(Index);
        break;
    case EMapAction::BuildingInfo:
        if (bCity && SelectedPlot>=0 && Preview<0) bBuildingInfo=!bBuildingInfo;
        break;
    case EMapAction::ViewUpgrade:
        if (bUpgradeOpen) bUpgradeOpen=false;
        else if (bCity && SelectedPlot>=0 && Preview<0 && !RemainingAt(SelectedPlot) &&
            LevelAt(SelectedPlot)<SteppeCity::Catalog[PlanAt(SelectedPlot)].MaxLevel)
        {
            bUpgradeOpen=true;
            bBuildingInfo=false;
        }
        break;
    case EMapAction::Cancel:
        if (bCity) ShowPlan(INDEX_NONE);
        break;
    case EMapAction::Upgrade:
        if (bCity && SelectedPlot>=0 && StartUpgrade(SelectedPlot)) ShowPlan(INDEX_NONE);
        break;
    case EMapAction::Gather:
        if (!bCity && Selected==Index) Gather(Index);
        break;
    case EMapAction::Remove:
        if (bCity && SelectedPlot>=0 && SetPlot(SelectedPlot,INDEX_NONE))
        {
            ShowPlan(INDEX_NONE);
            UpdatePlots();
        }
        break;
    case EMapAction::Toggle:
        if (Target>=Limit*.86 || Overhead()) Travel(Previous,PrevRange);
        else
        {
            if (Distance<365) { Previous=Focus; PrevRange=Distance; }
            Travel(Hub,Limit);
        }
        break;
    case EMapAction::Region: Travel(Regions[Index],Ranges[Index]); break;
    case EMapAction::Zone: Travel(Zones[Index],ZoneRanges[Index]); break;
    case EMapAction::Start: Travel(Starts[Index],119); break;
    case EMapAction::Gate: Travel(Grid.Gates[Index],66); break;
    case EMapAction::Site:
    {
        const auto& Site=Grid.Sites[Index];
        Travel(Site.Point,63.*Site.Scale,true);
        Select(INDEX_NONE,Index);
        break;
    }
    case EMapAction::CycleSite:
    {
        if (!Grid.Sites.IsValidIndex(Shrine)) break;
        // The grid lists larger sites first. Visit the largest example of each kind.
        constexpr int32 Count=int32(ESiteKind::Count);
        ESiteKind Next=ESiteKind((int32(Grid.Sites[Shrine].Kind)+Count+Index)%Count);
        int32 Id=Grid.Sites.IndexOfByPredicate([Next](const FSteppeSite& S) { return S.Kind==Next; });
        if (Id!=INDEX_NONE) Action(EMapAction::Site,Id);
        break;
    }
    case EMapAction::Tier:
        for (int32 I=0; I<Grid.Sites.Num(); ++I)
            if (Grid.Sites[I].Tier==Index+1) { Action(EMapAction::Site,I); break; }
        break;
    case EMapAction::Find:
    {
        int32 Id=Grid.Nearest(Index,Previous,Gathered);
        if (Id>=0) { Travel(Grid.Centre(Id),33,true); Select(Id); }
        break;
    }
    case EMapAction::Node: Select(Selected==Index ? INDEX_NONE : Index); break;
    default: break;
    }
}

bool ASteppeController::GroundPoint(FVector2D Pixel,FVector2D& P) const
{
    FVector Origin, Dir;
    if (!DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Origin,Dir) || Dir.Z>=-.01) return false;
    Origin/=100.;
    double Start=FMath::Max(0.,(Origin.Z-165)/-Dir.Z), End=Origin.Z/-Dir.Z;
    for(double D=Start; D<=End+1; ++D)
    {
        FVector Ray=Origin+Dir*D;
        P={Ray.Y,Ray.X};
        if (Ray.Z<=Grid.Height(P))
            return Grid.CellAt(P)!=INDEX_NONE;
    }
    return false;
}

void ASteppeController::Zoom(double Steps,FVector2D Pixel)
{
    if (Steps<0 && Distance<=365) { Previous=Focus; PrevRange=Distance; }
    if ((Target-Distance)*Steps>0) Target=Distance;
    Target=FMath::Clamp(Target*FMath::Exp(-Steps*.23),23.,Limit);
    bZoomToPoint=GroundPoint(Pixel,Anchor);
}

void ASteppeController::Controls(double Dt)
{
    if (WasInputKeyJustPressed(EKeys::M)) Action(EMapAction::Toggle);
    if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::RightMouseButton))
    {
        if (bSurvey) { bSurvey=false; UpdateMaterial(); }
        else if (Overhead()) Action(EMapAction::Toggle);
        else Select();
    }
    if (WasInputKeyJustPressed(EKeys::Home)) Travel(Home,119);
    static const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
        EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    for (int32 I=0; I<10; ++I)
        if (WasInputKeyJustPressed(Keys[I])) Action(I<6?EMapAction::Region:EMapAction::Zone,I<6?I:I-6);
    if (WasInputKeyJustPressed(EKeys::F1)) { bSurvey=!bSurvey; Inspect(INDEX_NONE); Select(); }
    if (bSurvey && WasInputKeyJustPressed(EKeys::G)) { bLines=!bLines; UpdateMaterial(); }
    if (bSurvey && WasInputKeyJustPressed(EKeys::Tab)) { Layer=(Layer+1)%5; UpdateMaterial(); }

    FVector2D Pan((IsInputKeyDown(EKeys::D)||IsInputKeyDown(EKeys::Right))-
        (IsInputKeyDown(EKeys::A)||IsInputKeyDown(EKeys::Left)),
        (IsInputKeyDown(EKeys::W)||IsInputKeyDown(EKeys::Up))-
        (IsInputKeyDown(EKeys::S)||IsInputKeyDown(EKeys::Down)));
    Goal+=Pan.GetSafeNormal()*(Distance*.94*Dt);
    const FVector2D P=PointerInput.Pixel;
    if (!PointerInput.Valid) { bDrag=false; return; }
    float Wheel=GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if (Wheel==0.f) Wheel=WasInputKeyJustPressed(EKeys::MouseScrollUp)-WasInputKeyJustPressed(EKeys::MouseScrollDown);
    auto* HUD=Cast<ASteppeHUD>(GetHUD());
    if (Wheel!=0 && HUD && !HUD->BlocksPan(P)) Zoom(Wheel,P);
    WorldPointer(P,PointerInput.Pressed,PointerInput.Released);
    if (!PointerInput.Down) bDrag=false;
}

void ASteppeController::WorldPointer(FVector2D P,bool bPressed,bool bReleased)
{
    auto* HUD=Cast<ASteppeHUD>(GetHUD());
    if (!HUD) return;
    if (bPressed) StartPointer(*HUD,P);
    if (!bDrag) return;
    PointerDistance=FVector2D::Distance(Press,P);
    if (!bMoved && PointerDistance>DragThreshold())
    {
        bMoved=true;
        PressIndex=INDEX_NONE;
        if (Selected>=0 && (!bPressOnUI || HUD->GetResourceBounds().IsInside(Press))) Select();
    }
    if (bMoved && !bPressOnUI)
    {
        int32 X,Y;
        GetViewportSize(X,Y);
        bZoomToPoint=false;
        const double Rate=2*Slope*Distance/FMath::Max(1,Y);
        Goal+=FVector2D(Last.X-P.X,(P.Y-Last.Y)/FMath::Sin(FMath::DegreesToRadians(Pitch)))*Rate;
    }
    Last=P;
    if (bReleased)
    {
        if (!bMoved) ReleasePointer(*HUD,P);
        bDrag=false;
    }
}

void ASteppeController::Navigate(double Dt)
{
    int32 X,Y;
    GetViewportSize(X,Y);
    if (X>0 && Y>0) Aspect=double(X)/Y;
    bool bFull=Target>=Limit-.01;
    Limit=FMath::Min(161+1630/(Slope*FMath::Min(1.,Aspect)),7030/(Slope*FMath::Max(1.,Aspect)));
    Target=bFull ? Limit : FMath::Min(Target,Limit);
    double Old=Distance;
    Distance=FMath::Exp(FMath::Lerp(FMath::Loge(Distance),FMath::Loge(Target),1-FMath::Exp(-Dt*12)));
    if (FMath::Abs(Distance-Target)<.0001*Target) Distance=Target;
    if (bZoomToPoint)
    {
        FVector2D Shift=(Anchor-Focus)*(1-Distance/Old);
        Focus+=Shift; Goal+=Shift;
        if (Distance==Target) bZoomToPoint=false;
    }
    auto Bounded=[this](FVector2D P,double D) {
        double Half=1527*(1-FMath::Clamp((D-365)/(Limit-365),0.,1.));
        return FVector2D(FMath::Clamp(P.X,1024-Half,1024+Half), FMath::Clamp(P.Y,1024-Half,1024+Half));
    };
    Goal=Bounded(Goal,FMath::Min(Target,Distance));
    Focus=Bounded(FMath::Lerp(Focus,Goal,1-FMath::Exp(-Dt*(bDrag?38.:12.))),Distance);
    if ((Selected>=0 && Distance>220) || (Shrine>=0 && (Distance>365 ||
        FVector2D::Distance(Focus,Grid.Sites[Shrine].Point)>Distance*.52))) Select();
}

void ASteppeController::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    if (bCity)
    {
        CityCamera(View);
        if (CityTraveling()) TravelCamera(View);
        return;
    }
    const double Overview=FMath::Clamp((Distance-365)/(Limit-365),0.,1.);
    const double Aim=(Grid.Height(Focus)+1)*(1-Overview);
    Pitch=54+36*FMath::SmoothStep(0.,1.,FMath::Loge(Distance/119)/FMath::Loge(Limit/119));
    if (Shrine>=0) Pitch-=7.;
    double Back=FMath::Min(Focus.Y+511,Distance*FMath::Cos(FMath::DegreesToRadians(Pitch)));
    double Steepest=0;
    for (double D=4; D<Back; D+=3)
        Steepest=FMath::Max(Steepest,(Grid.Height(Focus-FVector2D(0,D))-Aim)/D);
    Pitch=FMath::Max(Pitch,FMath::Min(79.,FMath::RadiansToDegrees(FMath::Atan(Steepest))+5));
    Back=FMath::Clamp(Distance*FMath::Cos(FMath::DegreesToRadians(Pitch)),0.,Focus.Y+511);
    double Z=Aim+FMath::Sqrt(FMath::Max(0.,Distance*Distance-Back*Back));
    for(int32 I=-1; I<=1; ++I) Z=FMath::Max(Z,Grid.Height(Focus+FVector2D(I*5,-Back))+20);
    Pitch=FMath::RadiansToDegrees(FMath::Atan2(Z-Aim,Back));
    View.Location=FVector(Focus.Y-Back,Focus.X,Z)*100;
    View.Rotation=FRotator(-Pitch,0,0);
    View.FOV=FMath::RadiansToDegrees(2*FMath::Atan(Slope*Aspect));
    View.bConstrainAspectRatio=false;
    View.PostProcessBlendWeight=1;
    View.PostProcessSettings.bOverride_ToneCurveAmount=true;
    View.PostProcessSettings.ToneCurveAmount=0;
    View.PostProcessSettings.bOverride_AutoExposureBias=true;
    View.PostProcessSettings.AutoExposureBias=0;
    if (CityTraveling()) TravelCamera(View);
}

void ASteppeController::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!bReady) return;
    // Economy runs in both views. Automation advances its own deterministic clock.
#if !UE_BUILD_SHIPPING
    if (!bChecking)
#endif
        Settle();
    const double Step=FMath::Min(.08f,Dt);
    auto* HUD=Cast<ASteppeHUD>(GetHUD());
    SamplePointer();
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (HUD && !CityTraveling()) CityDebugInput(*HUD);
#endif
    if (HUD && !CityTraveling() && (HUD->LedgerInput() || HUD->BackpackInput()))
    {
        bDrag=false;
        if (MovingPlot()) ShowPlan(INDEX_NONE,SelectedPlot);
    }
    else if (!bUpgradeOpen && WasInputKeyJustPressed(EKeys::SpaceBar)) RequestCity();
    else if (!CityTraveling() && bTowardCity==bCity)
    {
        if (bCity) CityInput(Step);
        else
        {
            Controls(Step);
            if (!bTowardCity) Navigate(Step);
        }
    }
    if (CityTraveling() || bTowardCity!=bCity) AdvanceCityTrip(Step);
    if (bCity) Workers.Tick(*this,Step);
#if !UE_BUILD_SHIPPING
    if (bChecking)
    {
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        if (FParse::Param(FCommandLine::Get(),TEXT("MilestoneTour"))) MilestoneTour(Dt);
        else
#endif
        if (FParse::Param(FCommandLine::Get(),TEXT("BagTour"))) BagTour(Dt);
        else SmokeTest(Dt);
    }
#endif
}
