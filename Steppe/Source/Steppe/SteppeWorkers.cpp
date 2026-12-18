#include "SteppeWorkers.h"
#include "SteppeGame.h"
#include "SteppeWatchtower.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
bool ClearStep(const ASteppeController& City,int32 From,int32 To)
{
    using namespace SteppeCity;
    if (!InCity(To) || City.PlotAt(To)>=0) return false;
    const int32 X=To%Columns-From%Columns, Y=To/Columns-From/Columns;
    if (FMath::Abs(X)>1 || FMath::Abs(Y)>1) return false;
    return !X || !Y || (City.PlotAt(From+X)<0 && City.PlotAt(From+Y*Columns)<0);
}

bool RouteClear(const ASteppeController& City,const FCityWorker& Person)
{
    int32 From=SteppeCity::TileAt(Person.Position);
    for (int32 I=Person.Route.Num()-1; I>=0; --I)
    {
        if (!ClearStep(City,From,Person.Route[I])) return false;
        From=Person.Route[I];
    }
    return true;
}

// A flood from a resident gives routes to every reachable side of every job.
// Diagonal steps require BOTH adjacent squares clear, even at a single shared corner.
struct FFootpaths
{
    int32 Previous[SteppeCity::Capacity];
    int32 Steps[SteppeCity::Capacity];

    void Trace(const ASteppeController& City,int32 Start)
    {
        using namespace SteppeCity;
        FMemory::Memset(Previous,0xff,sizeof(Previous));
        int32 Queue[Capacity], End=0;
        Queue[End++]=Previous[Start]=Start;
        Steps[Start]=0;
        for (int32 I=0; I<End; ++I)
        {
            const int32 Here=Queue[I];
            constexpr int32 Directions[][2]={{1,0},{0,1},{-1,0},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
            for (const auto& [X,Y]:Directions)
            {
                const int32 Next=Here+X+Y*Columns;
                if (!InCity(Next) || Previous[Next]>=0 || !ClearStep(City,Here,Next)) continue;
                Previous[Next]=Here;
                Steps[Next]=Steps[Here]+1;
                Queue[End++]=Next;
            }
        }
    }

    void RouteTo(FCityWorker& Person,int32 Goal) const
    {
        using namespace SteppeCity;
        Person.Route.Reset();
        int32 Tile=Goal;
        while (Tile!=Previous[Tile])
        {
            Person.Route.Add(Tile);
            Tile=Previous[Tile];
        }
        // Return to the tile centre for a change of direction, without
        // backtracking when the new destination shares the current step.
        const FVector2D Offset=Person.Position-TileCentre(Tile);
        if (Person.Route.IsEmpty() || (!Offset.IsNearlyZero() &&
            !(TileCentre(Person.Route.Last())-TileCentre(Tile)).GetSafeNormal().Equals(Offset.GetSafeNormal(),.001)))
            Person.Route.Add(Tile);
    }
};

int32 NearestGround(const ASteppeController& City,FVector2D Point)
{
    using namespace SteppeCity;
    int32 Best=INDEX_NONE;
    double Score=DBL_MAX;
    for (int32 Id=0; Id<Capacity; ++Id)
    {
        if (City.PlotAt(Id)>=0) continue;
        const double D=FVector2D::DistSquared(Point,TileCentre(Id));
        if (D<Score) { Best=Id; Score=D; }
    }
    return Best;
}
}

void FCityWorkers::Wander(const ASteppeController& City,FCityWorker& Person)
{
    using namespace SteppeCity;
    FFootpaths Paths;
    Paths.Trace(City,TileAt(Person.Position));
    // Overlapping neighbourhoods keep people spread even in an empty starter city.
    const FVector2D Target=Person.Home+FVector2D(Random.FRandRange(-9,9),Random.FRandRange(-9,9));
    double Score=DBL_MAX;
    int32 Best=INDEX_NONE;
    for (int32 Id=0; Id<Capacity; ++Id)
    {
        if (Paths.Previous[Id]<0 || !Paths.Steps[Id]) continue;
        const double D=FVector2D::DistSquared(Target,TileCentre(Id));
        if (D<Score) { Score=D; Best=Id; }
    }
    if (Best>=0) Paths.RouteTo(Person,Best);
    else Person.Pause=2;
}

