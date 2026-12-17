#include "SteppeCity.h"
#include "SteppeGame.h"
#include "SteppeHUD.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"

namespace
{
AStaticMeshActor* CityMesh(UWorld* World,const TCHAR* Key,FVector Location,double Scale=1.)
{
    FActorSpawnParameters Params;
    Params.ObjectFlags|=RF_Transient;
    auto* Actor=World->SpawnActor<AStaticMeshActor>(Location,FRotator::ZeroRotator,Params);
    auto* Component=Actor->GetStaticMeshComponent();
    Component->SetMobility(EComponentMobility::Movable);
    Component->SetCanEverAffectNavigation(false);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetCastShadow(false);
    if (Key) Component->SetStaticMesh(SteppeCity::Model(Key));
    Actor->SetActorScale3D(FVector(Scale));
    return Actor;
}
}

void ASteppeController::CreateCity()
{
    using namespace SteppeCity;
    for (const TCHAR* Key:{TEXT("Exterior"),TEXT("MapShade")})
    {
        auto* Town=CityMesh(GetWorld(),Key,Grid.World(SteppeCity::Home));
        Town->GetStaticMeshComponent()->SetCullDistance(56000.f);
    }
    auto Enclosure=[this](const TCHAR* Key) {
        auto* Actor=CityMesh(GetWorld(),Key,Origin);
        Actor->SetActorHiddenInGame(true);
        CityActors.Add(Actor);
        return Actor->GetStaticMeshComponent();
    };
    auto* Lawn=Enclosure(TEXT("Court"));
    auto* Life=Enclosure(TEXT("Wall"))->GetMaterial(0);
    Enclosure(TEXT("Garden"));
#if WITH_EDITOR
    // A first visit after reimport must not show the fallback black material
    // while the editor compiles the city shaders. Cooked builds have these ready.
    Lawn->GetMaterial(0)->EnsureIsComplete();
    Life->EnsureIsComplete();
#endif
    CityGround=Lawn->CreateDynamicMaterialInstance(0);
    CityGround->SetVectorParameterValue(TEXT("Lattice"),FLinearColor(Columns,Rows,float(TileSize)));

    // Animation offsets in CityMotion are in model metres. Share one material per scale.
    for (int32 I=0; I<Count; ++I)
    {
        if (!IsSettlement(I)) continue;
        auto& Mat=BuildingMaterials.FindOrAdd(Catalog[I].ScalePercent);
        if (Mat) continue;
        Mat=UMaterialInstanceDynamic::Create(Life,this);
        Mat->SetVectorParameterValue(TEXT("Size"),FLinearColor::White*ModelScale(I));
    }
    GhostMaterial=UMaterialInstanceDynamic::Create(Life,this);
    GhostMaterial->SetVectorParameterValue(TEXT("PreviewTint"),FLinearColor::White);
    Display=CityMesh(GetWorld(),nullptr,Origin);
    Display->SetActorHiddenInGame(true);
    Buildings.SetNum(Capacity);
#if !UE_BUILD_SHIPPING
    if (bChecking)
    {
        CitySlot.Reset();
        Clock=[] { return int64(1'800'000'000); };
    }
#endif
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (!StartUnlimitedCity())
#endif
    {
        LoadLayout(TEXT("CityLayout"),TEXT("CityLayoutV2"),TEXT("CityLayoutV3"));
    }
    UpdatePlots();
    UpdateGhost(INDEX_NONE);
    // Keep the workers in the same visibility group as the lawn and walls.
    FRandomStream Scatter(316);
    const TCHAR* Models[]={TEXT("Worker0"),TEXT("Worker1"),TEXT("Worker2"),TEXT("Worker3")};
    for (int32 I=0; I<FCityWorkers::Population(Catalog[int32(EBuilding::Headquarters)].MaxLevel); ++I)
    {
        auto& Person=Workers.People.AddDefaulted_GetRef();
        auto* Body=Enclosure(Models[I%UE_ARRAY_COUNT(Models)]);
        auto* Shadow=Enclosure(TEXT("WorkerShade"));
        Person.Body=CastChecked<AStaticMeshActor>(Body->GetOwner());
        Person.Shadow=CastChecked<AStaticMeshActor>(Shadow->GetOwner());
        Body->SetWorldScale3D(FVector(I%2 ? .79 : .84));
        Shadow->SetWorldScale3D(FVector(.87));
        Body->SetBoundsScale(1.5f); // Raised tools can extend beyond the bind pose.
        Person.Material=Body->CreateDynamicMaterialInstance(0);
        // Scatter the first few homes across the lawn even in a small settlement.
        const int32 Cell=(I*7+6)%20;
        const int32 HomeTile=(3+Cell/5*8)*Columns+4+Cell%5*8;
        Person.Home=TileCentre(HomeTile);
        Person.Position=TileCentre(HomeTile+Scatter.RandRange(-3,3)+Columns*Scatter.RandRange(-2,2));
        Person.Yaw=Scatter.FRandRange(-180,180);
        Person.Phase=I*2.4;
    }
#if WITH_EDITOR
    if (Workers.People[0].Material) Workers.People[0].Material->GetMaterial()->EnsureIsComplete();
#endif
}

FVector ASteppeController::RoofAt(int32 Plot) const
{
    const auto* Actor=Buildings[Plot].Get();
    const auto& Bounds=Actor->GetStaticMeshComponent()->Bounds;
    FVector Roof=Actor->GetActorLocation();
    Roof.Z=Bounds.Origin.Z+Bounds.BoxExtent.Z;
    return Roof;
}

bool ASteppeController::IsClear(int32 Plot,int32 Plan,int32 Ignore) const
{
    if (!SteppeCity::Fits(Plot,Plan)) return false;
    bool Clear=true;
    SteppeCity::ForEachTile(Plot,Plan,[&](int32 Tile) {
        if (Owners[Tile]>=0 && Owners[Tile]!=Ignore) Clear=false;
    });
    return Clear;
}

void ASteppeController::UpdateBuildingMaterial(int32 Plot)
{
    Workers.Dirty=true;
    using namespace SteppeCity;
    const int32 Plan=Layout[Plot];
    const auto& State=Progress.FindChecked(Plot);
    auto* Component=Buildings[Plot]->GetStaticMeshComponent();
    auto* Base=BuildingMaterials.FindChecked(Catalog[Plan].ScalePercent).Get();
    Component->SetMaterial(0,Base);
    UpdateWorksite(Buildings[Plot],Base,State.SecondsLeft>0);
    if (State.SecondsLeft>0)
    {
        // A component would reuse its existing MID, which is shared by all
        // buildings of this scale. Only the current plot should show work.
        auto* Work=UMaterialInstanceDynamic::Create(Base->Parent,Component);
        Component->SetMaterial(0,Work);
        Work->SetVectorParameterValue(TEXT("Size"),FLinearColor::White*ModelScale(Plan));
        Work->SetVectorParameterValue(TEXT("PreviewTint"),FLinearColor(0,ModelScale(Plan),State.Level>0 ? 1.f : 0.f));
    }
}

// The save loader can restore paid work without submitting a new order.
// Geometry is shared. Only a new order needs to pass today's slot limit.
bool ASteppeController::InstallPlot(int32 Plot,int32 Plan,const FSteppeBuild& State)
{
    using namespace SteppeCity;
    if (!IsClear(Plot,Plan)) return false;
    auto* Actor=CityMesh(GetWorld(),Catalog[Plan].Key,Location(Plot,Plan),ModelScale(Plan));
    if (!Actor->GetStaticMeshComponent()->GetStaticMesh())
    {
        Actor->Destroy();
        return false;
    }
    Buildings[Plot]=Actor;
    Layout[Plot]=Plan;
    Progress.Add(Plot,State);
    ForEachTile(Plot,Plan,[&](int32 Tile){ Owners[Tile]=Plot; });
    UpdateBuildingMaterial(Plot);
    Actor->SetActorHiddenInGame(!bCity);
    return true;
}

bool ASteppeController::SetPlot(int32 Plot,int32 Plan,int32 From,int64 ExpectedRevision,FGuid TransactionId)
{
    using namespace SteppeCity;
    if (!BeginOrder(ExpectedRevision,TransactionId) || !InCity(Plot)) return false;
    if (Plan==INDEX_NONE) From=Plot;
    if (From==INDEX_NONE)
    {
        if (BuildBlock(Plan)) return false;
        FSteppeBuild State;
        State.SecondsLeft=Catalog[Plan].Duration(1);
        if (State.SecondsLeft) State.JobId=FGuid::NewGuid();
        else State.Level=1; // An older settlement without its HQ can place the free starter row.
        if (!InstallPlot(Plot,Plan,State)) return false;
        Spend(Catalog[Plan].Cost(1));
        Commit(TransactionId);
        return true;
    }
    if (!Progress.Contains(From)) return false;
    if (Plan==INDEX_NONE && Layout[From]==int32(EBuilding::Headquarters)) return false;
    if (Plan!=INDEX_NONE)
    {
        if (Layout[From]!=Plan || !IsClear(Plot,Plan,From)) return false;
        if (Plot==From) return true;
    }
    // A move transfers exactly one reservation, its timer and its actor.
    Workers.Dirty=true;
    ForEachTile(From,Layout[From],[&](int32 Tile){ Owners[Tile]=INDEX_NONE; });
    Layout[From]=INDEX_NONE;
    const auto State=Progress.FindAndRemoveChecked(From);
    auto* Actor=Buildings[From].Get();
    Buildings[From]=nullptr;
    if (Plan==INDEX_NONE)
    {
        Actor->Destroy();
        Commit(TransactionId);
        return true;
    }
    Layout[Plot]=Plan;
    Progress.Add(Plot,State);
    Buildings[Plot]=Actor;
    Actor->SetActorLocation(Location(Plot,Plan));
    Actor->SetActorHiddenInGame(!bCity);
    ForEachTile(Plot,Plan,[&](int32 Tile){ Owners[Tile]=Plot; });
    Commit(TransactionId);
    return true;
}

void ASteppeController::UpdatePlots()
{
    using namespace SteppeCity;
    // CityFloor reads the exact side length from the top three bits of Y.
    static_assert(Columns<=256 && Rows<=32);
    // A pair of adjacent buildings of the same design still has two distinct pads.
    TArray<uint8> Pixels;
    Pixels.Reserve(4*Capacity);
    for (int32 Plot:Owners)
    {
        if (Plot<0) Pixels.AddZeroed(4);
        else
        {
            const int32 Plan=Layout[Plot];
            Pixels.Append({uint8(Plan+1),uint8(Plot/Columns+32*Catalog[Plan].Size),
                uint8(Plot%Columns),uint8(Catalog[Plan].ScalePercent)});
        }
    }
    auto* Tex=UTexture2D::CreateTransient(Columns,Rows,PF_B8G8R8A8,NAME_None,Pixels);
    Tex->Filter=TF_Nearest;
    Tex->SRGB=false;
    Tex->UpdateResource();
    CityGround->SetTextureParameterValue(TEXT("Plots"),Tex);
}

void ASteppeController::ToggleCity()
{
    bCity=!bCity;
    bCatalog=bDrag=bMoved=bZoomToPoint=false;
    for (auto& Actor:CityActors) Actor->SetActorHiddenInGame(!bCity);
    Workers.Active=0; // Reapply resident visibility after toggling the whole city.
    for (auto& Actor:Buildings) if (Actor) Actor->SetActorHiddenInGame(!bCity);
    ShowPlan(INDEX_NONE);
    PanelShift=0;
    CityFocus=CityGoal=SteppeCity::Centre;
    CityTarget=SteppeCity::DefaultSpan;
    CitySpan=CityTarget*FMath::Max(1.,1.52/Aspect);
}

// Source alone selects a building. A plan alone starts construction placement.
// Only a drag from the selection supplies both and shows a move preview.
void ASteppeController::ShowPlan(int32 Index,int32 Source)
{
    if (Index!=INDEX_NONE && (!SteppeCity::IsSettlement(Index) ||
        (Source==INDEX_NONE ? BuildBlock(Index)!=nullptr : !Progress.Contains(Source) || Layout[Source]!=Index)))
        Index=Source=INDEX_NONE;
    if (MovingPlot() && Buildings[SelectedPlot]) Buildings[SelectedPlot]->SetActorHiddenInGame(!bCity);
    SelectedPlot=Source;
    Preview=Index;
    bUpgradeOpen=bBuildingInfo=false;
    InspectedPlan=INDEX_NONE;
    PlacementRequest=FGuid::NewGuid();
    PlacementRevision=Serial;
    if (!MovingPlot()) bDrag=false;
    if (SteppeCity::Valid(Index))
    {
        auto* Component=Display->GetStaticMeshComponent();
        Component->SetStaticMesh(SteppeCity::Model(SteppeCity::Catalog[Index].Key));
        Display->SetActorScale3D(FVector(SteppeCity::ModelScale(Index)));
        GhostMaterial->SetVectorParameterValue(TEXT("Size"),FLinearColor::White*SteppeCity::ModelScale(Index));
        Component->SetMaterial(0,GhostMaterial);
    }
    UpdateGhost(INDEX_NONE);
}

// A reservation at level zero is already a destination. Among equivalent plots
// favour work already underway and keep the result independent of map iteration order.
void ASteppeController::GoToBuilding(int32 Plan)
{
    using namespace SteppeCity;
    if (!bCity || !IsSettlement(Plan)) return;
    int32 Best=INDEX_NONE;
    for (const auto& Pair:Progress)
    {
        const int32 Id=Pair.Key;
        if (Layout[Id]!=Plan) continue;
        const bool Active=RemainingAt(Id)>0, BestActive=RemainingAt(Best)>0;
        if (Best<0 || LevelAt(Id)>LevelAt(Best) ||
            (LevelAt(Id)==LevelAt(Best) && (Active!=BestActive ? Active : Id<Best)))
            Best=Id;
    }
    bZoomToPoint=false;
    bCatalog=Best<0;
    if (Best>=0)
    {
        ShowPlan(INDEX_NONE,Best);
        CityGoal=PlotCentre(Best,Plan);
        CityTarget=Catalog[Plan].Size*TileSize*3.4;
        return;
    }
    CityGroup=int32(Catalog[Plan].Group);
    CityGoal=SteppeCity::Centre;
    CityTarget=SteppeCity::DefaultSpan;
    if (BuildBlock(Plan)) Action(EMapAction::InspectPlan,Plan);
    else ShowPlan(Plan);
}

bool ASteppeController::CanPlace(int32 Tile) const
{
    if (!IsClear(Tile,Preview,SelectedPlot)) return false;
    return SelectedPlot==INDEX_NONE ? !BuildBlock(Preview) : Progress.Contains(SelectedPlot) && Layout[SelectedPlot]==Preview;
}

void ASteppeController::UpdateGhost(int32 Tile)
{
    using namespace SteppeCity;
    HoverTile=Tile;
    const bool bValid=CanPlace(Tile);
    if (MovingPlot()) Buildings[SelectedPlot]->SetActorHiddenInGame(!bCity || bValid);
    Display->SetActorHiddenInGame(!bValid);
    if (bValid) Display->SetActorLocation(Location(Tile,Preview));
    // Hover shows the name in the HUD. Only the selected plot gets a gold outline.
    const int32 Plot=Preview>=0 ? Tile : SelectedPlot;
    const int32 Plan=Preview>=0 ? Preview : PlanAt(Plot);
    const int32 Highlight=Plot<0 ? 0 : bValid ? Preview+1 : Preview>=0 ? -1 : -2;
    CityGround->SetVectorParameterValue(TEXT("Cursor"),
        FLinearColor(Plot%Columns,Plot/Columns,Highlight));
    CityGround->SetVectorParameterValue(TEXT("BuildState"),
        FLinearColor(bCatalog || Preview>=0,SelectedPlot+1,IsSettlement(Plan) ? 256*Catalog[Plan].Size+Catalog[Plan].ScalePercent : 0));
}

int32 ASteppeController::CityPick(FVector2D Pixel,bool bRoof,FVector2D* Hit) const
{
    using namespace SteppeCity;
    FVector Ray,Dir;
    if (!DeprojectScreenPositionToWorld(Pixel.X,Pixel.Y,Ray,Dir) || Dir.Z>=-.01) return INDEX_NONE;
    const FVector GroundHit=Ray-Dir*(Ray.Z/Dir.Z);
    const FVector Local=(GroundHit-SteppeCity::Origin)*.01;
    FVector2D Point(Local.Y,Local.X);
    if (Hit) *Hit=Point;
    if (Preview>=0)
    {
        if (MovingPlot()) Point-=GrabOffset;
        const int32 Tile=TileAt(Point);
        if (Tile==INDEX_NONE || Catalog[Preview].Size%2) return Tile;
        // Even footprints snap to the nearest grid crossing, including red
        // candidates near the walls. Fits rejects any overhanging edge.
        const int32 X=FMath::Min(Columns-1,FMath::RoundToInt(Point.X/TileSize+Columns*.5));
        const int32 Y=FMath::Min(Rows-1,FMath::RoundToInt(Point.Y/TileSize+Rows*.5));
        return Y*Columns+X;
    }
    const int32 Tile=TileAt(Point);
    // A click on a tall roof can land on the grass behind it.
    if (bRoof && PlanAt(Tile)<0)
    {
        for (int32 Id=0; Id<Buildings.Num(); ++Id)
        {
            if (!Buildings[Id]) continue;
            const auto Bounds=Buildings[Id]->GetStaticMeshComponent()->Bounds;
            if (FMath::LineBoxIntersection(Bounds.GetBox(),Ray,GroundHit,GroundHit-Ray))
                return Id;
        }
    }
    return Tile;
}

void ASteppeController::CityTap(FVector2D Pixel)
{
    const int32 Tile=CityPick(Pixel,Preview<0);
    if (Preview<0)
    {
        ShowPlan(INDEX_NONE,PlotAt(Tile));
        return;
    }
    if (Tile==SelectedPlot || !CanPlace(Tile)) return;
    const bool bRepeat=SelectedPlot<0 && (IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift));
    if (!SetPlot(Tile,Preview,SelectedPlot,PlacementRevision,PlacementRequest))
    {
        ShowPlan(Preview,SelectedPlot);
        return;
    }
    UpdatePlots();
    // Keep Shift placement active only while another copy can be built.
    if (bRepeat && !BuildBlock(Preview))
    {
        PlacementRequest=FGuid::NewGuid();
        PlacementRevision=Serial;
        UpdateGhost(INDEX_NONE);
    }
    else ShowPlan(INDEX_NONE);
}

void ASteppeController::CityPointer(ASteppeHUD& HUD,FVector2D P,int32 Height,bool bPressed,bool bReleased)
{
    const bool bOver=HUD.OverHUD(P);
    if (bPressed)
    {
        bDrag=true; bMoved=false; Press=Last=P;
        bPressOnUI=bOver;
        FVector2D Hit;
        PressedPlot=(!bOver && Preview<0) ? PlotAt(CityPick(P,true,&Hit)) : INDEX_NONE;
        if (PressedPlot>=0 && PressedPlot==SelectedPlot)
            GrabOffset=Hit-SteppeCity::PlotCentre(SelectedPlot,PlanAt(SelectedPlot));
    }
    if (bDrag)
    {
        // Allow more hand movement on buildings without delaying ground pans or HUD clicks.
        const double Threshold=PressedPlot>=0 ? FMath::Max(10.,12.*Height/900.) : 6.;
        if (!bMoved && FVector2D::DistSquared(Press,P)>FMath::Square(Threshold))
        {
            bMoved=true;
            if (PressedPlot>=0 && PressedPlot==SelectedPlot)
                ShowPlan(PlanAt(SelectedPlot),SelectedPlot);
            else if (SelectedPlot>=0 && Preview<0)
            {
                // A pan dismisses the selection, including a drag off an action or preview.
                // ShowPlan ends the gesture, so retain this drag until release.
                ShowPlan(INDEX_NONE);
                bDrag=true;
                bPressOnUI=false;
                PressedPlot=INDEX_NONE;
            }
        }
        if (bMoved && !bPressOnUI && PressedPlot<0)
        {
            bZoomToPoint=false;
            CityGoal+=FVector2D(Last.X-P.X,(P.Y-Last.Y)/FMath::Sin(FMath::DegreesToRadians(SteppeCity::Tilt)))*(CitySpan/Height);
        }
        Last=P;
        if (bReleased)
        {
            if (!bMoved && bOver==bPressOnUI) HUD.Tap(PressedPlot>=0 ? Press : P);
            else if (MovingPlot() && !bOver) CityTap(P);
            // An invalid drop, including over the HUD, keeps the original plot selected.
            if (MovingPlot()) ShowPlan(INDEX_NONE,SelectedPlot);
            bDrag=false;
        }
    }
    const int32 Hover=!bOver && (SelectedPlot<0 || Preview>=0) ? CityPick(P,Preview<0) : INDEX_NONE;
    if (Hover!=HoverTile) UpdateGhost(Hover);
}

void ASteppeController::CityInput(double Dt)
{
    // A timer can finish during placement or a drag, even with a stationary cursor.
    if (Preview>=0 && PlacementRevision!=Serial)
    {
        PlacementRevision=Serial;
        PlacementRequest=FGuid::NewGuid();
        UpdateGhost(HoverTile);
    }
    int32 Width,Height;
    GetViewportSize(Width,Height);
    if (Width<1 || Height<1) return;
    Aspect=double(Width)/Height;
    const double Scale=SteppeCity::Scale(Width,Height);
    if (bUpgradeOpen)
    {
        if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::RightMouseButton))
        {
            bUpgradeOpen=bDrag=false;
            return;
        }
        FVector2D Pixel;
        auto* HUD=Cast<ASteppeHUD>(GetHUD());
        if (HUD && GetMousePosition(Pixel.X,Pixel.Y))
            CityPointer(*HUD,Pixel,Height,WasInputKeyJustPressed(EKeys::LeftMouseButton),WasInputKeyJustReleased(EKeys::LeftMouseButton));
        if (!IsInputKeyDown(EKeys::LeftMouseButton)) bDrag=false;
        return;
    }
    if (WasInputKeyJustPressed(EKeys::C)) Action(EMapAction::Catalog);
    if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::RightMouseButton))
    {
        bDrag=false;
        if (Preview>=0 || SelectedPlot>=0 || InspectedPlan>=0) ShowPlan(INDEX_NONE);
        else if (bCatalog) Action(EMapAction::Catalog);
        else { RequestCity(); return; }
    }
    if (WasInputKeyJustPressed(EKeys::Delete) && SelectedPlot>=0)
    {
        bDrag=false;
        Action(EMapAction::Remove);
    }
    if (WasInputKeyJustPressed(EKeys::Home))
    {
        CityGoal=SteppeCity::Centre;
        CityTarget=SteppeCity::DefaultSpan;
        bZoomToPoint=false;
    }
    if (bCatalog && WasInputKeyJustPressed(EKeys::Tab))
        Action(EMapAction::Category,(CityGroup+1)%SteppeCity::Groups);
    FVector2D Pan((IsInputKeyDown(EKeys::D)||IsInputKeyDown(EKeys::Right))-
        (IsInputKeyDown(EKeys::A)||IsInputKeyDown(EKeys::Left)),
        (IsInputKeyDown(EKeys::W)||IsInputKeyDown(EKeys::Up))-
        (IsInputKeyDown(EKeys::S)||IsInputKeyDown(EKeys::Down)));
    CityGoal+=Pan.GetSafeNormal()*(CitySpan*.86*Dt);

    auto* HUD=Cast<ASteppeHUD>(GetHUD());
    FVector2D P;
    if (HUD && GetMousePosition(P.X,P.Y))
    {
        float Wheel=GetInputAnalogKeyState(EKeys::MouseWheelAxis);
        if (!Wheel) Wheel=WasInputKeyJustPressed(EKeys::MouseScrollUp)-WasInputKeyJustPressed(EKeys::MouseScrollDown);
        if (Wheel && bCatalog && P.X>=Width-SteppeCity::PanelWidth*Scale)
            Action(EMapAction::Category,(CityGroup+(Wheel<0?1:-1)+SteppeCity::Groups)%SteppeCity::Groups);
        else if (Wheel && !HUD->OverHUD(P))
        {
            CityTarget=FMath::Clamp(CityTarget*FMath::Exp(-.185*Wheel),7.,78.);
            FVector Ray,Dir;
            bZoomToPoint=DeprojectScreenPositionToWorld(P.X,P.Y,Ray,Dir) && Dir.Z<-.01;
            if (bZoomToPoint)
            {
                const FVector Hit=(Ray-Dir*(Ray.Z/Dir.Z)-SteppeCity::Origin)*.01;
                Anchor={Hit.Y,Hit.X};
            }
        }
        CityPointer(*HUD,P,Height,WasInputKeyJustPressed(EKeys::LeftMouseButton),WasInputKeyJustReleased(EKeys::LeftMouseButton));
        if (!IsInputKeyDown(EKeys::LeftMouseButton)) bDrag=false;
    }
    else
    {
        bDrag=false;
        if (HoverTile>=0) UpdateGhost(INDEX_NONE);
    }
    if (!bDrag && MovingPlot()) ShowPlan(INDEX_NONE,SelectedPlot);

    const double Alpha=1-FMath::Exp(-Dt*(bDrag?35:10));
    PanelShift=FMath::Lerp(PanelShift,bCatalog ? SteppeCity::PanelWidth*Scale/Height : 0.,Alpha);
    const double Fit=FMath::Max(1.,1.52/FMath::Max(.4,Aspect-PanelShift));
    const double Old=CitySpan;
    CitySpan=FMath::Lerp(CitySpan,CityTarget*Fit,Alpha);
    if (bZoomToPoint)
    {
        const FVector2D Shift=(Anchor-CityFocus)*(1-CitySpan/Old);
        CityGoal+=Shift;
        CityFocus+=Shift;
        if (FMath::Abs(CitySpan-CityTarget*Fit)<.01) bZoomToPoint=false;
    }
    CityGoal.X=FMath::Clamp(CityGoal.X,-33.,33.);
    CityGoal.Y=FMath::Clamp(CityGoal.Y,-26.,26.);
    CityFocus=FMath::Lerp(CityFocus,CityGoal,Alpha);
}

void ASteppeController::CityCamera(FMinimalViewInfo& View) const
{
    const double Range=CitySpan/(2*SteppeCity::CitySlope);
    View.Rotation=FRotator(-SteppeCity::Tilt,0,0);
    const FVector Aim(CityFocus.Y,CityFocus.X+PanelShift*CitySpan*.5,0);
    View.Location=SteppeCity::Origin+(Aim-View.Rotation.Vector()*Range)*100.;
    View.FOV=FMath::RadiansToDegrees(2*FMath::Atan(SteppeCity::CitySlope*Aspect));
    View.bConstrainAspectRatio=false;
    View.PostProcessBlendWeight=1;
    View.PostProcessSettings.bOverride_ToneCurveAmount=true;
    View.PostProcessSettings.ToneCurveAmount=0;
    View.PostProcessSettings.bOverride_AutoExposureBias=true;
    View.PostProcessSettings.AutoExposureBias=0;
}
