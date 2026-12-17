#include "BuildSteppeCommandlet.h"
#include "../Steppe/SteppeResources.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionCameraPositionWS.h"
#include "Materials/MaterialExpressionCustom.h"
#include "Materials/MaterialExpressionObjectPositionWS.h"
#include "Materials/MaterialExpressionPixelNormalWS.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureObject.h"
#include "Materials/MaterialExpressionTextureObjectParameter.h"
#include "Materials/MaterialExpressionTime.h"
#include "Materials/MaterialExpressionTransform.h"
#include "Materials/MaterialExpressionTransformPosition.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "MeshDescription.h"
#include "Misc/FileHelper.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"
THIRD_PARTY_INCLUDES_START
#include <nanosvg.h>
#include <nanosvgrast.h>
THIRD_PARTY_INCLUDES_END

namespace
{
FString Exchange(const FString& Path)
{
    const FString Base = FPaths::ProjectSavedDir() / TEXT("Exchange");
    return Path == TEXT("Grain.raw") ? Base / Path : Base / TEXT("Sites") / Path;
}

template<typename T>
T* Asset(const FString& Name)
{
    UPackage* Package = CreatePackage(*(TEXT("/Game/") + Name));
    Package->FullyLoad();
    return NewObject<T>(Package, *FPaths::GetBaseFilename(Name), RF_Public | RF_Standalone);
}

void SaveAsset(UObject* Object, bool bMap = false)
{
    UPackage* Package = Object->GetOutermost();
    FAssetRegistryModule::AssetCreated(Object);
    const FString Path = FPackageName::LongPackageNameToFilename(Package->GetName(),
        bMap ? FPackageName::GetMapPackageExtension() : FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    Args.SaveFlags = SAVE_NoError;
    if (!UPackage::SavePackage(Package, Object, *Path, Args))
        UE_LOG(LogTemp, Fatal, TEXT("Could not save %s"), *Path);
}

UTexture2D* Texture(const FString& Name)
{
    TArray<uint8> Raw;
    if (!FFileHelper::LoadFileToArray(Raw, *Exchange(Name + TEXT(".raw"))))
        UE_LOG(LogTemp, Fatal, TEXT("Missing texture %s"), *Name);
    const int32 Side = FMath::RoundToInt(FMath::Sqrt(double(Raw.Num())));
    check(Side*Side == Raw.Num());
    auto* Tex = Asset<UTexture2D>(TEXT("Art/T_") + Name);
    Tex->Source.Init(Side, Side, 1, 1, TSF_G8, Raw.GetData());
    Tex->CompressionSettings = TC_Grayscale;
    Tex->SRGB = false;
    Tex->NeverStream = true;
    Tex->PowerOfTwoMode = ETexturePowerOfTwoSetting::None;
    Tex->PostEditChange();
    SaveAsset(Tex);
    return Tex;
}

template<typename T>
T* Node(UMaterial* Mat, int32 X, int32 Y)
{
    auto* Expr = NewObject<T>(Mat);
    Expr->MaterialExpressionEditorX = X;
    Expr->MaterialExpressionEditorY = Y;
    Mat->GetExpressionCollection().AddExpression(Expr);
    return Expr;
}

UMaterialExpressionCustom* Shader(UMaterial* Mat, const FString& Name, int32 Y)
{
    auto* Expr = Node<UMaterialExpressionCustom>(Mat, -390, Y);
    Expr->OutputType = CMOT_Float3;
    Expr->Inputs.Reset();
    Expr->Description = Name;
    const FString Path = FPaths::ProjectDir() / TEXT("Tools/Materials") / (Name + TEXT(".hlsl"));
    if (!FFileHelper::LoadFileToString(Expr->Code, *Path))
        UE_LOG(LogTemp, Fatal, TEXT("Missing %s"), *Path);
    return Expr;
}

void Input(UMaterialExpressionCustom* Expr, FName Name, UMaterialExpression* Source, int32 Index = 0)
{
    auto& Pin = Expr->Inputs.AddDefaulted_GetRef();
    Pin.InputName = Name;
    Pin.Input.Connect(Index, Source);
}

UMaterialExpressionVectorParameter* VectorPin(UMaterial* Mat,UMaterialExpressionCustom* Expr,
    const TCHAR* Name,int32 Y,FLinearColor Value=FLinearColor::Black)
{
    auto* Param=Node<UMaterialExpressionVectorParameter>(Mat,-900,Y);
    Param->ParameterName=Name;
    Param->DefaultValue=Value;
    Input(Expr,Name,Param);
    return Param;
}

UMaterial* Material(bool bLand,bool bCity=false,bool bWorker=false)
{
    auto* Mat = Asset<UMaterial>(bWorker ? TEXT("City/M_Worker") : bCity ? TEXT("City/M_CityLife") :
        bLand ? TEXT("Art/M_Steppe") : TEXT("Art/M_Scenery"));
    Mat->SetShadingModel(MSM_Unlit);
    Mat->TwoSided = true;
    Mat->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, !bLand);
    auto* Color = Node<UMaterialExpressionVertexColor>(Mat, -900, 0);
    auto* UV = Node<UMaterialExpressionTextureCoordinate>(Mat, -900, 180);
    auto* Pos = Node<UMaterialExpressionWorldPosition>(Mat, -900, 310);
    Pos->WorldPositionShaderOffset = WPT_ExcludeAllShaderOffsets;
    auto* Clock = Node<UMaterialExpressionTime>(Mat, -900, 440);
    auto* Main = Shader(Mat, bCity ? TEXT("CityColor") : bLand ? TEXT("Prairie") : TEXT("Nature"), 0);
    Input(Main, TEXT("Pigment"), Color);
    Input(Main, TEXT("Weight"), Color, 4);
    Input(Main, TEXT("Data"), UV);
    Input(Main, TEXT("Pos"), Pos);
    Input(Main, TEXT("Seconds"), Clock);
    Input(Main, TEXT("Eye"), Node<UMaterialExpressionCameraPositionWS>(Mat,-900,570));
    Input(Main, TEXT("Nrm"), Node<UMaterialExpressionPixelNormalWS>(Mat,-900,690));
    if (bLand)
    {
        int32 Y = -600;
        for (const FString Name : {FString(TEXT("Grain")), FString(TEXT("Shadows")), FString(TEXT("Divides"))})
        {
            auto* Obj = Node<UMaterialExpressionTextureObject>(Mat, -900, Y);
            Obj->Texture = Texture(Name);
            Obj->SamplerType = SAMPLERTYPE_LinearGrayscale;
            Input(Main, *Name, Obj);
            Y += 250;
        }
        auto* Ring = Node<UMaterialExpressionVectorParameter>(Mat,-900,820);
        Ring->ParameterName = TEXT("Selection");
        Ring->DefaultValue = FLinearColor::Black;
        Input(Main,TEXT("Ring"),Ring);
        auto* Layer = Node<UMaterialExpressionVectorParameter>(Mat,-900,1050);
        Layer->ParameterName = TEXT("Survey");
        Layer->DefaultValue = FLinearColor::Black;
        Input(Main,TEXT("Survey"),Layer);
        auto* Overlay=Node<UMaterialExpressionTextureObjectParameter>(Mat,-900,1290);
        Overlay->ParameterName=TEXT("Overlay");
        Overlay->Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
        Overlay->SamplerType=SAMPLERTYPE_Color;
        Input(Main,TEXT("Overlay"),Overlay);
    }
    else
    {
        auto* Grain = Node<UMaterialExpressionTextureObject>(Mat,-900,890);
        Grain->Texture = LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/T_Grain.T_Grain"));
        Grain->SamplerType = SAMPLERTYPE_LinearGrayscale;
        Input(Main,TEXT("Grain"),Grain);
        if (bCity) VectorPin(Mat,Main,TEXT("PreviewTint"),-230);
        auto* Motion = Shader(Mat, bWorker ? TEXT("WorkerMotion") : bCity ? TEXT("CityMotion") : TEXT("Wind"), 550);
        Input(Motion, TEXT("Data"), UV);
        if (bWorker)
        {
            auto* Local=Node<UMaterialExpressionTransformPosition>(Mat,-700,1060);
            Local->TransformSourceType=TRANSFORMPOSSOURCE_World;
            Local->TransformType=TRANSFORMPOSSOURCE_Local;
            Local->Input.Connect(0,Pos);
            Input(Motion,TEXT("Rest"),Local);
            VectorPin(Mat,Motion,TEXT("Pose"),1250,FLinearColor(0,0,-1));
            auto* Offset=Node<UMaterialExpressionTransform>(Mat,-150,550);
            Offset->TransformSourceType=TRANSFORMSOURCE_Local;
            Offset->TransformType=TRANSFORM_World;
            Offset->Input.Connect(0,Motion);
            Mat->GetEditorOnlyData()->WorldPositionOffset.Connect(0,Offset);
        }
        else
        {
            Input(Motion, TEXT("Weight"), Color, 4);
            Input(Motion, TEXT("Pos"), Pos);
            Input(Motion, TEXT("Seconds"), Clock);
            if (bCity)
            {
                Input(Motion,TEXT("Centre"),Node<UMaterialExpressionObjectPositionWS>(Mat,-900,1150));
                VectorPin(Mat,Motion,TEXT("Size"),1330,FLinearColor::White);
            }
            Mat->GetEditorOnlyData()->WorldPositionOffset.Connect(0, Motion);
        }
    }
    Mat->GetEditorOnlyData()->EmissiveColor.Connect(0, Main);
    Mat->PostEditChange();
    SaveAsset(Mat);
    return Mat;
}

struct FPoint
{
    FVector3f Position;
    FVector3f Normal;
    uint8 R,G,B,A;
    FVector2f UV;
};
static_assert(sizeof(FPoint) == 36);

struct FSurface
{
    TArray<FPoint> Points;
    TArray<int32> Indices;