void FCityWorkers::Dispatch(const ASteppeController& City)
{
    using namespace SteppeCity;
    auto Jobs=City.ActivePlots();
    if (PreviewPlot>=0) Jobs.Add(PreviewPlot);
    TArray<FFootpaths> Paths;
    if (Jobs.Num()) Paths.SetNumUninitialized(Active);
    TArray<int32> PreviousSites;
    for (int32 I=0; I<Active; ++I)
    {
        auto& Person=People[I];
        PreviousSites.Add(Person.Site);
        // A new footprint may cover a walker or cut across their current route.
        if (City.PlotAt(TileAt(Person.Position))>=0)
        {
            const int32 Ground=NearestGround(City,Person.Position);
            if (Ground<0) return;
            Person.Position=TileCentre(Ground);
            Person.Route.Reset();
        }
        if (Person.Site>=0 || (Dirty && !RouteClear(City,Person))) Person.Route.Reset();
        Person.Site=INDEX_NONE;
        if (Jobs.Num()) Paths[I].Trace(City,TileAt(Person.Position));
    }
    TSet<int32> Reserved;
    // Give each site a first worker before filling second places.
    // Keep at least one resident roaming, even in the smallest settlement.
    for (int32 Pass=0; Pass<2; ++Pass)
        for (int32 Plot:Jobs)
        {
            if (Reserved.Num()>=Active-FMath::Max(1,Active/5)) break;
            const int32 Plan=Plot==PreviewPlot ? PreviewPlan : City.PlanAt(Plot);
            FVector2D CentrePoint=Plot==TowerPlot ? TowerCentre(0) : PlotCentre(Plot,Plan);
            const int32 Side=Catalog[Plan].Size;
            const int32 Corner=Plot-(Side/2)*(Columns+1);
            int32 Best=INDEX_NONE, Station=INDEX_NONE;
            double BestCost=DBL_MAX;
            FVector2D Facing;
            const int32 First=People.IndexOfByPredicate([&](const auto& P){ return P.Site==Plot; });
            auto Consider=[&](int32 Id) {
                if (!InCity(Id) || City.PlotAt(Id)>=0 || Reserved.Contains(Id)) return;
                const FVector2D Delta=TileCentre(Id)-CentrePoint;
                if (Plot!=TowerPlot && FMath::Abs(Delta.X)>(Side+1)*TileSize*.5+.01) return; // Row wrap.
                // Leave the front centre clear for the timer. Favour the two
                // near corners, so the swing is legible beside the scaffolding.
                double Cost=FMath::Max(0.,Delta.Y)*.74;
                if (Delta.Y<0 && FMath::Abs(Delta.X)<TileSize) Cost+=5;
                if (Delta.Y<-Side*TileSize*.5) Cost+=1.5;
                if (First>=0 && (People[First].Facing.X*Delta.X<0)) Cost+=3;
                // With a short timer, prefer a closer approach over a better view.
                const bool Rush=City.RemainingAt(Plot)<=4;
                if (Rush) Cost*=.45;
                for (int32 I=0; I<Active; ++I)
                {
                    const auto& Person=People[I];
                    if (Person.Site>=0 || Paths[I].Previous[Id]<0) continue;
                    double Score=Cost+Paths[I].Steps[Id]+.21*FVector2D::Distance(Person.Position,TileCentre(Id));
                    if (First>=0 && (I%2)==(First%2)) Score+=Rush ? .6 : 1.8; // Mix tools where possible.
                    if (PreviousSites[I]==Plot && Person.Station==Id) Score-=6;
                    if (Score<BestCost)
                    {
                        BestCost=Score; Best=I; Station=Id;
                        Facing=-Delta.GetSafeNormal();
                    }
                }
            };
            if (Plot==TowerPlot)
            {
                for (int32 I=0; I<TowerCount; ++I)
                {
                    CentrePoint=TowerCentre(I);
                    const int32 X=I&1 ? Columns-1 : 0, Y=I&2 ? Rows-1 : 0;
                    Consider(Y*Columns+X);
                    Consider(Y*Columns+(X ? X-1 : 1));
                    Consider((Y ? Y-1 : 1)*Columns+X);
                }
            }
            else for (int32 K=0; K<Side; ++K)
            {
                Consider(Corner+K-Columns);
                Consider(Corner+K+Columns*Side);
                Consider(Corner+K*Columns-1);
                Consider(Corner+K*Columns+Side);
            }
            if (Best<0) continue; // A completely enclosed site still has its scaffold carpenter.
            auto& Person=People[Best];
            Reserved.Add(Station);
            Person.Site=Plot;
            Person.Station=Station;
            Person.Facing=Facing;
            Person.Pause=0;
            Paths[Best].RouteTo(Person,Station);
        }
    for (int32 I=0; I<Active; ++I)
        if (People[I].Site!=PreviousSites[I]) People[I].Beat=-1;
    Dirty=false;
}

