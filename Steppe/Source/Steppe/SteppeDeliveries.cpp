#include "SteppeGame.h"
#include "SteppeWorkProps.h"
#include "SteppeWatchtower.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
#include "DrawDebugHelpers.h"
#endif

namespace
{
using SteppeCity::Columns;
using SteppeCity::Rows;
using SteppeCity::TileSize;
using SteppeCity::Catalog;
using SteppeCity::EBuilding;

// Extend the playable grid by the one flagstone lane baked in Sites/city.py.
// The walk rounds the four corners. Its centre is 1.28 m beyond the lawn.
struct FSupplyPaths
{
    static constexpr int32 Width=Columns+2, Height=Rows+2, Size=Width*Height;
    static constexpr int32 InvalidCost=MAX_int32;
    int32 Next[Size], Distance[Size];
    bool Open[Size];

    static int32 Cell(int32 X,int32 Y) { return (Y+1)*Width+X+1; }
    static bool Road(int32 Id)
    {
        return Id%Width==0 || Id%Width==Width-1 || Id<Width || Id>=Size-Width;
    }

    static FVector2D Point(int32 Id)
    {
        const int32 X=Id%Width-1,Y=Id/Width-1;
        const bool OutX=X<0 || X>=Columns, OutY=Y<0 || Y>=Rows;
        const double Offset=OutX && OutY ? 1.28/UE_SQRT_2 : 1.28;
        return {OutX ? (X<0 ? -1 : 1)*(Columns*.5*TileSize+Offset) : (X+.5-Columns*.5)*TileSize,
                OutY ? (Y<0 ? -1 : 1)*(Rows*.5*TileSize+Offset) : (Y+.5-Rows*.5)*TileSize};
    }

    template<class FVisit>
    void Around(const ASteppeController& City,int32 Plot,FVisit Visit) const
    {
        if (Plot==SteppeCity::TowerPlot)
        {
            for (int32 X:{-1,Columns})
                for (int32 Y:{-1,Rows}) Visit(Cell(X,Y));
            return;
        }
        const int32 Side=Catalog[City.PlanAt(Plot)].Size;
        const int32 X=Plot%Columns-Side/2, Y=Plot/Columns-Side/2;
        for (int32 I=0; I<Side; ++I)
            for (int32 Id:{Cell(X+I,Y-1),Cell(X+I,Y+Side),Cell(X-1,Y+I),Cell(X+Side,Y+I)})
                if (Open[Id]) Visit(Id);
    }

    // One reverse Dijkstra flood per construction site, shared by every
    // resource and every carrier for as long as the layout stays unchanged.
    void Trace(const ASteppeController& City,int32 Site)
    {
        struct FNode
        {
            int32 Id,Cost;
            bool operator<(const FNode& Other) const { return Cost<Other.Cost; }
        };
        TArray<FNode> Frontier;
        for (int32 Id=0; Id<Size; ++Id)
        {
            Open[Id]=Road(Id) || City.PlotAt((Id/Width-1)*Columns+Id%Width-1)<0;
            Distance[Id]=InvalidCost;
        }
        Around(City,Site,[&](int32 Id) {
            Next[Id]=Id;
            Distance[Id]=0;
            Frontier.HeapPush(FNode{Id,0});
        });
        while (!Frontier.IsEmpty())
        {
            FNode Current;
            Frontier.HeapPop(Current,EAllowShrinking::No);
            const int32 At=Current.Id;
            if (Current.Cost!=Distance[At]) continue;
            for (int32 Y=-1; Y<=1; ++Y)
            for (int32 X=-1; X<=1; ++X)
            {
                const int32 To=At+X+Y*Width;
                if (!X && !Y) continue;
                if (To<0 || To>=Size || !Open[To] || FMath::Abs(At%Width-To%Width)>1) continue;
                if (X && Y && (!Open[At+X] || !Open[At+Y*Width])) continue;
                const int32 Step=Road(At) && Road(To) ? 8 : X && Y ? 14 : 10;
                const int32 Cost=Current.Cost+Step;
                if (Distance[To]<=Cost) continue;
                Next[To]=At;
                Distance[To]=Cost;
                Frontier.HeapPush(FNode{To,Cost});
            }
        }
    }

