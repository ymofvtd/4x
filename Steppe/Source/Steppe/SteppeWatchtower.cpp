#include "SteppeWatchtower.h"
#include "SteppeCity.h"
#include "SteppeWorkProps.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"

namespace SteppeCity
{
namespace
{
const FName TowerTags[]={TEXT("TowerSW"),TEXT("TowerSE"),TEXT("TowerNW"),TEXT("TowerNE")};
const FName TowerDeck(TEXT("WatchDeck"));
}

FVector2D TowerCentre(int32 Corner)
{
    // ordo.wall places each splayed corner midway between the ends of two
    // 8 m margins clipped by 10 m. This puts the deck directly OVER the wall,
    // beyond the flagstone walk and clear of the trees either side of it.
    constexpr double Offset=8.-10.*.5;
    return {(Columns*.5*TileSize+Offset)*(Corner&1 ? 1 : -1),
            (Rows*.5*TileSize+Offset)*(Corner&2 ? 1 : -1)};
}

UStaticMeshComponent* TowerMesh(AStaticMeshActor* Root,int32 Corner)
{
    return Root && Corner>=0 && Corner<TowerCount
        ? Root->FindComponentByTag<UStaticMeshComponent>(TowerTags[Corner]) : nullptr;
}

void SyncTowers(AStaticMeshActor* Root,int32 Level,UMaterialInterface* Material)
{
    if (!Root) return;
    auto* Base=Root->GetStaticMeshComponent();
    if (Level<0)
    {
        // The reusable placement ghost may be showing a different plan next.
        TInlineComponentArray<UStaticMeshComponent*> Parts(Root);
        for (auto* Part:Parts)
            if (Part->ComponentHasTag(TowerDeck)) Part->DestroyComponent();
        for (int32 I=0; I<TowerCount; ++I)
            if (auto* Tower=TowerMesh(Root,I))
                Tower->DestroyComponent();
        return;
    }
    // Weak cache: the plot and preview components own the generated geometry.
    static TWeakObjectPtr<UStaticMesh> Post,Deck;
    if (!Post.IsValid()) Post=SteppeProps::Make(Material->GetMaterial(),SteppeProps::Post);
    if (!Deck.IsValid()) Deck=SteppeProps::Make(Material->GetMaterial(),SteppeProps::Deck);
    if (!Post.IsValid() || !Deck.IsValid()) return;
    if (Base->GetStaticMesh()!=Post.Get()) Base->SetStaticMesh(Post.Get());
    UStaticMesh* Lookout=nullptr;
    for (int32 I=0; I<TowerCount; ++I)
    {
        auto* Tower=TowerMesh(Root,I);
        if (!Tower)
        {
            if (!Lookout) Lookout=Model(Catalog[int32(EBuilding::Watchtower)].Key);
            Tower=SteppeProps::Attach(Root,Base,TowerTags[I],Lookout,Material);
            // The owner can move, retaining all four perimeter positions.
            Tower->SetAbsolute(true,true,true);
            const FVector2D Position=TowerCentre(I);
            const double Yaw=(I&2 ? 135. : 45.)*(I&1 ? -1. : 1.);
            Tower->SetWorldLocationAndRotation(Origin+FVector(Position.Y,Position.X,2.44)*100.,FRotator(0,Yaw,0));
            auto* Floor=SteppeProps::Attach(Root,Tower,TowerDeck,Deck.Get(),Material);
            Floor->SetAbsolute(false,false,true);
            Floor->SetWorldScale3D(FVector::OneVector);
        }
        // The authored model has two LODs and already includes wind-driven
        // flags, pendant lamps, timber cross braces and gilded jade roofing.
        Tower->SetWorldScale3D(FVector(.418,.418,.418+.004*FMath::Max(Level-1,0)));
        Tower->SetMaterial(0,Material);
        for (USceneComponent* Child:Tower->GetAttachChildren())
            if (Child->ComponentHasTag(TowerDeck)) CastChecked<UStaticMeshComponent>(Child)->SetMaterial(0,Material);
    }
}

FVector TowerRoof(AStaticMeshActor* Root,int32 Corner)
{
    auto* Mesh=TowerMesh(Root,Corner);
    if (!Mesh) Mesh=Root->GetStaticMeshComponent();
    FVector Roof=Mesh->GetComponentLocation();
    Roof.Z=Mesh->Bounds.Origin.Z+Mesh->Bounds.BoxExtent.Z;
    return Roof;
}

int32 TowerHit(AStaticMeshActor* Root,FVector Ray,FVector GroundHit)
{
    if (!Root || Root->IsHidden()) return INDEX_NONE;
    for (int32 I=0; I<TowerCount; ++I)
    {
        const auto* Mesh=TowerMesh(Root,I);
        if (!Mesh || !Mesh->GetStaticMesh()) continue;
        FBox Bounds=Mesh->GetStaticMesh()->GetBoundingBox();
        // Include the podium beneath the lookout. Use local bounds so a tap
        // in the empty corner of a rotated world AABB still reaches the lawn.
        Bounds.Min.Z=-244./Mesh->GetComponentScale().Z;
        const auto& Transform=Mesh->GetComponentTransform();
        const FVector Start=Transform.InverseTransformPosition(Ray);
        const FVector End=Transform.InverseTransformPosition(GroundHit);
        if (FMath::LineBoxIntersection(Bounds,Start,End,End-Start)) return I;
    }
    return INDEX_NONE;
}
}