    void Read(FArchive& File)
    {
        int32 Count;
        File << Count;
        check(Count >= 0 && Count < 1000000);
        Points.SetNumUninitialized(Count);
        File.Serialize(Points.GetData(), Count*sizeof(FPoint));
        File << Indices;
    }

    void WriteLOD(UStaticMesh* Mesh, int32 Index) const
    {
        auto& Model = Mesh->AddSourceModel();
        Model.BuildSettings.bGenerateLightmapUVs = false;
        Model.BuildSettings.bRecomputeNormals = false;
        Model.BuildSettings.bRecomputeTangents = false;
        Model.BuildSettings.bUseMikkTSpace = false;
        Model.BuildSettings.bUseFullPrecisionUVs = true;
        Model.ScreenSize.Default = Index==0 ? 0.095f : (Index==1 ? .032f : .001f);
        FMeshDescription& Desc = *Mesh->CreateMeshDescription(Index);
        FStaticMeshAttributes Attr(Desc);
        Attr.Register();
        auto Locations = Attr.GetVertexPositions();
        auto Normals = Attr.GetVertexInstanceNormals();
        auto Tangents = Attr.GetVertexInstanceTangents();
        auto Signs = Attr.GetVertexInstanceBinormalSigns();
        auto Colors = Attr.GetVertexInstanceColors();
        auto UVs = Attr.GetVertexInstanceUVs();
        UVs.SetNumChannels(1);
        const auto Slot = Desc.CreatePolygonGroup();
        Attr.GetPolygonGroupMaterialSlotNames()[Slot] = TEXT("Palette");
        Desc.ReserveNewVertices(Points.Num());
        Desc.ReserveNewVertexInstances(Indices.Num());
        Desc.ReserveNewTriangles(Indices.Num()/3);
        for (const auto& P : Points)
            Locations[Desc.CreateVertex()] = P.Position * 100.0f;
        for (int32 I=0; I<Indices.Num(); I+=3)
        {
            FVertexInstanceID Corners[3];
            for (int32 J=0; J<3; ++J)
            {
                // Unreal's clockwise front face uses the opposite winding to the kit.
                int32 V = Indices[I+2-J];
                const auto& P = Points[V];
                auto ID = Desc.CreateVertexInstance(FVertexID(V));
                Corners[J] = ID;
                FVector3f N = P.Normal.GetSafeNormal(1.e-7f, FVector3f::UpVector);
                Normals[ID] = N;
                Tangents[ID] = FVector3f::CrossProduct(FMath::Abs(N.Z) < .95f ?
                    FVector3f::UpVector : FVector3f::RightVector, N).GetSafeNormal();
                Signs[ID] = 1.f;
                Colors[ID] = FVector4f(FLinearColor(FColor(P.R,P.G,P.B,P.A)));
                UVs.Set(ID,0,P.UV);
            }
            Desc.CreateTriangle(Slot, Corners);
        }
        Mesh->CommitMeshDescription(Index);
    }
};

UStaticMesh* NewMesh(const FString& Name, UMaterial* Mat)
{
    auto* Mesh = Asset<UStaticMesh>(Name);
    Mesh->SetAutoComputeLODScreenSize(false);
    Mesh->GetStaticMaterials().Add(FStaticMaterial(Mat,TEXT("Palette"),TEXT("Palette")));
    Mesh->SetLightMapCoordinateIndex(0);
    return Mesh;
}

void FinishMesh(UStaticMesh* Mesh)
{
    Mesh->Build(true);
    Mesh->CreateBodySetup();
    SaveAsset(Mesh);
}

// These assets are referenced by the existing instance groups. Replacing the
// geometry in place preserves the level, grid, placement transforms and sites.
void WorksiteLODs(FArchive& File,UStaticMesh* Mesh)
{
    for (int32 L=0; L<2; ++L)
    {
        FSurface Surface;
        Surface.Read(File);
        Surface.WriteLOD(Mesh,L);
    }
    Mesh->GetSourceModel(1).ScreenSize.Default=.069f;
}

int32 RebuildWorksites()
{
    auto* Mat=LoadObject<UMaterial>(nullptr,TEXT("/Game/Art/M_Scenery.M_Scenery"));
    if (!Mat)
    {
        UE_LOG(LogTemp,Error,TEXT("The existing scenery material is required."));
        return 1;
    }
    for (const auto& Resource:SteppeCity::Resources)
    {
        const FString Name=FString(TEXT("Node"))+Resource.Name;
        TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*Exchange(Name+TEXT(".bin"))));
        if (!File)
        {
            UE_LOG(LogTemp,Error,TEXT("Missing geometry for %s"),*Name);
            return 1;
        }
        // Keep the mesh path referenced by the existing world level and legacy kit.
        auto* Mesh=NewMesh(FString(TEXT("Scenery/"))+Resource.Mesh,Mat);
        WorksiteLODs(*File,Mesh);
        if (File->IsError() || !File->AtEnd()) return 1;
        FinishMesh(Mesh);
    }
    return 0;
}