    void Connect(const ASteppeController& City,const TArray<int32>& Sources,int32 Resource,FSupplyJob& Job) const
    {
        // Prefer completed producers, then a reachable warehouse or HQ.
        // A missing/blocked source falls back to supply at the city gates.
        struct FOrigin { int32 Id,Plot,Rank; };
        TArray<FOrigin> Starts;
        int32 Preferred=4;
        auto Add=[&](int32 Id,int32 Plot,int32 Rank) {
            if (Rank>Preferred || Distance[Id]==InvalidCost || Distance[Id]==0) return;
            if (Rank<Preferred) { Preferred=Rank; Starts.Reset(); }
            Starts.Add({Id,Plot,Distance[Id]});
        };
        for (int32 Plot:Sources)
        {
            if (Plot==Job.Plot) continue;
            const int32 Plan=City.PlanAt(Plot);
            const int32 Rank=int32(Catalog[Plan].Output)==Resource ? 0 :
                Plan==int32(EBuilding::Warehouse) ? 1 : Plan==int32(EBuilding::Headquarters) ? 2 : 4;
            if (Rank<4 && Rank<=Preferred)
                Around(City,Plot,[&](int32 Id) { Add(Id,Plot,Rank); });
        }
        if (Starts.IsEmpty())
            for (int32 Y:{-1,Rows})
                for (int32 X:{Columns/2-1,Columns/2}) Add(Cell(X,Y),INDEX_NONE,3);
        // A disconnected but walkable courtyard can still use a local depot.
        if (Starts.IsEmpty())
        {
            int32 Best=INDEX_NONE;
            double Score=DBL_MAX;
            for (int32 Id=0; Id<Size; ++Id)
                if (Distance[Id]>0 && Distance[Id]<InvalidCost && Point(Id).SizeSquared()<Score)
                {
                    Best=Id;
                    Score=Point(Id).SizeSquared();
                }
            if (Best>=0) Add(Best,INDEX_NONE,3);
        }
        Starts.Sort([](const auto& A,const auto& B){return A.Rank<B.Rank;});
        auto& Options=Job.Routes[Resource];
        for (const auto& Start:Starts)
        {
            if (Options.Num()>=4 || Start.Rank>Starts[0].Rank+38) break;
            auto& Path=Options.AddDefaulted_GetRef();
            Path.Source=Start.Plot;
            for (int32 Id=Start.Id;; Id=Next[Id])
            {
                Path.Points.Add(Point(Id));
                if (Next[Id]==Id) break;
            }
        }
    }
};

FVector DeliveryPoint(FVector2D P)
{
    return SteppeCity::Origin+FVector(P.Y,P.X,0)*100.;
}

FVector2D LanePoint(const TArray<FVector2D>& Path,int32 K,bool Returning,FVector2D Offset)
{
    // Each side of the route follows its own lane, also through bends. Leave
    // clearance for half a cart within the 1.6 m tile or the flagstone walk.
    const auto Along=(Path[FMath::Min(K+1,Path.Num()-1)]-Path[FMath::Max(0,K-1)]).GetSafeNormal();
    return Path[K]+Offset+FVector2D(Along.Y,-Along.X)*(Returning ? -.315 : .315);
}

double TrafficGap(const TArray<FDeliveryWorker>& Pool,int32 Active,int32 Index,FVector2D Heading)
{
    const auto& Walker=Pool[Index];
    double Gap=DBL_MAX;
    for (int32 Other=0; Other<Active; ++Other)
    {
        if (Other==Index) continue;
        const auto& Ahead=Pool[Other];
        const FVector2D Delta=Ahead.Position-Walker.Position;
        if (Delta.SizeSquared()>4. || Ahead.Body->IsHidden()) continue;
        if (Walker.Body->IsHidden() && Delta.SizeSquared()<.45) return 0.;
        const double Distance=Delta|Heading;
        if (Distance<=.01 || FMath::Abs(Heading^Delta)>.5) continue;
        // Follow a slower carrier (including room for a trailing cart).
        // Oncoming traffic passes on the other side without waiting.
        const double Angle=FMath::DegreesToRadians(Ahead.Yaw);
        const double Alignment=Heading|FVector2D(FMath::Sin(Angle),FMath::Cos(Angle));
        if (Alignment<.56 && !Ahead.Unloading) continue;
        Gap=FMath::Min(Gap,Distance-(Ahead.HasCart ? 1.57 : .83));
    }
    return FMath::Max(0.,Gap);
}
}

int32 FSupplyJob::PickCargo()
{
    int32 Best=INDEX_NONE;
    for (int32 R=0; R<SteppeCity::ResourceCount; ++R)
    {
        if (Cost[R]<=0) continue;
        Credit.Units[R]+=Cost[R];
        if (Best<0 || Credit[R]>Credit[Best]) Best=R;
    }
    if (Best>=0) Credit.Units[Best]-=Total;
    return Best;
}

