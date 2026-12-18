#pragma once

#include "CoreMinimal.h"

class AStaticMeshActor;
class UStaticMeshComponent;
class UMaterialInterface;

namespace SteppeCity
{
    // The permanent perimeter state owns four wall-mounted outposts with a shared level.
    inline constexpr int32 TowerCount=4;
    FVector2D TowerCentre(int32 Corner);
    UStaticMeshComponent* TowerMesh(AStaticMeshActor* Root,int32 Corner);
    void SyncTowers(AStaticMeshActor* Root,int32 Level,UMaterialInterface* Material);
    FVector TowerRoof(AStaticMeshActor* Root,int32 Corner);
    int32 TowerHit(AStaticMeshActor* Root,FVector Ray,FVector GroundHit);
}
