#include "SteppeUI.h"
#include "SteppeHUD.h"

// Shared by the upgrade preview, inventory, speedups, confirmations and world nodes.
void ASteppeHUD::PaperWindow(FVector2D Origin,double Width,double Height,const FString& Title,
    EMapAction Outside,int32 OutsideIndex,double Footer)
{
    using namespace SteppeUI;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    const double L=Origin.X,T=Origin.Y,C=L+Width*.5,R=L+Width,B=T+Height;
    const double RuleWidth=FMath::Max(1.5,1./Scale);
    const bool Compact=Width<600;
    const double Size=Compact ? .68 : Width<760 ? .85 : 1.;
    const double HeaderY=T+10+39*Size;
    if (Outside!=EMapAction::Ignore)
    {
        // Only the exposed backdrop dismisses the window. The paper absorbs blank taps.
        Button({W*.5,T*.5},W,T,Outside,OutsideIndex);
        Button({W*.5,(H+B)*.5},W,H-B,Outside,OutsideIndex);
        Button({L*.5,(T+B)*.5},L,Height,Outside,OutsideIndex);
        Button({(R+W)*.5,(T+B)*.5},W-R,Height,Outside,OutsideIndex);
        Button({C,(T+B)*.5},Width,Height,EMapAction::Ignore);
    }
    Art.Slice(Rim,L,T+6,Width,Height,27,FLinearColor(0,0,0,.45f));

    // Leave the illustrated hillside under the portrait and keep the footer clear.
    const FLinearColor Paper(1.f,1.045f,1.14f);
    if (Footer>0)
    {
        const double Margin=Footer-91;
        DrawTexture(UpgradeParchment,(L+10)*Scale,(T+10)*Scale,(Width-20)*Scale,(Margin-T-10)*Scale,0,0,1,.82f,Paper);
        DrawTexture(UpgradeParchment,(L+10)*Scale,Margin*Scale,(Width-20)*Scale,(B-10-Margin)*Scale,0,.82f,1,.18f,Paper);
    }
    else
    {
        // Use the unpainted part of the same sheet behind narrow lists and text.
        const float U=Width<760 ? .4f : 0.f;
        DrawTexture(UpgradeParchment,(L+10)*Scale,(T+10)*Scale,(Width-20)*Scale,(Height-20)*Scale,U,0,1-U,1,Paper);
    }
    Art.Draw(Banner,L+10,T+10,Width-20,84*Size);
    const FLinearColor Stamp(.25f,.087f,.009f,.059f);
    const double Step=72*Size;
    for (int32 I=0; (I+.5)*Step<Width*.5-10; ++I)
    {
        Art.Draw(Knot,C+I*Step-Step*.5,T+11,Step,Step,Stamp);
        if (I) Art.Draw(Knot,C-I*Step-Step*.5,T+11,Step,Step,Stamp);
    }
    if (Footer>0)
    {
        for (int32 I=-5; I<=5; ++I)
            Art.Draw(Knot,C+I*94-47,Footer+1,94,94,Stamp);
        Box(L+30,Footer,Width-60,RuleWidth,Ochre);
        Art.Draw(Finial,C-16,Footer-15,32,32);
    }
    Art.Slice(Rim,L,T,Width,Height,27);
    const double CornerWidth=Compact ? 34 : 88*Size;
    Art.Draw(Corner,L+11,T+11,CornerWidth,CornerWidth*.75);
    Art.Draw({Corner.X+Corner.W,Corner.Y,-Corner.W,Corner.H},R-11-CornerWidth,T+11,CornerWidth,CornerWidth*.75);

    const double TitleSize=34*Size;
    const double Span=Width*.5-(Compact ? 52 : Width<760 ? 125 : 172);
    const double Limit=2*Span-(Compact ? 0 : 106);
    const double TitleEdge=FMath::Min(Limit,LabelWidth(Title,TitleSize))*.5+30*Size;
    const double LineEnd=FMath::Min(Span,TitleEdge+100);
    if (LineEnd>TitleEdge+10 && (Compact || Width>=760))
        for (double D:{-1.,1.})
        {
            const double Tip=C+D*TitleEdge;
            Box(D<0 ? C-LineEnd : Tip,HeaderY-1,LineEnd-TitleEdge,RuleWidth,Ochre);
            Art.Draw(Finial,Tip-14*Size,HeaderY-14*Size,28*Size,28*Size);
        }
    Label(Title,{C,HeaderY},TitleSize,TextInk,true,Limit);
}