// The city is an independent kit. Rebuilding it never rewrites the level or the grid.
UTexture2D* CityTexture(const FString& Name, bool bGray=false, bool bInterface=false)
{
    TArray<uint8> Raw;
    constexpr int32 Side=2048;
    if (!FFileHelper::LoadFileToArray(Raw,*Exchange(TEXT("City/")+Name+TEXT(".raw"))) ||
        Raw.Num()!=Side*Side*(bGray ? 1 : 4))
        UE_LOG(LogTemp,Fatal,TEXT("Invalid city texture: %s"),*Name);
    auto* Tex=Asset<UTexture2D>(TEXT("City/T_")+Name);
    Tex->Source.Init(Side,Side,1,1,bGray ? TSF_G8 : TSF_BGRA8,Raw.GetData());
    Tex->CompressionSettings=bGray ? TC_Grayscale : bInterface ? TC_EditorIcon : TC_Default;
    Tex->SRGB=!bGray;
    Tex->NeverStream=true;
    Tex->AddressX=Tex->AddressY=TA_Clamp;
    Tex->PostEditChange();
    SaveAsset(Tex);
    return Tex;
}

// Rasterize the HUD sheets in the importer, keeping the in-game draw calls texture-only.
bool RasterizeHUD(const TCHAR* File,int32 Width,int32 Height,FImage& Pixels)
{
    TArray<uint8> SVG;
    const FString Path=FPaths::ProjectDir()/TEXT("Tools/Art")/File;
    if (!FFileHelper::LoadFileToArray(SVG,*Path)) return false;
    SVG.Add(0);
    auto* Image=nsvgParse(reinterpret_cast<char*>(SVG.GetData()),"px",96);
    if (!Image) return false;
    auto* Raster=nsvgCreateRasterizer();
    if (!Raster) { nsvgDelete(Image); return false; }
    Pixels.Init(Width,Height,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    nsvgRasterize(Raster,Image,0,0,Height/Image->height,Pixels.RawData.GetData(),Width,Height,Width*4);
    nsvgDeleteRasterizer(Raster);
    nsvgDelete(Image);
    return true;
}

void SaveHUDTexture(const FString& Name,const FImage& Pixels)
{
    auto* Tex=Asset<UTexture2D>(TEXT("City/T_")+Name);
    Tex->Source.Init(Pixels);
    Tex->CompressionSettings=TC_EditorIcon;
    Tex->MipGenSettings=TMGS_SimpleAverage;
    Tex->NeverStream=true;
    Tex->AddressX=Tex->AddressY=TA_Clamp;
    Tex->PostEditChange();
    SaveAsset(Tex);
}

int32 RebuildUpgradeHUD()
{
    FImage Pixels;
    if (!RasterizeHUD(TEXT("UpgradeTrim.svg"),1024,1024,Pixels)) return 1;
    SaveHUDTexture(TEXT("UpgradeTrim"),Pixels);
    const FString Art=FPaths::ProjectDir()/TEXT("Tools/Art");
    if (!FImageUtils::LoadImage(*(Art/TEXT("UpgradeParchment.png")),Pixels)) return 1;
    SaveHUDTexture(TEXT("UpgradeParchment"),Pixels);

    // Pack the individual PNGs once for all HUD surfaces. The last slot is time.
    constexpr int32 Side=512, Columns=3, Rows=2;
    static_assert(SteppeCity::ResourceCount+1==Columns*Rows);
    FImage Sheet(Columns*Side,Rows*Side,ERawImageFormat::BGRA8,EGammaSpace::sRGB);
    for (int32 I=0; I<=SteppeCity::ResourceCount; ++I)
    {
        const TCHAR* Name=I==SteppeCity::ResourceCount ? TEXT("Hourglass") : SteppeCity::Resources[I].Name;
        const FString Path=Art/TEXT("Items")/(FString(Name)+TEXT(".png"));
        if (!FImageUtils::LoadImage(*Path,Pixels) || Pixels.SizeX!=Side || Pixels.SizeY!=Side ||
            Pixels.Format!=ERawImageFormat::BGRA8)
        {
            UE_LOG(LogTemp,Error,TEXT("Expected a 512x512 RGBA8 icon at %s"),*Path);
            return 1;
        }
        for (int32 Y=0; Y<Side; ++Y)
        {
            const int32 Offset=(I/Columns*Side+Y)*Sheet.SizeX+I%Columns*Side;
            FMemory::Memcpy(Sheet.AsBGRA8().GetData()+Offset,Pixels.AsBGRA8().GetData()+Y*Side,Side*sizeof(FColor));
        }
    }
    SaveHUDTexture(TEXT("UpgradeItems"),Sheet);
    return 0;
}

int32 RebuildCityHUD()
{
    FImage Pixels;
    if (!RasterizeHUD(TEXT("CityHUD.svg"),512,128,Pixels)) return 1;
    // Transparent texels must also be white to avoid dark edges when filtered.
    for (FColor& Pixel:Pixels.AsBGRA8()) Pixel.R=Pixel.G=Pixel.B=255;
    SaveHUDTexture(TEXT("CityHUD"),Pixels);
    return 0;
}

UMaterial* CityFloor(UTexture2D* Court,UTexture2D* Shades)
{
    auto* Grain=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/T_Grain.T_Grain"));
    if (!Grain || !Court || !Shades) return nullptr;
    auto* Mat=Asset<UMaterial>(TEXT("City/M_CityFloor"));
    Mat->SetShadingModel(MSM_Unlit);
    Mat->TwoSided=true;
    auto* Main=Shader(Mat,TEXT("CityFloor"),0);
    Input(Main,TEXT("Data"),Node<UMaterialExpressionTextureCoordinate>(Mat,-900,0));
    VectorPin(Mat,Main,TEXT("Lattice"),190,FLinearColor(40,30,1.6f));
    VectorPin(Mat,Main,TEXT("Cursor"),1160);
    VectorPin(Mat,Main,TEXT("BuildState"),1370);
    auto* Plots=Node<UMaterialExpressionTextureObjectParameter>(Mat,-900,1570);
    Plots->ParameterName=TEXT("Plots");
    Plots->Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
    Plots->SamplerType=SAMPLERTYPE_Color;
    Input(Main,TEXT("Plots"),Plots);
    auto TexturePin=[&](const TCHAR* Name,UTexture2D* Tex,int32 Y)
    {
        auto* Obj=Node<UMaterialExpressionTextureObject>(Mat,-900,Y);
        Obj->Texture=Tex;
        Obj->SamplerType=Tex->SRGB ? SAMPLERTYPE_Color : SAMPLERTYPE_LinearGrayscale;
        Input(Main,Name,Obj);
    };
    TexturePin(TEXT("Court"),Court,410);
    TexturePin(TEXT("Shades"),Shades,660);
    TexturePin(TEXT("Grain"),Grain,910);
    Mat->GetEditorOnlyData()->EmissiveColor.Connect(0,Main);
    Mat->PostEditChange();
    SaveAsset(Mat);
    return Mat;
}

// Keep the new resident independent from reimporting the original worker set.
int32 RebuildResident()
{
    auto* Cloth=LoadObject<UMaterial>(nullptr,TEXT("/Game/City/M_Worker.M_Worker"));
    if (!Cloth) return 1;
    for (int32 I=0; I<4; ++I)
    {
        const FString Name=FString::Printf(TEXT("Resident%d"),I);
        TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(
            *Exchange(FString(TEXT("City/"))+Name+TEXT(".bin"))));
        if (!File)
        {
            UE_LOG(LogTemp,Error,TEXT("Missing %s.bin. Run Tools/Characters/resident.py"),*Name);
            return 1;
        }
        auto* Mesh=NewMesh(FString(TEXT("City/SM_"))+Name,Cloth);
        WorksiteLODs(*File,Mesh);
        if (File->IsError() || !File->AtEnd()) return 1;
        FinishMesh(Mesh);
    }
    return 0;
}