void FCityWorkers::Tick(ASteppeController& City,double Dt)
{
    using namespace SteppeCity;
    const int32 Residents=FMath::Min3(People.Num(),Population(City.HQLevel()),WorkerBudget);
    if (Residents!=Active)
    {
        Active=Residents;
        for (int32 I=0; I<People.Num(); ++I)
        {
            auto& P=People[I];
            P.Body->SetActorHiddenInGame(!City.bCity || I>=Active);
            P.Shadow->SetActorHiddenInGame(!City.bCity || I>=Active);
            if (I>=Active)
            {
                P.Site=P.Station=INDEX_NONE;
                P.Route.Reset();
                P.Beat=-1;
            }
        }
        Dirty=true;
    }
    // Only real changes invalidate the cached supply routes. Moving a ghost
    // does not restart deliveries, or reserve any of their resource budget.
    if (Dirty) PlanSupplies(City);
    TickDeliveries(City,Dt);
    // Starter builds can last just a few seconds. Approach a valid preview while
    // the player chooses a spot, but only unpack tools for a paid, live timer.
    int32 Plot=INDEX_NONE, Plan=INDEX_NONE;
    if (City.Preview>=0 && !City.MovingPlot() && City.CanPlace(City.HoverTile))
    {
        Plot=City.HoverTile;
        Plan=City.Preview;
    }
    else if (City.bUpgradeOpen && !City.UpgradeBlock(City.SelectedPlot))
    {
        Plot=City.SelectedPlot;
        Plan=City.PlanAt(Plot);
    }
    if (Dirty || PreviewPlot!=Plot || PreviewPlan!=Plan)
    {
        PreviewPlot=Plot;
        PreviewPlan=Plan;
        Dispatch(City);
    }
    for (int32 I=0; I<Active; ++I)
    {
        auto& P=People[I];
        if (!P.Material) continue;
        const bool Assigned=P.Site>=0;
        if (!Assigned && P.Route.IsEmpty() && (P.Pause-=Dt)<=0) Wander(City,P);
        const int64 Seconds=Assigned ? City.RemainingAt(P.Site) : 0;
        const double Speed=!Assigned ? 1.18+.11*(I%5) : Seconds>0 && Seconds<=4 ? 4.6 : 2.4;
        double Budget=Speed*Dt;
        FVector2D Direction=FVector2D::ZeroVector;
        while (Budget>0 && !P.Route.IsEmpty())
        {
            const FVector2D Delta=TileCentre(P.Route.Last())-P.Position;
            const double Distance=Delta.Size();
            if (Distance>1.e-5) Direction=Delta/Distance;
            if (Distance>Budget)
            {
                P.Position+=Direction*Budget;
                Budget=0;
            }
            else
            {
                P.Position=TileCentre(P.Route.Pop(EAllowShrinking::No));
                Budget-=Distance;
                if (P.Route.IsEmpty() && !Assigned) P.Pause=Random.FRandRange(.35f,2.4f);
            }
        }
        const bool Arrived=Assigned && P.Route.IsEmpty();
        if (Arrived) Direction=P.Facing;
        bool Aligned=false;
        if (!Direction.IsNearlyZero())
        {
            const double Aim=FMath::RadiansToDegrees(FMath::Atan2(Direction.X,Direction.Y));
            P.Yaw=FMath::FixedTurn(P.Yaw,Aim,Dt*(Arrived ? 1050. : 625.));
            Aligned=FMath::Abs(FMath::FindDeltaAngleDegrees(P.Yaw,Aim))<2;
        }
        P.Walk=FMath::FInterpConstantTo(P.Walk,P.Route.IsEmpty()?0.:1.,Dt,9.);
        P.Phase=FMath::Fmod(P.Phase+(Speed*Dt-Budget)*(Speed>3 ? 3.2 : 5.5),UE_TWO_PI);
        const bool MovingSite=City.MovingPlot() && P.Site==City.SelectedPlot;
        const bool Working=Arrived && Aligned && Seconds>0 && P.Walk<.15 && !MovingSite;
        P.Beat=Working ? FMath::Frac(FMath::Max(0.,P.Beat)+Dt*(1.02+.07*(I%4))) : -1;
        P.Material->SetVectorParameterValue(TEXT("Pose"),FLinearColor(P.Phase,P.Walk,P.Beat));
        const FVector Point=Origin+FVector(P.Position.Y,P.Position.X,0)*100;
        P.Body->SetActorLocationAndRotation(Point,FRotator(0,P.Yaw,0));
        P.Shadow->SetActorLocation(Point);
    }
}
