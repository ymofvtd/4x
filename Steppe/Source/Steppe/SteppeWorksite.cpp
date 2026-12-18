#include "SteppeGame.h"
#include "SteppeWatchtower.h"
#include "SteppeWorkProps.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace
{
// Use the same model metres, palette and UV0 animation channels as the city kit
// (Tools/Sites/activity.py and CityMotion.hlsl). The whole crew is one draw per
// active plot. The shader offsets its motion by world position.
enum class ERig { Fixed, Lift, Swing, Dust };

FVector2f WorksiteUV(FVector P,ERig Rig)
{
    // Keep the top of the rope pinned to the gantry as the sling travels.
    if (Rig==ERig::Lift) return {75.5f,P.Z>4.5 ? 0.f : 1.2f};
    // Swing both sleeves and the mallet about the carpenter's shoulders.
    if (Rig==ERig::Swing) return {66.5f+float(P.Y+3.35)/16,float(P.Z-3.48)};
    if (Rig==ERig::Dust) return {75.5f,float(P.Z*1.34)};
    return {30.5f,0};
}

template<class FBeam>
void Carpenter(FBeam Beam)
{
    constexpr uint32 Bark=0x693827,Oak=0xb66631,Pine=0xe09a50,Rope=0xf6bd63,Iron=0x384454;
    // Leave the doorway open. On the left, a braced deck with a short ladder.
    for (double Y:{-5.05,-2.21})
    {
        for (double X:{-5.52,-4.75})
        {
            Beam({X,Y,0},{X,Y,2.33},.13,Oak);
            Beam({X,Y,0},{X,Y,.29},.18,Iron);
            Beam({X,Y,1.78},{X,Y,1.98},.15,Rope);
        }
        Beam({-5.75,Y,2.07},{-4.51,Y,2.07},.13,Bark);
    }
    Beam({-5.59,-4.99,.23},{-5.59,-2.29,1.99},.097,Pine);
    Beam({-5.40,-4.99,1.99},{-5.40,-2.29,.23},.097,Oak);
    for (int32 I=0; I<4; ++I)
    {
        const double X=-5.58+.29*I;
        Beam({X,-5.42,2.30},{X,-1.88,2.30},.135,I%2 ? Pine : 0xc77c3f);
    }
    for (double Y:{-4.92,-4.12})
        Beam({-5.82,Y,.04},{-5.68,Y,2.54},.078,Bark);
    for (int32 I=0; I<6; ++I)
        Beam({-5.80+.022*I,-4.92,.28+.38*I},{-5.80+.022*I,-4.12,.28+.38*I},.065,Pine);

    // A carpenter in a blue deel, fitting a post on the outer landing.
    constexpr uint32 Coat=0x1567be,Boot=0x462928,Skin=0xecaa66;
    Beam({-5.13,-2.21,2.4},{-5.13,-2.21,3.32},.17,Oak);
    Beam({-5.13,-2.21,3.03},{-5.13,-2.21,3.17},.19,Rope);
    for (double Side:{-1.,1.})
    {
        const double X=-5.13+.17*Side;
        Beam({X,-3.35,2.43},{X,-3.35,3.04},.12,Boot,ERig::Fixed,6);
        Beam({X,-3.35,2.52},{X,-3.13,2.52},.09,Boot);
        Beam({X,-3.35,3.48},{X,-2.82,3.44},.15,Coat,ERig::Swing,6,.11);
        Beam({X,-2.82,3.44},{-5.13,-2.72,3.46},.11,Skin,ERig::Swing,6);
    }
    Beam({-5.13,-3.35,2.83},{-5.13,-3.35,3.56},.36,Coat,ERig::Fixed,8,.29);
    Beam({-5.13,-3.35,3.10},{-5.13,-3.35,3.21},.35,Rope,ERig::Fixed,8);
    Beam({-5.13,-3.35,3.54},{-5.13,-3.35,3.94},.25,Skin,ERig::Fixed,8);
    Beam({-5.13,-3.35,3.86},{-5.13,-3.35,3.98},.36,Boot,ERig::Fixed,8);
    Beam({-5.13,-3.35,3.98},{-5.13,-3.35,4.21},.33,0xe03521,ERig::Fixed,8,.05);
    Beam({-5.13,-2.95,3.34},{-5.13,-2.21,3.76},.07,Bark,ERig::Swing);
    Beam({-5.13,-2.12,3.58},{-5.13,-2.30,3.92},.16,Iron,ERig::Swing);

    // A timber hoist on the other side, with two blocks lashed into its sling.
    constexpr ERig Lift=ERig::Lift;
    for (double Side:{-1.,1.})
    {
        const double Y=3.59+1.53*Side;
        Beam({-5.13,Y,.02},{-5.13,Y,4.99},.15,Oak);
        Beam({-5.13,Y,.01},{-5.13,Y,.36},.23,Iron);
        Beam({-5.13,Y,3.69},{-5.13,Y-.96*Side,4.68},.11,Pine);
        Beam({-5.13,Y,4.41},{-5.13,Y,4.61},.18,Rope);
        Beam({-5.13,Y,4.97},{-5.13,Y,5.11},.19,Iron);
        Beam({-5.13,3.59+.035*Side,2.02},{-5.13,3.59+.88*Side,2.02},.30,Side>0 ? 0xe3d8bd : 0xbcb9ad,Lift);
        const double Strap=3.59+.57*Side;
        Beam({-5.13,3.59,2.94},{-5.13,Strap,2.36},.055,Bark,Lift);
        Beam({-5.56,Strap,2.36},{-4.70,Strap,2.36},.06,Bark,Lift);
        for (double X:{-5.56,-4.70})
        {
            Beam({X,Strap,1.52},{X,Strap,2.36},.06,Bark,Lift);
            Beam({X,Y,.09},{-5.13,Y,.85},.09,Pine);
        }
    }
    Beam({-5.13,1.65,4.76},{-5.13,5.56,4.76},.17,Pine);
    Beam({-5.39,3.59,4.65},{-4.88,3.59,4.65},.31,Iron,ERig::Fixed,10);
    Beam({-5.49,3.59,4.65},{-5.39,3.59,4.65},.16,Rope,ERig::Fixed,8);
    Beam({-5.13,3.59,4.65},{-5.13,3.59,2.94},.052,Rope,Lift);
    for (double X:{-5.42,-5.13,-4.84})
        Beam({X,2.56,1.59},{X,4.62,1.59},.135,Oak,Lift);

    // A little dust below the hoist. Vary the height and lift amplitude per
    // mote, keeping these in the same draw as the timber scaffold.
    for (int32 I=0; I<9; ++I)
    {
        const double X=-5.45+.37*FMath::Sin(5.*I), Y=2.5+.28*I, Z=.18+.032*(I%4);
        Beam({X,Y,Z},{X+.04,Y,Z+.09},.055+.013*(I%3),0xfad9a1,ERig::Dust,5,.024);
    }
}

template<class FBeam>
void MakePropShape(int32 Kind,FBeam Beam)
{
    using namespace SteppeProps;
    using SteppeCity::EResource;
    constexpr uint32 Oak=0xa35928,Pine=0xe5a051,Brass=0xffc14c,Iron=0x344359;
    constexpr uint32 Dark=0x612d23,Azure=0x177ea5,Silk=0xf9e1b1,Red=0xc63c2e;
    if (Kind==Scaffold) return Carpenter(Beam);
    if (Kind==int32(EResource::Food))
    {
        // Wicker pannier filled with round sacks, tied mouths and provision rolls.
        Beam({0,0,0},{0,0,.39},.275,Oak,ERig::Fixed,10,.36);
        for (int32 I=0; I<4; ++I)
            Beam({0,0,.05+.1*I},{0,0,.094+.1*I},.30+.021*I,Pine,ERig::Fixed,10);
        for (double Side:{-1.,1.})
        {
            const double Y=.14*Side;
            Beam({0,Y,.36},{0,Y,.55},.173,Silk,ERig::Fixed,8,.066);
            Beam({0,Y,.53},{.024,Y,.63},.05,0xffc55a,ERig::Fixed,7,.085);
            Beam({0,Y,.53},{0,Y,.56},.073,Red,ERig::Fixed,8);
        }
    }
    else if (Kind==int32(EResource::Wood))
    {
        for (int32 I=0; I<3; ++I)
        {
            const double X=.152*(I-1), Z=I==1 ? .395 : .15;
            Beam({X,-.49,Z},{X,.49,Z},.152,I==1 ? Oak : Dark,ERig::Fixed,8);
            for (double S:{-1.,1.})
            {
                Beam({X,.49*S,Z},{X,.504*S,Z},.131,Pine,ERig::Fixed,8);
                Beam({X,.26*S,Z},{X,.315*S,Z},.166,0xf2b467,ERig::Fixed,8);
            }
        }
    }
    else if (Kind==int32(EResource::Stone) || Kind==int32(EResource::Iron))
    {
        const bool Metal=Kind==int32(EResource::Iron);
        Beam({0,-.39,.058},{0,.39,.058},.058,Oak);
        for (double S:{-1.,1.})
        {
            Beam({.16*S,-.41,.058},{.16*S,.41,.058},.064,Oak);
            Beam({.14*S,-.32,.24},{.14*S,.32,.24},.13,Metal ? Iron : 0x8797a4);
            Beam({.28*S,-.35,.16},{.28*S,.35,.16},.045,Pine);
            Beam({0,.22*S,.28},{0,.264*S,.28},.275,Metal ? 0x435c72 : 0xbaa078);
        }
        Beam({0,-.34,.48},{0,.34,.48},.117,Metal ? 0x40516e : 0xa7b1bc);
        Beam({0,-.28,.58},{0,.28,.58},.085,Metal ? 0x73859a : 0xbbc6cf);
    }
    else if (Kind==int32(EResource::Gold))
    {
        Beam({0,-.36,.26},{0,.36,.26},.26,Red);
        Beam({0,-.37,.434},{0,.37,.434},.26,0xdd7d32,ERig::Fixed,10);
        for (double S:{-1.,1.})
        {
            Beam({0,.224*S,.26},{0,.275*S,.26},.273,Brass);
            Beam({0,.224*S,.434},{0,.275*S,.434},.275,Brass,ERig::Fixed,10);
            Beam({.267*S,-.068,.33},{.267*S,.068,.33},.096,Brass);
        }
    }
    else if (Kind==Cart)
    {
        // A high-wheeled handcart. Its origin follows the axle on the ground.
        for (double S:{-1.,1.})
        {
            Beam({-.54,.323*S,.48},{1.19,.323*S,.69},.046,Oak);
            Beam({1.01,.323*S,.67},{1.24,.323*S,.70},.055,Dark,ERig::Fixed,7);
            Beam({-.52,.393*S,.56},{.49,.393*S,.56},.065,Pine);
            Beam({-.465,.393*S,.54},{-.465,.393*S,.76},.06,Oak);
            Beam({-.53,.393*S,.724},{.49,.393*S,.724},.04,Oak);
            Beam({0,.423*S,.36},{0,.529*S,.36},.36,Dark,ERig::Fixed,12);
            Beam({0,.529*S,.36},{0,.537*S,.36},.31,Oak,ERig::Fixed,12);
            Beam({0,.537*S,.36},{0,.544*S,.36},.254,Dark,ERig::Fixed,12);
            Beam({0,.544*S,.36},{0,.561*S,.36},.111,Iron,ERig::Fixed,8);
            Beam({0,.561*S,.36},{0,.58*S,.36},.064,Brass,ERig::Fixed,8);
        }
        for (int32 I=-2; I<=2; ++I)
            Beam({-.49,.157*I,.414},{.49,.157*I,.414},.078,Oak);
    }
    else if (Kind==Foundation || Kind==Frame)
    {
        for (double Side:{-1.,1.})
        {
            Beam({-4,4*Side,.24},{4,4*Side,.24},.25,0xe6c194);
            Beam({4*Side,-4,.24},{4*Side,4,.24},.25,0xba8c69);
            if (Kind==Foundation) continue;
            Beam({-4,4*Side,4.6},{4,4*Side,4.6},.168,Oak);
            Beam({4*Side,-4,4.8},{4*Side,4,4.8},.168,Pine);
            Beam({4,-4*Side,4.79},{0,0,7.12},.151,Pine);
            Beam({-4,-4*Side,4.79},{0,0,7.12},.151,Pine);
            for (int32 I=-1; I<=1; ++I)
            {
                Beam({4.*I,4*Side,.42},{4.*I,4*Side,4.61},.15,Oak);
                Beam({4.*I,4*Side,.43},{4.*I,4*Side,.89},.18,Dark);
            }
        }
    }
    else if (Kind==Glints)
    {
        for (int32 I=0; I<16; ++I)
        {
            const double A=I*UE_TWO_PI/16;
            const double Radius=5.7+.5*FMath::Sin(I*5.);
            const FVector P(Radius*FMath::Cos(A),Radius*FMath::Sin(A),1.25+(I%5)*1.18);
            const double Width=.19+.045*(I%3);
            Beam(P,P+FVector(0,0,.58),Width,Silk,ERig::Fixed,4,.01);
            Beam(P,P-FVector(0,0,.46),Width,Brass,ERig::Fixed,4,.01);
        }
    }
    else if (Kind==CompletionRing)
    {
        // A thin gilded wave starts beneath the building and expands over the lawn.
        for (int32 I=0; I<48; ++I)
        {
            const double A=I*UE_TWO_PI/48, B=(I+1)*UE_TWO_PI/48;
            const FVector P(FMath::Cos(A),FMath::Sin(A),0), Q(FMath::Cos(B),FMath::Sin(B),0);
            Beam(P*5.9+FVector(0,0,.15),Q*5.9+FVector(0,0,.15),.095,Brass);
            Beam(P*5.7+FVector(0,0,.15),Q*5.7+FVector(0,0,.15),.052,Silk);
        }
    }
    else if (Kind==Deck)
    {
        // Gilt spandrels and timber cap bridge the existing diagonal wall.
        for (double S:{-1.,1.})
        {
            Beam({1.37,1.58*S,-2.47},{1.37,1.58*S,-.05},.182,Oak);
            Beam({-1.37,1.58*S,-2.47},{-1.37,1.58*S,-.05},.182,Oak);
            Beam({S*1.41,-1.7,-1.67},{S*1.41,1.7,-.42},.091,Pine);
            Beam({S*1.41,-1.7,-.42},{S*1.41,1.7,-1.67},.091,Oak);
            Beam({S*1.83,-2.06,-.16},{S*1.83,2.06,-.16},.105,Azure);
            Beam({S*1.83,-2.06,-.045},{S*1.83,2.06,-.045},.046,Brass);
        }
        for (int32 I=-7; I<=7; ++I)
            Beam({-1.91,.264*I,-.13},{1.91,.264*I,-.13},.132,I%2 ? Oak : Pine);
    }
}
}