int32 RebuildWorkers()
{
    auto* Shade=LoadObject<UMaterial>(nullptr,TEXT("/Game/City/M_MapShade.M_MapShade"));
    if (!Shade) return 1;
    auto* Cloth=Material(false,true,true);
    for (const TCHAR* Name:{TEXT("Worker0"),TEXT("Worker1"),TEXT("Worker2"),TEXT("Worker3"),TEXT("WorkerShade")})
    {
        TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(
            *Exchange(FString(TEXT("City/"))+Name+TEXT(".bin"))));
        if (!File) return 1;
        const bool bShade=FCString::Strcmp(Name,TEXT("WorkerShade"))==0;
        auto* Mesh=NewMesh(FString(TEXT("City/SM_"))+Name,bShade ? Shade : Cloth);
        if (bShade)
        {
            FSurface Surface;
            Surface.Read(*File);
            Surface.WriteLOD(Mesh,0);
        }
        else WorksiteLODs(*File,Mesh);
        if (File->IsError() || !File->AtEnd()) return 1;
        FinishMesh(Mesh);
    }
    return 0;
}

int32 RebuildCity()
{
    if (RebuildCityHUD() || RebuildUpgradeHUD()) return 1;
    auto* Scenery=LoadObject<UMaterial>(nullptr,TEXT("/Game/Art/M_Scenery.M_Scenery"));
    if (!Scenery) return 1;
    auto* CityLife=Material(false,true);
    CityTexture(TEXT("Icons"),false,true);
    auto* Mat=CityFloor(CityTexture(TEXT("Court")),CityTexture(TEXT("Shades"),true));
    if (!Mat) return 1;
    auto* Floor=NewMesh(TEXT("City/SM_Court"),Mat);
    FSurface Plane;
    for (float Y : {-512.f,512.f})
        for (float X : {-512.f,512.f})
            Plane.Points.Add({{Y,X,0},FVector3f::UpVector,255,255,255,255,{X,Y}});
    Plane.Indices.Append({0,2,1,1,2,3});
    Plane.WriteLOD(Floor,0);
    FinishMesh(Floor);

    auto* Shade=Asset<UMaterial>(TEXT("City/M_MapShade"));
    Shade->SetShadingModel(MSM_Unlit);
    Shade->BlendMode=BLEND_Modulate;
    Shade->TwoSided=true;
    Shade->GetEditorOnlyData()->EmissiveColor.Connect(0,Node<UMaterialExpressionVertexColor>(Shade,-360,0));
    Shade->PostEditChange();
    SaveAsset(Shade);
    TUniquePtr<FArchive> MapFile(IFileManager::Get().CreateFileReader(*Exchange(TEXT("City/MapShade.bin"))));
    if (!MapFile) return 1;
    FSurface Patch;
    Patch.Read(*MapFile);
    if (MapFile->IsError() || !MapFile->AtEnd()) return 1;
    auto* ShadowMesh=NewMesh(TEXT("City/SM_MapShade"),Shade);
    Patch.WriteLOD(ShadowMesh,0);
    FinishMesh(ShadowMesh);

    const TCHAR* Names[]={
#define BUILDING(Key, ...) TEXT(#Key),
#include "../Steppe/Buildings.inl"
#undef BUILDING
        TEXT("Exterior"),TEXT("Wall"),TEXT("Garden")
    };
    for (const TCHAR* Name:Names)
    {
        TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(
            *Exchange(FString(TEXT("City/"))+Name+TEXT(".bin"))));
        if (!File)
        {
            UE_LOG(LogTemp,Error,TEXT("Missing city geometry for %s"),Name);
            return 1;
        }
        auto* Mesh=NewMesh(FString(TEXT("City/SM_"))+Name,
            FCString::Strcmp(Name,TEXT("Exterior"))==0 ? Scenery : CityLife);
        WorksiteLODs(*File,Mesh);
        if (File->IsError() || !File->AtEnd()) return 1;
        FinishMesh(Mesh);
    }
    return 0;
}

