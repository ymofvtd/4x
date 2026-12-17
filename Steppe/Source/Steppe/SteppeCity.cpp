#include "SteppeCity.h"
#include "SteppeGame.h"
#include "SteppeHUD.h"
#include "SteppeWatchtower.h"
#include "SteppeWorkProps.h"
#include "Misc/PackageName.h"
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
    const TCHAR* Residents[]={TEXT("Resident0"),TEXT("Resident1"),TEXT("Resident2"),TEXT("Resident3")};
    static_assert(UE_ARRAY_COUNT(Models)==UE_ARRAY_COUNT(Residents));
    for (int32 I=0; I<int32(UE_ARRAY_COUNT(Models)); ++I)
        if (FPackageName::DoesPackageExist(FString(TEXT("/Game/City/SM_"))+Residents[I]))
            Models[I]=Residents[I];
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

void ASteppeController::GrowDeliveryPool(int32 Count)
{
    // Allocate only on a rise in simultaneous demand. Actors and MIDs stay
    // in the city visibility group and are reused across jobs and reloads.
    while (Workers.Carriers.Num()<Count)
    {
        const int32 I=Workers.Carriers.Num();
        const auto& Model=Workers.People[I%4];
        auto& P=Workers.Carriers.AddDefaulted_GetRef();
        P.Body=CityMesh(GetWorld(),nullptr,SteppeCity::Origin,.83);
        P.Shadow=CityMesh(GetWorld(),nullptr,SteppeCity::Origin,.87);
        CityActors.Add(P.Body);
        CityActors.Add(P.Shadow);
        P.Body->SetActorHiddenInGame(true);
        P.Shadow->SetActorHiddenInGame(true);
        auto* Body=P.Body->GetStaticMeshComponent();
        Body->SetStaticMesh(Model.Body->GetStaticMeshComponent()->GetStaticMesh());
        Body->SetBoundsScale(1.5f);
        P.Shadow->GetStaticMeshComponent()->SetStaticMesh(Model.Shadow->GetStaticMeshComponent()->GetStaticMesh());
        P.Material=Body->CreateDynamicMaterialInstance(0);
        P.Load=SteppeProps::Attach(P.Body,Body,TEXT("Cargo"),nullptr,nullptr);
        P.Cart=SteppeProps::Attach(P.Body,Body,TEXT("Cart"),WorkProp(SteppeProps::Cart),nullptr);
        P.Cart->SetRelativeLocation(FVector(-113,0,0));
    }
}

FVector ASteppeController::RoofAt(int32 Plot) const
{
    if (PlanAt(Plot)==int32(SteppeCity::EBuilding::Watchtower))
        return SteppeCity::TowerRoof(Buildings[Plot],TowerCorner);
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
    if (State.SecondsLeft>0)
    {
        // A component would reuse its existing MID, which is shared by all
        // buildings of this scale. Only the current plot should show work.
        auto* Work=UMaterialInstanceDynamic::Create(Base->Parent,Component);
        Component->SetMaterial(0,Work);
        Work->SetVectorParameterValue(TEXT("Size"),FLinearColor::White*ModelScale(Plan));
        Work->SetVectorParameterValue(TEXT("PreviewTint"),FLinearColor(0,ModelScale(Plan),State.Level>0 ? 1.f : 0.f));
    }
    if (Plan==int32(EBuilding::Watchtower))
        SyncTowers(Buildings[Plot],State.Level,Component->GetMaterial(0));
    UpdateWorksite(Plot,Base);
}

// The save loader can restore paid work without submitting a new order.
// Geometry is shared. Only a new order needs to pass today's slot limit.
bool ASteppeController::InstallPlot(int32 Plot,int32 Plan,const FSteppeBuild& State)
{
    using namespace SteppeCity;
    if (!IsClear(Plot,Plan) || (Plan==int32(EBuilding::Watchtower) && InstanceCount(Plan))) return false;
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
        State.SecondsLeft=State.Duration=BuildSeconds(Plan,1);
        const auto Price=BuildCost(Plan,1);
        if (State.SecondsLeft)
        {
            State.JobId=FGuid::NewGuid();
            State.PaidCosts.Append(Price.Units,ResourceCount);
        }
        else State.Level=1; // An older settlement without its HQ can place the free starter row.
        if (!InstallPlot(Plot,Plan,State)) return false;
        Spend(Price);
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
    Workers.HideCarriers();
    if constexpr (!SteppeCity::WorkerBudget)
        for (auto& Resident:Workers.People)
        {
            Resident.Body->SetActorHiddenInGame(true);
            Resident.Shadow->SetActorHiddenInGame(true);
        }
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
    constexpr int32 Tower=int32(SteppeCity::EBuilding::Watchtower);
    if (Preview==Tower && Index!=Tower) SteppeCity::SyncTowers(Display,-1,nullptr);
    if (Source<0 || PlanAt(Source)!=Tower) TowerCorner=INDEX_NONE;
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
        if (Index==Tower) SteppeCity::SyncTowers(Display,0,GhostMaterial);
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
    if (bValid)
    {
        Display->SetActorLocation(Location(Tile,Preview));
        if (Preview==int32(EBuilding::Watchtower)) SyncTowers(Display,0,GhostMaterial);
    }
    // Hovering leaves the city clear. Only a selection gets a gold outline.
    const int32 Plot=Preview>=0 ? Tile : SelectedPlot;
    const int32 Plan=Preview>=0 ? Preview : PlanAt(Plot);
    const int32 Highlight=Plot<0 ? 0 : bValid ? Preview+1 : Preview>=0 ? -1 : -2;
    CityGround->SetVectorParameterValue(TEXT("Cursor"),
        FLinearColor(Plot%Columns,Plot/Columns,Highlight));
    CityGround->SetVectorParameterValue(TEXT("BuildState"),
        FLinearColor(bCatalog || Preview>=0,SelectedPlot+1,IsSettlement(Plan) ? 256*Catalog[Plan].Size+Catalog[Plan].ScalePercent : 0));
}