UStaticMesh* SteppeProps::Make(UMaterialInterface* Material,int32 Kind)
{
    FMeshDescription Mesh;
    FStaticMeshAttributes Attr(Mesh);
    Attr.Register();
    const auto Slot=Mesh.CreatePolygonGroup();
    // AddMaterial also sets the UV density required by texture streaming in cooked games.
    auto* Result=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Attr.GetPolygonGroupMaterialSlotNames()[Slot]=Result->AddMaterial(Material);
    auto Positions=Attr.GetVertexPositions();
    auto Colors=Attr.GetVertexInstanceColors();
    auto Normals=Attr.GetVertexInstanceNormals();
    auto Tangents=Attr.GetVertexInstanceTangents();
    auto Signs=Attr.GetVertexInstanceBinormalSigns();
    auto UVs=Attr.GetVertexInstanceUVs();
    UVs.SetNumChannels(1);

    auto Beam=[&](FVector A,FVector B,double Radius,uint32 Color,ERig Rig=ERig::Fixed,int Sides=4,double Tip=0.) {
        const FVector Direction=(B-A).GetSafeNormal();
        const FVector U=(Direction^(FMath::Abs(Direction.Z)>.99 ? FVector::ForwardVector : FVector::UpVector)).GetSafeNormal();
        const FVector V=Direction^U;
        const FVector4f Pigment(FLinearColor(FColor(Color>>16,Color>>8,Color)));
        auto Face=[&](FVector P,FVector Q,FVector R,const FVector* S=nullptr) {
            const FVector3f Normal(((Q-P)^(R-P)).GetSafeNormal()),Tangent((Q-P).GetSafeNormal());
            const FVector Points[]={P,Q,R,S ? *S : R};
            FVertexInstanceID Corners[4];
            const int32 Count=S ? 4 : 3;
            for (int32 I=0; I<Count; ++I)
            {
                auto Vertex=Mesh.CreateVertex();
                Positions[Vertex]=FVector3f(Points[I]*100.);
                auto ID=Mesh.CreateVertexInstance(Vertex);
                Corners[Count-1-I]=ID; // Clockwise in Unreal.
                Normals[ID]=Normal;
                Tangents[ID]=Tangent;
                Signs[ID]=1;
                Colors[ID]=Pigment;
                UVs.Set(ID,0,WorksiteUV(Points[I],Rig));
            }
            Mesh.CreatePolygon(Slot,MakeArrayView(Corners,Count));
        };
        auto Rim=[&](int32 I) {
            if (Sides==4) return (I<2 ? U : -U)+(I==1 || I==2 ? V : -V);
            const double Angle=UE_TWO_PI*I/Sides;
            return U*FMath::Cos(Angle)+V*FMath::Sin(Angle);
        };
        for (int32 I=0; I<Sides; ++I)
        {
            const FVector D=Rim(I),E=Rim((I+1)%Sides);
            const FVector P=A+D*Radius,Q=A+E*Radius,R=B+E*(Tip ? Tip : Radius),S=B+D*(Tip ? Tip : Radius);
            Face(P,Q,R,&S);
            Face(A,Q,P);
            Face(B,S,R);
        }
    };

    MakePropShape(Kind,Beam);
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild=true;
    Params.bCommitMeshDescription=false;
    Params.PerLODOverrides.AddDefaulted_GetRef().bUseFullPrecisionUVs=true;
    return Result->BuildFromMeshDescriptions({&Mesh},Params) ? Result : nullptr;
}

