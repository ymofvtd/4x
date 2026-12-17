#pragma once

#include "CoreMinimal.h"

struct FSteppeCell
{
    static constexpr uint8 MountainPass=8;
    uint8 Terrain, Region, Zone, Settle;
    float Travel;
    uint8 Resource, Level;
    int64 Capacity;
    bool IsPass() const { return Terrain==MountainPass; }
    double NodeRadius() const { return 5.7*(.70+.012*Level); }
};

enum class ESiteKind : uint8
{
#define SITE(Id, English, Mongolian, Type, Story) Id,
#define PLACE(Key, Id, Scale)
#include "Sites.inl"
#undef PLACE
#undef SITE
    Count
};

struct FSteppeSite
{
    FVector2D Point;
    int32 Tier;
    ESiteKind Kind;
    float Scale;
    FString Name, Mongolian, Type, Story;
};

// Positions in game logic are metres east and north. Only rendering uses Unreal centimetres.
struct FSteppeGrid
{
    static constexpr int32 Width=384;
    int32 Seed=0;
    TArray<float> Heights;
    TArray<FSteppeCell> Cells;
    TArray<int32> Nodes;
    TArray<FSteppeSite> Sites;
    TArray<FVector2D> Gates;

    bool Load();
    double Height(FVector2D P) const;
    FVector World(FVector2D P, double Offset=0) const;
    static int32 CellAt(FVector2D Point);
    static FVector2D Centre(int32 Id);
    int32 Nearest(int32 Resource,FVector2D From,const TMap<int32,int64>& Gathered) const;
};