int32 ASteppeController::CityPick(FVector2D Pixel,bool bRoof,FVector2D* Hit,int32* Corner) const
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
    if (Corner) *Corner=INDEX_NONE;
    if (bRoof)
        for (const auto& Pair:Progress)
        {
            if (Layout[Pair.Key]!=int32(EBuilding::Watchtower)) continue;
            const int32 Index=TowerHit(Buildings[Pair.Key],Ray,GroundHit);
            if (Index<0) break;
            if (Corner) *Corner=Index;
            return Pair.Key;
        }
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
    const int32 Tile=CityPick(Pixel,Preview<0,nullptr,&TowerCorner);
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
    bool bOver=HUD.OverHUD(P);
    if (bPressed)
    {
        StartPointer(HUD,P);
        if (!bPressOnUI && Preview<0)
        {
            FVector2D Hit;
            PressedPlot=PlotAt(CityPick(P,true,&Hit,&PressedCorner));
            if (PressedPlot>=0 && PressedPlot==SelectedPlot)
                GrabOffset=Hit-SteppeCity::PlotCentre(SelectedPlot,PlanAt(SelectedPlot));
        }
    }
    if (bDrag)
    {
        PointerDistance=FVector2D::Distance(Press,P);
        if (!bMoved && PointerDistance>DragThreshold())
        {
            bMoved=true;
            const bool Held=GetWorld()->GetRealTimeSeconds()-PressedTime>=HoldSeconds;
            if (!bPressOnUI && Held && PressedPlot>=0 && PressedPlot==SelectedPlot && PressedCorner<0)
            {
                ShowPlan(PlanAt(SelectedPlot),SelectedPlot);
                bOver=HUD.OverHUD(P);
            }
            else if (!bPressOnUI && SelectedPlot>=0 && Preview<0)
            {
                ShowPlan(INDEX_NONE);
                bDrag=true;
            }
            else if (bPressOnUI && bUpgradeOpen) bUpgradeOpen=false;
            else if (bPressOnUI && !bCatalog && SelectedPlot>=0 && bBuildingInfo) bBuildingInfo=false;
            PressedPlot=PressedCorner=INDEX_NONE;
        }
        if (bMoved && !bPressOnUI && !MovingPlot())
        {
            bZoomToPoint=false;
            CityGoal+=FVector2D(Last.X-P.X,(P.Y-Last.Y)/FMath::Sin(FMath::DegreesToRadians(SteppeCity::Tilt)))*(CitySpan/Height);
        }
        Last=P;
        if (bReleased)
        {
            if (!bMoved) ReleasePointer(HUD,P);
            else if (MovingPlot() && !bOver) CityTap(P);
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
        auto* HUD=Cast<ASteppeHUD>(GetHUD());
        if (HUD && PointerInput.Valid)
            CityPointer(*HUD,PointerInput.Pixel,Height,PointerInput.Pressed,PointerInput.Released);
        if (!PointerInput.Down) bDrag=false;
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
    const FVector2D P=PointerInput.Pixel;
    if (HUD && PointerInput.Valid)
    {
        float Wheel=GetInputAnalogKeyState(EKeys::MouseWheelAxis);
        if (!Wheel) Wheel=WasInputKeyJustPressed(EKeys::MouseScrollUp)-WasInputKeyJustPressed(EKeys::MouseScrollDown);
        if (Wheel && bCatalog && P.X>=Width-SteppeCity::PanelWidth*Scale)
            Action(EMapAction::Category,(CityGroup+(Wheel<0?1:-1)+SteppeCity::Groups)%SteppeCity::Groups);
        else if (Wheel && !HUD->BlocksPan(P)) CityZoom(Wheel,P);
        CityPointer(*HUD,P,Height,PointerInput.Pressed,PointerInput.Released);
        if (!PointerInput.Down) bDrag=false;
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