UStaticMeshComponent* SteppeProps::Attach(AStaticMeshActor* Owner,UStaticMeshComponent* Parent,
    FName Tag,UStaticMesh* Mesh,UMaterialInterface* Material)
{
    auto* Part=NewObject<UStaticMeshComponent>(Owner,NAME_None,RF_Transient);
    Part->ComponentTags.Add(Tag);
    Part->SetupAttachment(Parent);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCastShadow(false);
    Part->SetStaticMesh(Mesh);
    if (Material) Part->SetMaterial(0,Material);
    Part->RegisterComponent();
    return Part;
}

UStaticMesh* ASteppeController::WorkProp(int32 Kind)
{
    auto& Prop=WorkProps.FindOrAdd(Kind);
    if (!Prop)
    {
        const int32 Scale=SteppeCity::Catalog[int32(SteppeCity::EBuilding::Headquarters)].ScalePercent;
        Prop=SteppeProps::Make(BuildingMaterials.FindChecked(Scale)->Parent,Kind);
    }
    return Prop.Get();
}

namespace
{
const FName SupplyTag(TEXT("WorkSupplies")), WorkTag(TEXT("Worksite")), FootingTag(TEXT("Footing"));

template<class FVisit>
void VisitWorks(AStaticMeshActor* Building,FVisit Visit)
{
    if (Building->GetStaticMeshComponent()->GetStaticMesh()) Visit(Building->GetStaticMeshComponent());
    for (int32 I=0; I<SteppeCity::TowerCount; ++I)
        if (auto* Tower=SteppeCity::TowerMesh(Building,I)) Visit(Tower);
}
}

