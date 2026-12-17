#include "SteppeGame.h"
#include "SteppeCity.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include <cmath>

namespace
{
// Interpolate in pan/zoom space. A short hop is almost a pure zoom. For a
// distant destination the same arc pulls up to see both places before diving.
void ZoomArc(FMinimalViewInfo& View,FVector From,FVector To,double Range,double T,bool bTerrain)
{
    const double Start=(View.Location-From).Size();
    const double Span=1.6*FVector::Dist2D(From,To);
    const double Length=std::acosh(1.+(Span*Span+FMath::Square(Start-Range))/(2*Start*Range));
    // Ease off the stationary endpoint, keeping momentum through the handoff.
    T=T*T*(2-T);
    double Along=T;
    if (Length>1.e-6)
    {
        const double A=FMath::Sinh((1-T)*Length)/Start;
        const double B=FMath::Sinh(T*Length)/Range;
        Along=B/(A+B);
        Range=FMath::Sinh(Length)/(A+B);
    }
    View.Rotation.Pitch=FMath::Lerp(View.Rotation.Pitch,-51.,T);
    if (bTerrain && Range>Start)
    {
        // Lift out of a valley before sweeping the eye back across the ridge.
        const double Back=FMath::Lerp(Start,Range,Along)*FMath::Cos(FMath::DegreesToRadians(View.Rotation.Pitch));
        View.Rotation.Pitch=-FMath::RadiansToDegrees(FMath::Acos(Back/Range));
    }
    View.Location=FMath::Lerp(From,To,Along)-View.Rotation.Vector()*Range;
}
}

void ASteppeController::RequestCity()
{
    // Reverse in place, including while the camera is still on the first leg.
    bTowardCity=!bTowardCity;
    bDrag=bMoved=bZoomToPoint=false;
    if (CityTrip==1 && !bTowardCity)
    {
        // Choose the exit while the world is hidden. Reversing an unfinished
        // entry still retraces the original flight without a camera cut.
        bSurvey=false;
        Inspected=INDEX_NONE;
        Travel(SteppeCity::Home,SteppeCity::ExteriorRange/FMath::Min(1.,Aspect),true);
        Previous=Focus;
        PrevRange=Distance;
    }
    if (CityTrip==0 && bTowardCity)
    {
        Goal=Focus;
        Target=Distance;
        if (Ground)
        {
            Ground->SetVectorParameterValue(TEXT("Selection"),FLinearColor::Black);
            Ground->SetVectorParameterValue(TEXT("Survey"),FLinearColor::Black);
        }
    }
}

void ASteppeController::AdvanceCityTrip(double Dt)
{
    int32 Width,Height;
    GetViewportSize(Width,Height);
    if (Width>0 && Height>0) Aspect=double(Width)/Height;

    const double Across=FVector2D::Distance(Focus,SteppeCity::Home);
    const double MapTime=.48+.16*FMath::Loge(FMath::Max(1.,(Distance+Across)/130.));
    const double CityTime=.36+.1*FMath::Max(0.,FMath::Loge(SteppeCity::DefaultSpan/CitySpan));
    const double Duration=bCity ? CityTime : MapTime;
    CityTrip=FMath::Clamp(CityTrip+(bTowardCity?.5:-.5)*Dt/Duration,0.,1.);
    // The two scenes are kilometres apart. Cross the gap only at peak haze,
    // even at low frame rates.
    if (bCity!=bTowardCity && (bTowardCity ? CityTrip>=.5 : CityTrip<=.5))
    {
        CityTrip=.5;
        ToggleCity();
        if (PlayerCameraManager) PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    if (CityTrip==0) UpdateMaterial();
    if (PlayerCameraManager)
    {
        const double Seconds=FMath::Abs(2*CityTrip-1)*Duration;
        if (Seconds<.13)
            PlayerCameraManager->SetManualCameraFade(1.-FMath::SmoothStep(0.,.13,Seconds),
                FLinearColor(.69f,.75f,.64f),false);
        else PlayerCameraManager->StopCameraFade();
    }
}

void ASteppeController::TravelCamera(FMinimalViewInfo& View) const
{
    if (bCity)
    {
        const FVector From=View.Location+View.Rotation.Vector()*(100.*CitySpan/(2*SteppeCity::CitySlope));
        const FVector To=SteppeCity::Origin+FVector(SteppeCity::Centre.Y,SteppeCity::Centre.X,0)*100.;
        const double Wide=FMath::Max(1.48*SteppeCity::DefaultSpan*FMath::Max(1.,1.52/Aspect),CitySpan*1.32);
        ZoomArc(View,From,To,100.*Wide/(2*SteppeCity::CitySlope),2*(1-CityTrip),false);
    }
    else
    {
        const double Overview=FMath::Clamp((Distance-365)/(Limit-365),0.,1.);
        const FVector From=FVector(Focus.Y,Focus.X,(Grid.Height(Focus)+1)*(1-Overview))*100.;
        const FVector To=Grid.World(SteppeCity::Home,4.5);
        const double T=CityTrip*2;
        ZoomArc(View,From,To,2350.,T,true);
        const double Fov=FMath::RadiansToDegrees(2*FMath::Atan(SteppeCity::CitySlope*Aspect));
        View.FOV=FMath::Lerp(double(View.FOV),Fov,FMath::SmoothStep(0.,1.,T));
    }
}
