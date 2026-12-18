#pragma once

#include "CoreMinimal.h"
#include "SteppeResources.h"

class AStaticMeshActor;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

namespace SteppeProps
{
    // Mesh IDs 0..4 match EResource so workers and supply stacks share geometry.
    enum : int32
    {
        Cart=SteppeCity::ResourceCount, Scaffold, Foundation, Frame, Glints, Deck, CompletionRing
    };

    UStaticMesh* Make(UMaterialInterface* Material,int32 Kind);
    UStaticMeshComponent* Attach(AStaticMeshActor* Owner,UStaticMeshComponent* Parent,
        FName Tag,UStaticMesh* Mesh,UMaterialInterface* Material);
}
