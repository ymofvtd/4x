#include "SteppeGrid.h"
#include "SteppeResources.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

namespace
{
struct FSiteText
{
    const TCHAR *Name, *Mongolian, *Type, *Story;
};
constexpr FSiteText SiteTexts[]={
#define SITE(Id, English, Mongolian, Type, Story) {TEXT(English), TEXT(Mongolian), TEXT(Type), TEXT(Story)},
#define PLACE(Key, Id, Scale)
#include "Sites.inl"
#undef PLACE
#undef SITE
};

struct FSitePlacement
{
    const TCHAR* GridKey;
    ESiteKind Kind;
    float Scale;
};
constexpr FSitePlacement Placements[]={
#define SITE(Id, English, Mongolian, Type, Story)
#define PLACE(Key, Id, Scale) {TEXT(Key), ESiteKind::Id, float(Scale)},
#include "Sites.inl"
#undef PLACE
#undef SITE
};
}

bool FSteppeGrid::Load()
{
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *(FPaths::ProjectContentDir()/TEXT("WorldData/Steppe.grid"))))
        return false;
    FMemoryReader File(Bytes);
    int32 Version=0, Count=0;
    File << Version << Seed;
    if (Version!=0x53545002) return false;
    Heights.SetNumUninitialized(1025*1025);
    File.Serialize(Heights.GetData(), Heights.Num()*sizeof(float));
    File << Count;
    if (File.IsError() || Count!=Width*Width) return false;
    Cells.SetNumZeroed(Count);
    Nodes.Reset();
    TSet<int32> PassCells;
    for (int32 I=0; I<Count; ++I)
    {
        auto& C=Cells[I];
        int32 BakedCapacity=0; // The original landscape file has a fixed 32-bit field.
        File << C.Terrain << C.Region << C.Zone << C.Settle << C.Travel << C.Resource << C.Level << BakedCapacity;
        C.Capacity=BakedCapacity;
        if (C.Terrain>FSteppeCell::MountainPass || C.Region>5 || C.Zone<1 || C.Zone>4 || C.Level>10 || C.Resource>SteppeCity::ResourceCount ||
            (C.Level!=0)!=(C.Resource!=SteppeCity::ResourceCount) || (C.Level && C.Capacity<=0) || File.IsError()) return false;
        if (C.IsPass())
        {
            if (C.Settle || C.Level || C.Travel<=0) return false;
            PassCells.Add(I);
        }
        if (C.Level) Nodes.Add(I);
    }
    File << Count;
    if (Count!=int32(UE_ARRAY_COUNT(Placements)) || File.IsError()) return false;
    Sites.SetNum(Count);
    int32 Ovoo=0;
    for (int32 I=0; I<Count; ++I)
    {
        auto& Site=Sites[I];
        FVector2f P;
        int32 Len=0;
        File << P << Site.Tier << Len;
        if (Len<1 || Len>255 || Site.Tier<1 || Site.Tier>4 || File.IsError()) return false;
        ANSICHAR Name[256]{};
        File.Serialize(Name,Len);
        // Keep the map and the HUD paired if an old export is replaced.
        FString Key=UTF8_TO_TCHAR(Name);
        if (Key==TEXT("Ovoo")) Key=FString::Printf(TEXT("Ovoo%02d"),++Ovoo);
        const auto& Place=Placements[I];
        if (Key!=Place.GridKey || File.IsError()) return false;
        Site.Kind=Place.Kind;
        Site.Scale=Place.Scale;
        const auto& Text=SiteTexts[int32(Site.Kind)];
        Site.Name=Text.Name;
        Site.Mongolian=Text.Mongolian;
        Site.Type=Text.Type;
        Site.Story=Text.Story;
        Site.Point=FVector2D(P);
    }
    File << Count;
    if (Count!=18 || Count!=PassCells.Num() || File.IsError()) return false;
    Gates.SetNum(Count);
    for (auto& Gate:Gates)
    {
        FVector2f P;
        File << P;
        Gate=FVector2D(P);
        if (File.IsError() || Gate.ContainsNaN() || !PassCells.Remove(CellAt(Gate)) || Height(Gate)<=0) return false;
    }
    return !File.IsError() && File.AtEnd();
}

double FSteppeGrid::Height(FVector2D P) const
{
    if (!Heights.Num()) return 0;
    auto Lattice=[](double X) {
        return FMath::Clamp(X<=512 ? (X+512)*.5 : 512+(X-512)*.25,0.,1024.);
    };
    double X=Lattice(P.X), Y=Lattice(P.Y);
    int32 I=FMath::Min(1023,int32(X)), J=FMath::Min(1023,int32(Y));
    double A=X-I, B=Y-J;
    const float* H=&Heights[J*1025+I];
    // Same diagonal as the ground meshes, including cells on the density transition.
    if (A+B>1) return (A+B-1)*H[1026]+(1-B)*H[1]+(1-A)*H[1025];
    return (1-A-B)*H[0]+A*H[1]+B*H[1025];
}

FVector FSteppeGrid::World(FVector2D P, double Offset) const
{
    return FVector(P.Y,P.X,Height(P)+Offset)*100;
}

int32 FSteppeGrid::CellAt(FVector2D P)
{
    if (P.X<-512 || P.Y<-512 || P.X>=2560 || P.Y>=2560) return INDEX_NONE;
    return int32((P.X+512)/8)+Width*int32((P.Y+512)/8);
}

FVector2D FSteppeGrid::Centre(int32 Id)
{
    return FVector2D((Id%Width)*8-508,(Id/Width)*8-508);
}

int32 FSteppeGrid::Nearest(int32 Resource,FVector2D From,const TMap<int32,int64>& Gathered) const
{
    double Best=DBL_MAX;
    int32 Chosen=INDEX_NONE;
    for (int32 Id:Nodes)
    {
        if (Cells[Id].Resource!=Resource || Gathered.FindRef(Id)>=Cells[Id].Capacity) continue;
        double D=FVector2D::DistSquared(From,Centre(Id));
        if (D<Best) { Best=D; Chosen=Id; }
    }
    return Chosen;
}