void FCityWorkers::HideCarriers()
{
    for (auto& P:Carriers)
    {
        P.Body->SetActorHiddenInGame(true);
        P.Shadow->SetActorHiddenInGame(true);
    }
    ActiveDeliveries=0;
    Dirty=true;
}

void FCityWorkers::Reset()
{
    HideCarriers();
    Supplies.Reset();
    Stages.Reset();
    Completions.Reset();
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    TestPlot=INDEX_NONE;
    TestLevel=0;
#endif
}

#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
void FCityWorkers::Simulate(int32 Plot,int32 Level)
{
    TestPlot=Plot;
    TestLevel=Level;
    Dirty=true;
}
#endif

void FCityWorkers::PlanSupplies(ASteppeController& City)
{
    using namespace SteppeCity;
    HideCarriers();
    Supplies.Reset();
    Stages.Reset();
    auto Sites=City.ActivePlots();
    for (int32 Plot:Sites) Stages.Add(Plot,INDEX_NONE);
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (!Enabled) return;
    if (TestLevel>0)
    {
        if (City.Progress.Contains(TestPlot)) Sites.AddUnique(TestPlot);
        else { TestPlot=INDEX_NONE; TestLevel=0; }
    }
#endif
    if (Sites.IsEmpty() || WorkerBudget<=Active) return;
    TArray<int32> Sources;
    for (const auto& Pair:City.Progress)
        if (Pair.Value.Level>0 && !Pair.Value.SecondsLeft) Sources.Add(Pair.Key);
    Sources.Sort();
    for (int32 Plot:Sites)
    {
        FSupplyJob Job;
        Job.Plot=Plot;
        const int32 Plan=City.PlanAt(Plot);
        Job.TargetLevel=City.LevelAt(Plot)+1;
        Job.Cost=City.Progress.FindChecked(Plot).DeliveryCost(Plan);
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        if (Plot==TestPlot && TestLevel>0)
        {
            Job.TargetLevel=FMath::Clamp(TestLevel,1,Catalog[Plan].MaxLevel);
            Job.Cost=Catalog[Plan].Cost(Job.TargetLevel);
        }
#endif
        for (int64 Quantity:Job.Cost.Units) Job.Total+=Quantity;
        Job.Requested=WorkerCountFor(Job.Total);
        if (Job.Requested<=0) continue;
        FSupplyPaths Paths;
        Paths.Trace(City,Plot);
        bool Reachable=true;
        for (int32 R=0; R<ResourceCount; ++R)
        {
            if (Job.Cost[R]<=0) continue;
            Paths.Connect(City,Sources,R,Job);
            Reachable&=!Job.Routes[R].IsEmpty();
        }
        // No valid station: keep the scaffold crew. Never breach a footprint.
        if (Reachable) Supplies.Add(MoveTemp(Job));
    }
    // First arrivals for every job before extra hands on the busiest. Reserve
    // the resident population against the shared visual budget as well.
    for (int32 Pass=0; ActiveDeliveries+Active<WorkerBudget; ++Pass)
    {
        const int32 Before=ActiveDeliveries;
        for (int32 J=0; J<Supplies.Num() && ActiveDeliveries+Active<WorkerBudget; ++J)
        {
            const auto& Job=Supplies[J];
            if (Pass>=Job.Requested) continue;
            City.GrowDeliveryPool(ActiveDeliveries+1);
            auto& P=Carriers[ActiveDeliveries];
            P.Job=J;
            P.Trips=0;
            P.HasCart=Job.Requested>=6 && Pass%6==3;
            P.Delay=.42*Pass;
            P.Accumulated=0;
            P.Phase=Pass*1.81;
            LoadCargo(City,ActiveDeliveries++);
        }
        if (Before==ActiveDeliveries) break;
    }
}

