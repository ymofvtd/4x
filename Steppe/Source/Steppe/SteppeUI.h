#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "GameFramework/HUD.h"

namespace SteppeUI
{
inline constexpr uint32 TextInk=0x412510, Bronze=0x794014, Ochre=0xb17835, Green=0x205c32;
inline constexpr uint32 Ivory=0xfff5de, Warning=0x922b16, Scrim=0x1c130d;
inline const FLinearColor Lit(1.38f,1.38f,1.38f);


// Coordinates in the 512-unit UpgradeTrim.svg. Keep the caps of each nine-slice
// at their design size, even on the wide requirement rows and the short Go button.
struct FTrim
{
    double X,Y,W,H;
};
constexpr FTrim Rim{0,0,128,128}, Banner{136,0,240,84}, InfoMark{384,0,60,60};
constexpr FTrim SoftFace{0,334,80,60}, FastForward{90,336,40,40}, Pointer{144,336,32,24};
constexpr FTrim CheckMark{448,0,56,56}, NextLevel{440,64,64,40}, Chevrons{384,72,40,40};
constexpr FTrim ParchmentCard{0,136,128,104}, ShortageCard{136,136,128,104};
constexpr FTrim Knot{272,136,96,96}, Corner{392,136,112,84}, Finial{272,88,40,40};
constexpr FTrim Jade{0,248,144,72}, DisabledButton{152,248,144,72}, Shade{312,248,192,192};
constexpr FTrim Tamga{0,400,108,108}, StatsMark{116,404,40,40}, Parcel{164,404,40,40};
constexpr FTrim Cross{212,404,40,40}, TickMark{260,404,40,40}, ActionFace{116,452,124,56};

struct FUpgradeArt
{
    AHUD& HUD;
    UTexture2D* Sheet;
    double Scale;

    void Draw(FTrim UV,double X,double Y,double W,double H,FLinearColor Tint=FLinearColor::White) const
    {
        HUD.DrawTexture(Sheet,X*Scale,Y*Scale,W*Scale,H*Scale,UV.X/512,UV.Y/512,UV.W/512,UV.H/512,Tint);
    }

    void Slice(FTrim UV,double X,double Y,double W,double H,double Cap,FLinearColor Tint=FLinearColor::White) const
    {
        const double U[]={0,Cap,UV.W-Cap,UV.W},V[]={0,Cap,UV.H-Cap,UV.H};
        const double DX[]={0,Cap,W-Cap,W},DY[]={0,Cap,H-Cap,H};
        for (int32 J=0; J<3; ++J)
            for (int32 I=0; I<3; ++I)
                Draw({UV.X+U[I],UV.Y+V[J],U[I+1]-U[I],V[J+1]-V[J]},
                    X+DX[I],Y+DY[J],DX[I+1]-DX[I],DY[J+1]-DY[J],Tint);
    }

    void Action(FVector2D P,double Width,double Height,bool Enabled,bool Hover) const
    {
        Slice(Enabled ? Jade : DisabledButton,P.X-Width*.5,P.Y-Height*.5,Width,Height,15,
            Enabled && Hover ? Lit : FLinearColor::White);
    }

    void Flat(FVector2D P,double Width,double Height,uint32 Color,bool Hover=false) const
    {
        FLinearColor Fill=FLinearColor::FromSRGBColor(FColor(Color>>16,Color>>8,Color,255));
        if (Hover) Fill*=Lit;
        Slice(SoftFace,P.X-Width*.5-2,P.Y-Height*.5-2,Width+4,Height+4,14,Fill);
    }
};

// Negative at the start, then a small overshoot before settling at zero.
inline double OpeningOffset(double Elapsed)
{
    const double T=FMath::Clamp(Elapsed/.22,0.,1.)-1.;
    return T*T*(2.35*T+1.35);
}

// Popups keep their last presentation while exiting. Their actions have
// already closed, so a second tap cannot submit the same order twice.
struct FPopupMotion
{
    double Opened=-1,Closed=-1;
    bool IsOpen() const { return Opened>=0 && Closed<0; }
    void Show(double Now) { Opened=Now; Closed=-1; }
    void Hide(double Now) { if (IsOpen()) Closed=Now; }
    bool Visible(double Now) const { return Opened>=0 && (Closed<0 || Now-Closed<.16); }
    double Exit(double Now) const { return Closed<0 ? 0. : FMath::SmoothStep(0.,.16,Now-Closed); }
    double Offset(double Now,double Delay=0) const
    {
        return FMath::Lerp(OpeningOffset((Closed<0 ? Now : Closed)-Opened-Delay),-1.,Exit(Now));
    }
    float Opacity(double Now) const { return 1.-Exit(Now); }
    float ScrimOpacity(double Now) const { return .71*FMath::SmoothStep(0.,.16,Now-Opened); }
};
}
