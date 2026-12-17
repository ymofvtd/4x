#include "SteppeGame.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace
{
// Use the same model metres, palette and UV0 animation channels as the city kit
// (Tools/Sites/activity.py and CityMotion.hlsl). The whole crew is one draw per
// active plot. The shader offsets its motion by world position.
enum class ERig { Fixed, Lift, Swing };

FVector2f WorksiteUV(FVector P,ERig Rig)
{
    // Keep the top of the rope pinned to the gantry as the sling travels.
    if (Rig==ERig::Lift) return {75.5f,P.Z>4.5 ? 0.f : 1.2f};
    // Swing both sleeves and the mallet about the carpenter's shoulders.
    if (Rig==ERig::Swing) return {66.5f+float(P.Y+3.35)/16,float(P.Z-3.48)};
    return {30.5f,0};
}

UStaticMesh* MakeWorksite(UMaterialInterface* Material)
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

    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild=true;
    Params.bCommitMeshDescription=false;
    Params.PerLODOverrides.AddDefaulted_GetRef().bUseFullPrecisionUVs=true;
    return Result->BuildFromMeshDescriptions({&Mesh},Params) ? Result : nullptr;
}
}

void ASteppeController::UpdateWorksite(AStaticMeshActor* Building,UMaterialInstanceDynamic* Palette,bool Active)
{
    static const FName Tag(TEXT("Worksite"));
    auto* Site=Building->FindComponentByTag<UStaticMeshComponent>(Tag);
    if (!Active)
    {
        if (Site) Site->DestroyComponent();
        return;
    }
    if (Site) return;
    if (!WorksiteMesh) WorksiteMesh=MakeWorksite(Palette->Parent);
    if (!WorksiteMesh) return;
    // The building owns the site, so moving, hiding or removing a plot also
    // moves, hides or removes all its temporary equipment.
    Site=NewObject<UStaticMeshComponent>(Building,NAME_None,RF_Transient);
    Site->ComponentTags.Add(Tag);
    Site->SetupAttachment(Building->GetStaticMeshComponent());
    Site->SetMobility(EComponentMobility::Movable);
    Site->SetCanEverAffectNavigation(false);
    Site->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Site->SetCastShadow(false);
    Site->SetStaticMesh(WorksiteMesh);
    Site->SetMaterial(0,Palette);
    Site->RegisterComponent();
}