void ASteppeController::UpdateWorksite(int32 Plot,UMaterialInstanceDynamic* Palette)
{
    using namespace SteppeCity;
    auto* Building=Buildings[Plot].Get();
    const bool Active=RemainingAt(Plot)>0;
    const bool HadSite=Building->FindComponentByTag<UStaticMeshComponent>(WorkTag)!=nullptr;
    if (!Active && !HadSite) return;
    // Temporary props are children of the same actor as the production mesh.
    // No world lookup or retained actor can duplicate a saved site.
    TInlineComponentArray<UStaticMeshComponent*> Parts(Building);
    for (auto* Part:Parts)
        if (Part->ComponentHasTag(WorkTag) || Part->ComponentHasTag(SupplyTag) ||
            Part->ComponentHasTag(FootingTag)) Part->DestroyComponent();

    VisitWorks(Building,[&](UStaticMeshComponent* Base) {
        Base->SetVisibility(true);
        if (Active) SteppeProps::Attach(Building,Base,WorkTag,WorkProp(SteppeProps::Scaffold),Palette);
        else if (HadSite && bCity && !Building->IsHidden())
        {
            auto& Completion=Workers.Completions.AddDefaulted_GetRef();
            Completion.Started=GetWorld()->GetTimeSeconds();
            Completion.Design=Layout[Plot];
            Completion.Level=LevelAt(Plot);
            Completion.Headquarters=Completion.Design==int32(EBuilding::Headquarters);
            Completion.Glints=SteppeProps::Attach(Building,Base,TEXT("WorkFinish"),WorkProp(SteppeProps::Glints),Palette);
            Completion.Ring=SteppeProps::Attach(Building,Base,TEXT("WorkFinish"),WorkProp(SteppeProps::CompletionRing),Palette);
            Completion.Ring->SetRelativeScale3D(FVector(.65,.65,1.));
            if (Completion.Headquarters)
            {
                Completion.Echo=SteppeProps::Attach(Building,Base,TEXT("WorkFinish"),WorkProp(SteppeProps::CompletionRing),Palette);
                Completion.Echo->SetVisibility(false);
            }
        }
    });
    if (!Active) return;
    if (!Building->GetStaticMeshComponent()->GetStaticMesh())
    {
        // Perimeter watchtowers have scaffolding but no stand-alone supply plot.
        const double Fraction=1.-double(RemainingAt(Plot))/FMath::Max<int64>(1,DurationAt(Plot));
        UpdateWorkStage(Plot,FMath::Clamp(int32(Fraction*4),0,3));
        return;
    }
    const FCost Price=Progress.FindChecked(Plot).DeliveryCost(Layout[Plot]);
    int32 N=0;
    for (int32 R=0; R<ResourceCount; ++R) if (Price[R]>0) ++N;
    int32 Stack=0;
    for (int32 R=0; R<ResourceCount; ++R)
    {
        if (!Price[R]) continue;
        auto* Crate=SteppeProps::Attach(Building,Building->GetStaticMeshComponent(),SupplyTag,WorkProp(R),Palette);
        const double Offset=Stack++-.5*(N-1);
        const double Scale=N>3 ? 1.24 : 1.61;
        Crate->SetRelativeLocation(FVector(-527.+(Stack%2)*34.,Offset*136.,8));
        Crate->SetRelativeScale3D(FVector(Scale));
        Crate->SetRelativeRotation(FRotator(0,Stack%2 ? 67. : 89.,0));
    }
    const double Fraction=1.-double(RemainingAt(Plot))/FMath::Max<int64>(1,DurationAt(Plot));
    UpdateWorkStage(Plot,FMath::Clamp(int32(Fraction*4),0,3));
}

