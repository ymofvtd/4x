#pragma once

#include "CoreMinimal.h"
#include "SteppeResources.h"

class ASteppeController;
class AStaticMeshActor;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// Cosmetic only. CityActors owns both meshes and each worker mesh owns its pose material.
struct FCityWorker
{
    AStaticMeshActor* Body;
    AStaticMeshActor* Shadow;
    UMaterialInstanceDynamic* Material;
    FVector2D Position, Home, Facing;
    TArray<int32> Route; // Reverse order, next step at the end.
    int32 Site=INDEX_NONE, Station=INDEX_NONE;
    double Pause=0, Yaw=0, Phase=0, Walk=0, Beat=-1;
};

// A channel is shared by the whole job, including the smooth weighted
// round-robin credit. A single walker can therefore serve every paid resource.
struct FSupplyRoute
{
    TArray<FVector2D> Points;
    int32 Source=INDEX_NONE;
};

struct FSupplyJob
{
    int32 Plot=INDEX_NONE, TargetLevel=0, Requested=0;
    int64 Total=0;
    SteppeCity::FCost Cost, Credit;
    TArray<FSupplyRoute> Routes[SteppeCity::ResourceCount];
    int32 PickCargo();
};

struct FDeliveryWorker
{
    AStaticMeshActor *Body=nullptr, *Shadow=nullptr;
    UMaterialInstanceDynamic* Material=nullptr;
    UStaticMeshComponent *Load=nullptr, *Cart=nullptr;
    int32 Job=INDEX_NONE, Resource=INDEX_NONE, Route=0, Next=0, Trips=0;
    FVector2D Position, Lane;
    double Yaw=0, Phase=0, Delay=0, Accumulated=0;
    bool Returning=false, Unloading=false, HasCart=false;
};

struct FCityCompletion
{
    TWeakObjectPtr<UStaticMeshComponent> Glints, Ring, Echo;
    double Started=0;
    int32 Design=INDEX_NONE, Level=0;
    bool Headquarters=false;
    double Duration() const { return Headquarters ? 2.5 : Level>1 ? 1.65 : 1.1; }
};

struct FCityWorkers
{
    // Only the completed HQ level affects the visible population.
    static constexpr int32 Population(int32 HQ) { return 4+FMath::Clamp(HQ,0,21)/2; }
    int32 Active=0;
    TArray<FCityWorker> People;
    bool Dirty=true;
    int32 ActiveDeliveries=0;
    TArray<FDeliveryWorker> Carriers;
    TArray<FSupplyJob> Supplies;
    TMap<int32,int32> Stages;
    TArray<FCityCompletion> Completions;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    bool Enabled=true, DebugPaths=false, DebugCargo=false;
    void Simulate(int32 Plot,int32 Level);
#endif

    void Reset();
    void HideCarriers();
    void Tick(ASteppeController& City,double Dt);
private:
    FRandomStream Random{9423};
    int32 PreviewPlot=INDEX_NONE, PreviewPlan=INDEX_NONE;
    void Dispatch(const ASteppeController& City);
    void Wander(const ASteppeController& City,FCityWorker& Person);
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    int32 TestPlot=INDEX_NONE, TestLevel=0;
#endif
    void PlanSupplies(ASteppeController& City);
    void LoadCargo(ASteppeController& City,int32 Index);
    void TickDeliveries(ASteppeController& City,double Dt);
};