void Populate(UWorld* World, UMaterial* Mat)
{
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*Exchange(TEXT("Kit.bin"))));
    check(File);
    int32 Count;
    *File << Count;
    for(int32 I=0; I<Count; ++I)
    {
        int32 Len, NumLODs, Num;
        *File << Len;
        check(Len > 0 && Len < 256);
        ANSICHAR Buffer[256]{};
        File->Serialize(Buffer, Len);
        FString Name(UTF8_TO_TCHAR(Buffer));
        *File << NumLODs;
        auto* Mesh = NewMesh(TEXT("Scenery/SM_") + Name, Mat);
        const bool bWorksite = Name.StartsWith(TEXT("Node"));
        if (bWorksite)
        {
            check(NumLODs==2);
            WorksiteLODs(*File,Mesh);
        }
        else
        {
            for (int32 L=0; L<NumLODs; ++L)
            {
                FSurface Surface;
                Surface.Read(*File);
                Surface.WriteLOD(Mesh,L);
            }
        }
        const bool bLandmark = Name.StartsWith(TEXT("Site_")) || Name==TEXT("MountainPass");
        if (bLandmark) Mesh->GetSourceModel(1).ScreenSize.Default = .18f;
        if (NumLODs==2 && !bLandmark && !bWorksite)
        {
            // The third tree LOD keeps an inexpensive forest canopy at atlas scale.
            FSurface Tree;
            for(int32 J=0; J<5; ++J)
            {
                float A = J*UE_TWO_PI/5.f;
                Tree.Points.Add({{6.4f*FMath::Cos(A),6.4f*FMath::Sin(A),-.8f},
                    FVector3f::UpVector,18,68,55,0,{}});
                Tree.Indices.Append({J,(J+1)%5,5});
            }
            Tree.Points.Add({{0,0,12.64f},FVector3f::UpVector,82,154,48,0,{}});
            Tree.WriteLOD(Mesh,2);
        }
        FinishMesh(Mesh);
        *File << Num;
        if (!Num) continue;
        TArray<FTransform> Instances;
        Instances.Reserve(Num);
        for (int32 J=0; J<Num; ++J)
        {
            FVector3f Pos, Scale;
            FQuat4f Rot;
            *File << Pos << Rot << Scale;
            Instances.Emplace(FQuat(Rot.GetNormalized()), FVector(Pos)*100., FVector(Scale));
        }
        auto* Actor = World->SpawnActor<AActor>();
        Actor->SetActorLabel(Name);
        Actor->SetFolderPath(TEXT("Scenery"));
        auto* Group = NewObject<UInstancedStaticMeshComponent>(Actor,TEXT("Instances"),RF_Transactional);
        Actor->AddInstanceComponent(Group);
        Actor->SetRootComponent(Group);
        Group->SetMobility(EComponentMobility::Static);
        Group->SetStaticMesh(Mesh);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCastShadow(false);
        Group->SetCanEverAffectNavigation(false);
        bool bDetail = Name.StartsWith(TEXT("Grass")) || Name.StartsWith(TEXT("Flowers"));
        int32 Range = bDetail ? 180 : bLandmark ? 1200 : 445;
        if (NumLODs==1 || bLandmark || bWorksite) Group->SetCullDistances(0, Range*100);
        Group->AddInstances(Instances, false, false, false);
        Group->RegisterComponent();
        UE_LOG(LogTemp,Display,TEXT("%s  %d instances"),*Name,Num);
    }
    check(File->AtEnd());
}

