#include "SteppeHUD.h"
#include "SteppeWatchtower.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "CanvasTypes.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"

void ASteppeHUD::DrawCompletion()
{
    using namespace SteppeCity;
    using namespace SteppeUI;
    const double Now=GetWorld()->GetTimeSeconds();
    TGuardValue<double> CityScale(Scale,SteppeCity::Scale(Canvas->SizeX,Canvas->SizeY));
    const double Field=Canvas->SizeX/Scale-(Map->bCatalog ? PanelWidth : 0.);
    const double HeightLimit=Canvas->SizeY/Scale;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    for (const auto& Effect:Map->Workers.Completions)
    {
        if (Effect.Level<2 || !Effect.Glints.IsValid()) continue;
        const double T=(Now-Effect.Started)/Effect.Duration();
        if (T<0. || T>=1.) continue;
        const auto* Base=Effect.Glints->GetAttachParent();
        if (!Base) continue;
        // All four watchtowers celebrate, with a level plaque over the selected corner.
        if (Effect.Design==int32(EBuilding::Watchtower) &&
            Base!=TowerMesh(Cast<AStaticMeshActor>(Base->GetOwner()),Map->TowerCorner)) continue;

        FVector Roof=Base->GetComponentLocation();
        Roof.Z=Base->Bounds.Origin.Z+Base->Bounds.BoxExtent.Z;
        FVector2D Anchor;
        if (!Map->ProjectWorldLocationToScreen(Roof,Anchor)) continue;
        Anchor/=Scale;
        if (Anchor.X<0. || Anchor.X>Field || Anchor.Y<0. || Anchor.Y>HeightLimit) continue;
        const double Width=Effect.Headquarters ? 244. : 136.;
        const double Height=Effect.Headquarters ? 54. : 34.;
        const double Rise=24.*FMath::SmoothStep(0.,1.,T);
        const FVector2D P(FMath::Clamp(Anchor.X,Width*.5+5.,Field-Width*.5-5.),
            FMath::Max(88.,Anchor.Y-84.-Rise));
        const float Opacity=FMath::SmoothStep(0.,.09,T)*(1.-FMath::SmoothStep(.65,1.,T));
        TGuardValue<float> Fade(Canvas->Canvas->AlphaModulate,Opacity);
        Art.Flat(P,Width+4,Height+4,0xb57d29);
        Art.Flat(P,Width,Height,0x16374a);
        const double Icon=Effect.Headquarters ? 32. : 23.;
        Art.Draw(Chevrons,P.X-Width*.5+10.,P.Y-Icon*.5,Icon,Icon,FLinearColor(1.0f,.83f,.39f));
        const double TextX=P.X+Icon*.5+4.;
        const FString Level=FString(Local(TEXT("Level "),TEXT("Түвшин ")))+LexToString(Effect.Level);
        if (Effect.Headquarters)
        {
            Label(Local(TEXT("Headquarters upgraded"),TEXT("Ноёны өргөө сайжирлаа")),{TextX,P.Y-10.},16,Ivory,true,Width-Icon-22.);
            Label(Level,{TextX,P.Y+11.},22,0xffd782,true,Width-Icon-22.);
        }
        else Label(Level,{TextX,P.Y},19,0xffd782,true,Width-Icon-22.);
    }
}