void ASteppeController::UpdateWorkStage(int32 Plot,int32 Stage)
{
    using namespace SteppeCity;
    auto* Building=Buildings[Plot].Get();
    const bool Initial=LevelAt(Plot)==0;
    VisitWorks(Building,[&](UStaticMeshComponent* Base) {
        // Retain the actual actor and final mesh (including bounds for picking).
        // Only initial builds use the foundation and framing in its place.
        const bool Foundation=Initial && Stage<2;
        Base->SetVisibility(!Foundation);
        UStaticMeshComponent* Footing=nullptr;
        for (USceneComponent* Part:Base->GetAttachChildren())
            if (Part->ComponentHasTag(FootingTag)) Footing=CastChecked<UStaticMeshComponent>(Part);
        if (Foundation)
        {
            auto* Mesh=WorkProp(Stage==0 ? SteppeProps::Foundation : SteppeProps::Frame);
            if (Footing) Footing->SetStaticMesh(Mesh);
            else SteppeProps::Attach(Building,Base,FootingTag,Mesh,Base->GetMaterial(0));
        }
        else if (Footing) Footing->DestroyComponent();
    });
    auto* Work=Cast<UMaterialInstanceDynamic>(Building->GetStaticMeshComponent()->GetMaterial(0));
    if (Work) Work->SetVectorParameterValue(TEXT("PreviewTint"),
        FLinearColor(0,ModelScale(Layout[Plot]),Initial && Stage<3 ? 0.f : 1.f));
}