// One metre is 100 cm. The south-west starter tile has twice the sampling density.
float Axis(int32 I)
{
    int32 Rim = FMath::Max(64-I,I-1088);
    if (Rim > 0) return 1024.f + (I<64 ? -1.f : 1.f)*(1536.f+6*Rim+1.25f*Rim*Rim);
    return I<=576 ? -512.f+(I-64)*2 : 512.f+(I-576)*4;
}

void LandscapeTiles(UWorld* World, UMaterial* Mat)
{
    struct FSample { float Height, Heat; uint8 R,G,B,A; };
    constexpr int32 Side=1153, Span=128;
    TArray<FSample> Samples;
    TUniquePtr<FArchive> File(IFileManager::Get().CreateFileReader(*Exchange(TEXT("Terrain.bin"))));
    check(File);
    int32 Count;
    *File << Count;
    check(Count==Side*Side);
    Samples.SetNumUninitialized(Count);
    File->Serialize(Samples.GetData(), Count*sizeof(FSample));
    for (int32 Z=0; Z<Side-1; Z+=Span)
    for (int32 X=0; X<Side-1; X+=Span)
    {
        FSurface Tile;
        constexpr int32 Row = Span+1;
        const FVector3f Origin(Axis(Z+Span/2),Axis(X+Span/2),0);
        for (int32 J=0; J<Row; ++J)
        for (int32 I=0; I<Row; ++I)
        {
            int32 U=X+I,V=Z+J,K=U+V*Side;
            const auto& S = Samples[K];
            FVector3f N(0,0,1);
            if (U>0 && V>0 && U<Side-1 && V<Side-1)
            {
                N.X = (Samples[K-Side].Height-Samples[K+Side].Height)/(Axis(V+1)-Axis(V-1));
                N.Y = (Samples[K-1].Height-Samples[K+1].Height)/(Axis(U+1)-Axis(U-1));
            }
            int32 P = Tile.Points.Add({FVector3f(Axis(V),Axis(U),FMath::Max(0.f,S.Height))-Origin,
                N.GetSafeNormal(),S.R,S.G,S.B,S.A,{S.Height,S.Heat}});
            if (I<Span && J<Span)
                Tile.Indices.Append({P,P+Row,P+1,P+1,P+Row,P+Row+1});
        }
        FString Name=FString::Printf(TEXT("Ground_%02d_%02d"),X/Span,Z/Span);
        auto* Mesh = NewMesh(TEXT("Terrain/") + Name, Mat);
        Tile.WriteLOD(Mesh,0);
        FinishMesh(Mesh);
        auto* Actor = World->SpawnActor<AStaticMeshActor>(FVector(Origin)*100., FRotator::ZeroRotator);
        Actor->SetActorLabel(Name);
        Actor->SetFolderPath(TEXT("Terrain"));
        Actor->Tags.Add(TEXT("SteppeTerrain"));
        auto* Component = Actor->GetStaticMeshComponent();
        Component->SetStaticMesh(Mesh);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCastShadow(false);
        UE_LOG(LogTemp,Display,TEXT("Built %s"),*Name);
    }
}
}

