#pragma once

#include "CoreMinimal.h"

class ASteppeController;
class AStaticMeshActor;
class UMaterialInstanceDynamic;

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

struct FCityWorkers
{
    // Only the completed HQ level affects the visible population.
    static constexpr int32 Population(int32 HQ) { return 4+FMath::Clamp(HQ,0,21)/2; }
    int32 Active=0;
    TArray<FCityWorker> People;
    bool Dirty=true;

    void Tick(const ASteppeController& City,double Dt);
private:
    FRandomStream Random{9423};
    int32 PreviewPlot=INDEX_NONE, PreviewPlan=INDEX_NONE;
    void Dispatch(const ASteppeController& City);
    void Wander(const ASteppeController& City,FCityWorker& Person);
};
