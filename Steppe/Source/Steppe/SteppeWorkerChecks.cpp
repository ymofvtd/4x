#include "SteppeGame.h"

#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Misc/ScopeExit.h"

bool ASteppeController::WorkerChecks()
{
    using namespace SteppeCity;
    // These checks only advance visual time on the isolated developed fixture.
    bool Good=true;
    auto Require=[&](bool OK,const TCHAR* What) {
        if (OK)
        {
            UE_LOG(LogTemp,Display,TEXT("Steppe check passed: %s"),What);
        }
        else
        {
            Good=false;
            UE_LOG(LogTemp,Error,TEXT("Steppe check failed: %s"),What);
        }
        return OK;
    };
    const int32 HQ=Layout.IndexOfByKey(int32(EBuilding::Headquarters));
    const int32 AcademyPlot=Layout.IndexOfByKey(int32(EBuilding::Academy));
    if (!Require(bChecking && bCity && HQ>=0 && AcademyPlot>=0 && ActivePlots().IsEmpty(),
        TEXT("delivery checks start in isolated completed city"))) return false;

    bool Thresholds=WorkerCountFor(0)==0;
    int32 PreviousCount=0;
    for (const auto& Entry:WorkerThresholds)
    {
        Thresholds&=WorkerCountFor(Entry.Minimum-1)==PreviousCount &&
            WorkerCountFor(Entry.Minimum)==Entry.Workers;
        PreviousCount=Entry.Workers;
    }
    Require(Thresholds && PreviousCount==22,TEXT("visual delivery scaling steps and free jobs"));
    FSupplyJob Example;
    Example.Cost=FCost{{50,30,15,5,0}};
    Example.Total=100;
    int32 Assigned[ResourceCount]{};
    for (int32 I=0; I<100; ++I)
    {
        const int32 R=Example.PickCargo();
        if (R>=0 && R<ResourceCount) ++Assigned[R];
    }
    bool Weighted=true;
    for (int32 R=0; R<ResourceCount; ++R) Weighted&=Assigned[R]==Example.Cost[R];
    Require(Weighted,TEXT("a single carrier rotates cargo in proportion to cost and skips absent goods"));

    const auto Paid=Wallet;
    const int64 OriginalRevision=Revision();
    const bool WasEnabled=Workers.Enabled;
    ON_SCOPE_EXIT
    {
        Workers.Enabled=WasEnabled;
        Workers.Simulate(INDEX_NONE,0);
        Workers.Tick(*this,1./30);
    };
    Workers.Enabled=true;
    Workers.Simulate(HQ,1);
    Workers.Tick(*this,1./30);
    Require(!Workers.ActiveDeliveries,TEXT("free starting HQ needs no deliveries"));
    Workers.Simulate(AcademyPlot,1);
    Workers.Tick(*this,1./30);
    Require(Workers.ActiveDeliveries==1,TEXT("starter academy asks for one delivery"));
    Workers.Simulate(HQ,21);
    Workers.Tick(*this,1./30);
    if (!Require(Workers.ActiveDeliveries==22 && Workers.ActiveDeliveries+Workers.Active<=WorkerBudget &&
        Workers.Supplies.Num()==1,TEXT("expensive HQ draws 22 carriers within the shared budget"))) return false;
    const auto& Job=Workers.Supplies[0];
    bool ValidRoutes=true;
    for (int32 R=0; R<ResourceCount; ++R)
    {
        ValidRoutes&=Job.Cost[R]==Catalog[Layout[HQ]].Cost(21)[R] && Job.Routes[R].Num()>0;
        for (const auto& Path:Job.Routes[R])
        {
            const int32 SourcePlan=PlanAt(Path.Source);
            ValidRoutes&=IsSettlement(SourcePlan) && int32(Catalog[SourcePlan].Output)==R &&
                LevelAt(Path.Source)>0 && !RemainingAt(Path.Source) && Path.Points.Num()>1;
            for (int32 K=1; K<Path.Points.Num(); ++K)
                for (int32 Step=0; Step<=8; ++Step)
                    ValidRoutes&=PlotAt(TileAt(FMath::Lerp(Path.Points[K-1],Path.Points[K],Step/8.)))<0;
        }
    }
    Require(ValidRoutes,TEXT("routes start at completed producers and avoid every occupied plot"));
    bool Clear=true, Cart=false, Unloaded=false, Returned=false, Repeated=false;
    int32 Seen=0;
    for (int32 Frame=0; Frame<540; ++Frame)
    {
        Workers.Tick(*this,1./30);
        for (int32 I=0; I<Workers.ActiveDeliveries; ++I)
        {
            const auto& P=Workers.Carriers[I];
            if (P.Body->IsHidden()) continue;
            Cart|=P.HasCart && P.Cart->IsVisible();
            Unloaded|=P.Unloading;
            Returned|=P.Returning && !P.Load->IsVisible();
            Repeated|=P.Trips>0;
            Seen|=1<<P.Resource;
            Clear&=PlotAt(TileAt(P.Position))<0 && P.Load->GetStaticMesh()==WorkProp(P.Resource) &&
                P.Load->IsVisible()!=P.Returning && Job.Cost[P.Resource]>0;
        }
    }
    Require(Clear && Seen==(1<<ResourceCount)-1 && Cart && Unloaded && Returned && Repeated,
        TEXT("all five cargo meshes, loaded carts, unloading, empty returns and repeat visits"));
    const int32 Pooled=Workers.Carriers.Num();
    Workers.Enabled=false;
    Workers.Dirty=true;
    Workers.Tick(*this,1./30);
    bool Hidden=!Workers.ActiveDeliveries;
    for (const auto& P:Workers.Carriers) Hidden&=P.Body->IsHidden() && P.Shadow->IsHidden();
    Require(Hidden,TEXT("turning off deliveries releases bodies and shadows"));
    Workers.Enabled=true;
    Workers.Dirty=true;
    Workers.Tick(*this,1./30);
    Require(Workers.ActiveDeliveries==22 && Workers.Carriers.Num()==Pooled,
        TEXT("delivery demand reuses actors from the same pool"));
    Workers.Simulate(INDEX_NONE,0);
    Workers.Tick(*this,1./30);
    Require(!Workers.ActiveDeliveries && Workers.Supplies.IsEmpty() && ActivePlots().IsEmpty() &&
        Wallet==Paid && Revision()==OriginalRevision,TEXT("stopping visual jobs leaves orders, revision and wallet intact"));
    return Good;
}
#endif