UBuildSteppeCommandlet::UBuildSteppeCommandlet()
{
    IsClient = false;
    IsServer = false;
    IsEditor = true;
    LogToConsole = true;
}

int32 UBuildSteppeCommandlet::Main(const FString& Params)
{
    if (FParse::Param(*Params,TEXT("UpgradeHUDOnly"))) return RebuildUpgradeHUD();
    if (FParse::Param(*Params,TEXT("CityHUDOnly"))) return RebuildCityHUD();
    if (FParse::Param(*Params,TEXT("WorkersOnly"))) return RebuildWorkers();
    if (FParse::Param(*Params,TEXT("ResidentOnly"))) return RebuildResident();
    if (FParse::Param(*Params,TEXT("CityFloorOnly")))
        return CityFloor(LoadObject<UTexture2D>(nullptr,TEXT("/Game/City/T_Court.T_Court")),
            LoadObject<UTexture2D>(nullptr,TEXT("/Game/City/T_Shades.T_Shades"))) ? 0 : 1;
    if (FParse::Param(*Params,TEXT("CityOnly"))) return RebuildCity();
    if (FParse::Param(*Params,TEXT("NodesOnly"))) return RebuildWorksites();
    if (!FParse::Param(*Params,TEXT("MaterialsOnly")) &&
        FPaths::FileExists(FPaths::ProjectContentDir()/TEXT("SteppeWorld.umap")))
    {
        UE_LOG(LogTemp,Error,TEXT("Move the existing level and generated assets to a backup before importing."));
        return 1;
    }
    if (!FPaths::FileExists(Exchange(TEXT("Shadows.raw"))) || !FPaths::FileExists(Exchange(TEXT("Divides.raw"))))
    {
        UE_LOG(LogTemp,Error,TEXT("Run uv run Tools/Sites/bake.py after the base export."));
        return 1;
    }
    UMaterial* Ground = Material(true);
    UMaterial* Scenery = Material(false);
    if (FParse::Param(*Params,TEXT("MaterialsOnly"))) return 0;
    const FString Name(TEXT("SteppeWorld"));
    UPackage* Package = CreatePackage(TEXT("/Game/SteppeWorld"));
    Package->FullyLoad();
    UWorld* World = UWorld::CreateWorld(EWorldType::Editor,false,*Name,Package);
    World->SetFlags(RF_Public | RF_Standalone);
    World->EditorViews.SetNum(4);
    World->EditorViews[3] = FLevelViewportInfo(FVector(-6600,-1000,9950), FRotator(-54,0,0), 10000);
    Populate(World,Scenery);
    LandscapeTiles(World,Ground);
    SaveAsset(World,true);
    World->DestroyWorld(false);
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectContentDir()/TEXT("WorldData")), true);
    return IFileManager::Get().Copy(*(FPaths::ProjectContentDir()/TEXT("WorldData/Steppe.grid")),
        *Exchange(TEXT("Steppe.grid"))) == COPY_OK ? 0 : 1;
}