void FCityWorkers::LoadCargo(ASteppeController& City,int32 Index)
{
    auto& P=Carriers[Index];
    auto& Job=Supplies[P.Job];
    P.Resource=Job.PickCargo();
    const auto& Options=Job.Routes[P.Resource];
    P.Route=(Index+P.Trips)%Options.Num();
    const auto& Path=Options[P.Route].Points;
    P.Lane=FVector2D(.031*(((Index+1)%3)-1),.033*((Index/3)%3-1));
    P.Position=LanePoint(Path,0,false,P.Lane);
    P.Next=1;
    P.Returning=P.Unloading=false;
    const FVector2D D=Path[1]-Path[0];
    P.Yaw=FMath::RadiansToDegrees(FMath::Atan2(D.X,D.Y));
    P.Load->SetStaticMesh(City.WorkProp(P.Resource));
    P.Load->SetVisibility(true);
    P.Cart->SetVisibility(P.HasCart);
    P.Load->SetRelativeScale3D(FVector(P.HasCart ? 1.07 : .94));
    P.Load->SetRelativeRotation(FRotator(0,P.HasCart ? 90. : 0.,0));
    P.Body->SetActorHiddenInGame(true);
    P.Shadow->SetActorHiddenInGame(true);
}

void FCityWorkers::TickDeliveries(ASteppeController& City,double Dt)
{
    using namespace SteppeCity;
    for (auto& Stage:Stages)
    {
        const int64 Remaining=City.RemainingAt(Stage.Key);
        if (!Remaining) continue;
        const double Progress=1.-double(Remaining)/FMath::Max<int64>(1,City.DurationAt(Stage.Key));
        const int32 Step=FMath::Clamp(int32(Progress*4),0,3);
        if (Step==Stage.Value) continue;
        City.UpdateWorkStage(Stage.Key,Step);
        Stage.Value=Step;
    }
    const double Now=City.GetWorld()->GetTimeSeconds();
    for (int32 I=Completions.Num()-1; I>=0; --I)
    {
        const auto& Effect=Completions[I];
        const double Age=Now-Effect.Started;
        const double T=FMath::Clamp(Age/Effect.Duration(),0.,1.);
        auto* Glints=Effect.Glints.Get();
        if (!Glints || T>=1.)
        {
            for (auto* Part:{Glints,Effect.Ring.Get(),Effect.Echo.Get()})
                if (Part) Part->DestroyComponent();
            Completions.RemoveAtSwap(I,EAllowShrinking::No);
            continue;
        }
        const double Arc=1.-FMath::Square(1.-T);
        const double Spread=1.+(Effect.Headquarters ? .64 : .38)*Arc;
        Glints->SetRelativeLocation(FVector(0.,0.,(Effect.Headquarters ? 790. : 550.)*Arc));
        Glints->SetRelativeScale3D(FVector(Spread,Spread,1.-.98*FMath::SmoothStep(.35,1.,T)));
        Glints->SetRelativeRotation(FRotator(0,Arc*29.,0));

        auto Pulse=[&](UStaticMeshComponent* Part,double Delay,double Length,double Extent) {
            if (!Part) return;
            const double U=(Age-Delay)/Length;
            Part->SetVisibility(U>=0. && U<1.);
            if (U<0. || U>=1.) return;
            const double Ease=1.-FMath::Square(1.-U);
            const double Radius=FMath::Lerp(.65,Extent,Ease);
            Part->SetRelativeScale3D(FVector(Radius,Radius,1.));
            Part->SetRelativeLocation(FVector(0.,0.,-35.*FMath::SmoothStep(.66,1.,U)));
        };
        Pulse(Effect.Ring.Get(),0.,Effect.Headquarters ? 1.35 : .85,Effect.Headquarters ? 1.8 : 1.46);
        Pulse(Effect.Echo.Get(),.34,1.62,2.18);
    }
    for (int32 I=0; I<ActiveDeliveries; ++I)
    {
        auto& P=Carriers[I];
        const auto& Job=Supplies[P.Job];
        const auto& Path=Job.Routes[P.Resource][P.Route].Points;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        const FColor Color(0xff000000|Resources[P.Resource].SurveyColor);
        if (DebugPaths)
            for (int32 K=1; K<Path.Num(); ++K)
                DrawDebugLine(City.GetWorld(),DeliveryPoint(Path[K-1])+FVector(0,0,20),
                    DeliveryPoint(Path[K])+FVector(0,0,20),Color,false,-1,0,5.f);
#endif
        const bool Moving=City.MovingPlot() && City.SelectedPlot==Job.Plot;
        P.Delay=FMath::Max(0.,P.Delay-Dt);
        if (Moving || P.Delay>0)
        {
            if (!P.Body->IsHidden())
            {
                P.Body->SetActorHiddenInGame(true);
                P.Shadow->SetActorHiddenInGame(true);
            }
            continue;
        }

        // At the distant view update transforms and pose uniforms at 20 Hz.
        // Outside the frustum advance in 250 ms steps. No gameplay uses Dt.
        P.Accumulated+=Dt;
        const FVector2D DeltaView=(P.Position-City.CityFocus).GetAbs();
        const bool Outside=DeltaView.X>City.CitySpan*City.Aspect*.7+5 ||
            DeltaView.Y>City.CitySpan*1.1+5;
        const double Interval=Outside ? .25 : City.CitySpan>48 ? .05 : 0.;
        if (!P.Body->IsHidden() && P.Accumulated<Interval) continue;
        const double Elapsed=P.Accumulated;
        P.Accumulated=0;
        const double Speed=(P.HasCart ? 1.9 : 2.25+.09*(I%4));
        if (P.Unloading)
        {
            P.Phase+=Elapsed;
            if (P.Phase>=.82)
            {
                P.Unloading=false;
                P.Returning=true;
                P.Next=Path.Num()-2;
                P.Load->SetVisibility(false);
                P.Phase=0;
            }
        }
        bool Paused=false;
        if (!P.Unloading)
        {
            double Remaining=Speed*Elapsed;
            while (Remaining>0.)
            {
                const FVector2D To=LanePoint(Path,P.Next,P.Returning,P.Lane)-P.Position;
                if (!Outside)
                {
                    Remaining=FMath::Min(Remaining,TrafficGap(Carriers,ActiveDeliveries,I,To.GetSafeNormal()));
                    if (Remaining<=0.) { Paused=true; break; }
                }
                const double Aim=FMath::RadiansToDegrees(FMath::Atan2(To.X,To.Y));
                P.Yaw=FMath::FixedTurn(P.Yaw,Aim,Elapsed*640.);
                const double Distance=To.Size();
                const double Step=FMath::Min(Distance,Remaining);
                if (Distance>1.e-5) P.Position+=To*(Step/Distance);
                P.Phase=FMath::Fmod(P.Phase+Step*5.,UE_TWO_PI);
                Remaining-=Step;
                if (Step<Distance) break;
                P.Next+=P.Returning ? -1 : 1;
                if (P.Next==Path.Num())
                {
                    P.Unloading=true;
                    P.Phase=0;
                    if (!P.HasCart)
                    {
                        const FVector2D Site=Job.Plot==TowerPlot ?
                            TowerCentre((P.Position.X>0 ? 1 : 0)+(P.Position.Y>0 ? 2 : 0)) :
                            PlotCentre(Job.Plot,City.PlanAt(Job.Plot));
                        const auto Facing=Site-P.Position;
                        P.Yaw=FMath::RadiansToDegrees(FMath::Atan2(Facing.X,Facing.Y));
                    }
                    break;
                }
                if (P.Next<0) break;
            }
            if (P.Next<0)
            {
                ++P.Trips;
                P.Delay=.74+.12*(I%4);
                LoadCargo(City,I);
                continue;
            }
        }
        if (Paused && P.Body->IsHidden()) continue;
        const FVector At=DeliveryPoint(P.Position);
        P.Body->SetActorLocationAndRotation(At,FRotator(0,P.Yaw,0));
        P.Shadow->SetActorLocation(At);
        if (P.Body->IsHidden())
        {
            P.Body->SetActorHiddenInGame(!City.bCity);
            P.Shadow->SetActorHiddenInGame(!City.bCity);
        }
        const double Phase=P.Unloading ? 0. : P.Phase;
        if (P.Material)
            P.Material->SetVectorParameterValue(TEXT("Pose"),FLinearColor(Phase,P.Unloading || Paused ? 0.f : 1.f,-1));
        if (!P.Returning)
        {
            // The load rides high on the back. Lift it clear of the shoulder,
            // lower it toward the stack, and walk the same safe route home empty.
            const double T=P.Unloading ? FMath::SmoothStep(0.,.82,P.Phase) : 0.;
            const double Bob=.054*FMath::Square(FMath::Cos(Phase));
            const double FromX=P.HasCart ? -1.13 : -.417;
            const double FromZ=P.HasCart ? .488 : .788+Bob;
            P.Load->SetRelativeLocation(FVector(FMath::Lerp(FromX,P.HasCart ? -.83 : .68,T),P.HasCart ? .66*T : 0.,
                FromZ*(1.-T)+4.*T*(1.-T)*(P.HasCart ? .165 : 1.26))*100.);
        }
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        if (DebugCargo)
            DrawDebugString(City.GetWorld(),At+FVector(0,0,201),P.Returning ? TEXT("Empty") :
                Resources[P.Resource].Name,nullptr,Color,0,true);
#endif
    }
}

