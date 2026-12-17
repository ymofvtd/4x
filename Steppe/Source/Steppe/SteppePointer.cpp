#include "SteppeHUD.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Widgets/SWindow.h"

double ASteppeController::DragThreshold() const
{
    const auto* View=GetWorld()->GetGameViewport();
    const auto Window=View ? View->GetWindow() : nullptr;
    const double DPI=Window ? Window->GetDPIScaleFactor() : 1.;
    return FMath::Max(1.,(PointerInput.Touch ? TouchSlop : MouseSlop)*DPI);
}

bool ASteppeHUD::BlocksPan(FVector2D Pixel) const
{
    if (!Map || BackpackActive() || Map->bUpgradeOpen || Ledger.Motion.IsOpen()) return true;
    const auto* Hit=HitTest(Pixel/Scale);
    return Hit && !Hit->World;
}

void ASteppeController::StartPointer(ASteppeHUD& HUD,FVector2D P)
{
    bDrag=true;
    bMoved=false;
    Press=Last=P;
    PressedTime=GetWorld()->GetRealTimeSeconds();
    PointerDistance=0;
    bPressOnUI=HUD.BlocksPan(P);
    const auto* Hit=HUD.HitTest(P/HUD.Scale);
    bHitControl=Hit!=nullptr;
    PressAction=Hit ? Hit->Action : EMapAction::Ignore;
    PressIndex=Hit ? Hit->Index : INDEX_NONE;
    PressedPlot=PressedCorner=INDEX_NONE;
}

void ASteppeController::ReleasePointer(ASteppeHUD& HUD,FVector2D P)
{
    const auto* Hit=HUD.HitTest(P/HUD.Scale);
    if (bPressOnUI)
    {
        if (Hit && Hit->Action==PressAction && Hit->Index==PressIndex) HUD.Tap(P);
        return;
    }
    if (HUD.BlocksPan(P)) return;
    if (bHitControl) Action(PressAction,PressIndex);
    else if (bCity && Preview<0)
    {
        TowerCorner=PressedCorner;
        ShowPlan(INDEX_NONE,PressedPlot);
    }
    else if (!HUD.OverHUD(Press)) HUD.Tap(Press);
}

void ASteppeController::CancelPointer()
{
    bDrag=bMoved=bPressOnUI=bHitControl=false;
    PressedPlot=PressedCorner=PressIndex=INDEX_NONE;
    if (MovingPlot()) ShowPlan(INDEX_NONE,SelectedPlot);
    if (auto* HUD=Cast<ASteppeHUD>(GetHUD()))
    {
        HUD->Bag.bTracking=HUD->Ledger.Tracking=false;
        HUD->Bag.Pressed=INDEX_NONE;
    }
}

void ASteppeController::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    if (bReady) CancelPointer();
    bSuppressTouch=true;
    bPinchZoom=false;
    PinchSpan=0;
    Finger=INDEX_NONE;
    PointerInput={};
}

void ASteppeController::CityZoom(double Wheel,FVector2D P)
{
    CityTarget=FMath::Clamp(CityTarget*FMath::Exp(-.185*Wheel),7.,78.);
    FVector Ray,Dir;
    bZoomToPoint=DeprojectScreenPositionToWorld(P.X,P.Y,Ray,Dir) && Dir.Z<-.01;
    if (bZoomToPoint)
    {
        const FVector Hit=(Ray-Dir*(Ray.Z/Dir.Z)-SteppeCity::Origin)*.01;
        Anchor={Hit.Y,Hit.X};
    }
}

// Sample once, then give the frontmost UI or camera exclusive use of the gesture.
// A pinch owns both fingers until ALL contacts lift, including a staggered release.
void ASteppeController::SamplePointer()
{
    const FVector2D PreviousPixel=PointerInput.Pixel;
    PointerInput={};
    FVector2D Points[2];
    int32 Contacts=0,First=INDEX_NONE;
    for (int32 I=0; I<10 && Contacts<2; ++I)
    {
        bool Down=false;
        FVector2D P;
        GetInputTouchState(ETouchIndex::Type(I),P.X,P.Y,Down);
        if (!Down) continue;
        if (!Contacts) First=I;
        Points[Contacts++]=P;
    }
    auto* HUD=Cast<ASteppeHUD>(GetHUD());
    if (Contacts==2)
    {
        const double Span=FVector2D::Distance(Points[0],Points[1]);
        if (!bSuppressTouch)
        {
            bPinchZoom=HUD && !(bDrag && bPressOnUI) && !CityTraveling() &&
                !HUD->BlocksPan(Points[0]) && !HUD->BlocksPan(Points[1]);
            CancelPointer();
        }
        if (bPinchZoom && Span>1 && PinchSpan>1)
        {
            const FVector2D Mid=(Points[0]+Points[1])*.5;
            const double Delta=FMath::Loge(Span/PinchSpan);
            if (bCity) CityZoom(Delta/.185,Mid);
            else Zoom(Delta/.23,Mid);
        }
        PinchSpan=Span;
        bSuppressTouch=true;
        Finger=INDEX_NONE;
        return;
    }
    if (bSuppressTouch || (Contacts && Finger>=0 && Finger!=First))
    {
        if (!bSuppressTouch) CancelPointer();
        bSuppressTouch=Contacts!=0;
        bPinchZoom=false;
        PinchSpan=0;
        Finger=INDEX_NONE;
        return;
    }
    if (Contacts || Finger>=0)
    {
        PointerInput={Contacts ? Points[0] : PreviousPixel,true,Contacts!=0,Finger<0,!Contacts,true};
        Finger=First;
        return;
    }
    PointerInput.Valid=GetMousePosition(PointerInput.Pixel.X,PointerInput.Pixel.Y);
    PointerInput.Pressed=WasInputKeyJustPressed(EKeys::LeftMouseButton);
    PointerInput.Released=WasInputKeyJustReleased(EKeys::LeftMouseButton);
    PointerInput.Down=IsInputKeyDown(EKeys::LeftMouseButton);
}
