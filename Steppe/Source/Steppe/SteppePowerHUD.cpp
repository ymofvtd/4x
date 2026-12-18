#include "SteppeHUD.h"
#include "SteppeFormat.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "CanvasTypes.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

// A soft plucked fifth, with a resolving flourish for headquarters progression.
void ASteppeHUD::Chime(bool Reward,bool Headquarters)
{
    if (!GetWorld()->AllowAudioPlayback() || !GetWorld()->GetAudioDevice()) return;
    constexpr int32 Rate=24000;
    const float Length=Headquarters ? 1.1f : Reward ? .52f : .11f;
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=Length;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(int32(Rate*Length));
    auto Note=[](double T,double Hz,double Decay) {
        if (T<0) return 0.;
        const double A=2*UE_DOUBLE_PI*Hz*T;
        return FMath::Min(1.,T*320)*FMath::Exp(-Decay*T)*(FMath::Sin(A)+.21*FMath::Sin(2.01*A));
    };
    for (int32 I=0; I<Samples.Num(); ++I)
    {
        const double T=double(I)/Rate;
        if (Headquarters)
            Samples[I]=int16(4300*(Note(T,392.,6)+Note(T-.09,523.25,7)+Note(T-.20,659.25,8)+
                Note(T-.32,784.,9)+.5*Note(T-.32,1046.5,10)));
        else Samples[I]=int16(Reward ? 5000*(Note(T,523.25,10)+Note(T-.09,784.,11)) : 3100*Note(T,659.,47));
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    if (auto* Voice=UGameplayStatics::SpawnSound2D(this,Wave)) Voice->FadeOut(Length,0.f);
}

void ASteppeHUD::ActionFaceAt(FVector2D P,double Width,double Height,SteppeCity::EActionColor Style,
    const FString& Text,double Size,SteppeUI::FTrim Mark,bool Raised,bool Focused)
{
    using namespace SteppeUI;
    using SteppeCity::EActionColor;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    const bool Enabled=Style!=EActionColor::Disabled;
    const bool Hover=Enabled && CityHover(P,Width,Height);
    const bool Pressed=Hover && Map->PointerInput.Down && !Map->bMoved;
    const bool Bright=Style==EActionColor::Obtain || Style==EActionColor::Collect ||
        Style==EActionColor::Speed || Style==EActionColor::Build;
    const uint32 Ink=Bright ? 0x14242a : Ivory;
    const FLinearColor Face=SteppeCity::ActionColor(Style)*(Pressed?.76f:Hover?1.18f:Bright?1.06f:.78f);
    if (Pressed) P.Y+=2;
    if (Raised)
    {
        Art.Slice(Jade,P.X-Width*.5,P.Y-Height*.5,Width,Height,15);
        Art.Slice(ActionFace,P.X-Width*.5+4,P.Y-Height*.5+4,Width-8,Height-12,11,Face);
        P.Y-=2;
    }
    else
    {
        const double Cap=FMath::Min(13.,Height*.38);
        Art.Slice(SoftFace,P.X-Width*.5-2,P.Y-Height*.5-2,Width+4,Height+(Pressed?4:6),Cap,
            Focused || Hover ? FLinearColor(1,.63f,.18f) : FLinearColor(.03f,.025f,.02f,.75f));
        Art.Slice(SoftFace,P.X-Width*.5-1,P.Y-Height*.5-1,Width+2,Height+2,Cap,Face);
    }
    const double Icon=Mark.W>0 ? FMath::Min(Size*1.43,Height*.72) : 0.;
    const double Gap=Icon ? 7 : 0;
    const double Limit=FMath::Max(1.,Width-Icon-Gap-16);
    const double Caption=FMath::Min(Limit,LabelWidth(Text,Size));
    if (Icon)
        Art.Draw(Mark,P.X-(Caption+Icon+Gap)*.5,P.Y-Icon*.5,Icon,Icon,
            Bright ? FLinearColor(.012f,.025f,.03f) : FLinearColor(1.f,.91f,.72f));
    Label(Text,P+FVector2D((Icon+Gap)*.5,0),Size,Ink,true,Limit);
}

void ASteppeHUD::PowerPreview(FVector2D P,double Width,int32 Plan,int32 Level,double Size)
{
    using namespace SteppeCity;
    using namespace SteppeUI;
    const auto& Design=Catalog[Plan];
    const int64 Current=Design.PowerAt(Level);
    const bool Last=Level==Design.MaxLevel;
    const int64 Next=Last ? Current : Design.PowerAt(Level+1);
    const FString Gain=Last ? FString() : TEXT("+")+Exact(Next-Current);
    const double Side=Size*1.7;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    const double Left=P.X-Width*.5;
    Art.Draw(Tamga,Left,P.Y-Side*.5,Side,Side);
    const double X=Left+Side+7;
    const double Span=Width-Side-7;
    if (Last)
    {
        Label(FString(Local(TEXT("Max power   "),TEXT("Дээд хүч чадал   ")))+Exact(Current),{X,P.Y},Size,TextInk,false,Span);
        return;
    }
    const double Cell=(Span-42)/3;
    Label(Exact(Current),{X+Cell*.5,P.Y},Size,TextInk,true,Cell);
    Art.Draw(NextLevel,X+Cell+4,P.Y-7,23,14);
    Label(Exact(Next),{X+31+Cell*1.5,P.Y},Size,TextInk,true,Cell);
    Label(Gain,{X+42+Cell*2.5,P.Y},Size,Green,true,Cell);
}

int64 ASteppeHUD::FPowerDisplay::At(double Time) const
{
    const double T=FMath::SmoothStep(0.,.86,Time-Changed);
    return T>=1 ? To : From+FMath::RoundToInt64(double(To-From)*T);
}

void ASteppeHUD::PowerChange(int64 NewValue,double Time)
{
    auto& Display=PowerDisplay;
    if (Display.Epoch!=Map->PowerEpoch())
    {
        Display={};
        Display.Epoch=Map->PowerEpoch();
        Display.From=Display.To=NewValue;
    }
    else if (NewValue!=Display.To)
    {
        Display.From=Display.At(Time);
        Display.Gain=(Time-Display.Changed<.86 ? Display.Gain : 0)+NewValue-Display.To;
        Display.To=NewValue;
        Display.Changed=Time;
        if (Display.Gain>0)
        {
            bool Headquarters=false;
            for (const auto& Effect:Map->Workers.Completions)
                Headquarters|=Effect.Headquarters && Time-Effect.Started<.25;
            Chime(true,Headquarters);
        }
    }
}

void ASteppeHUD::DrawPowerBadge(double Field)
{
    using namespace SteppeUI;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    const double Time=GetWorld()->GetTimeSeconds();
    PowerChange(Map->Power(),Time);
    const double Age=Time-PowerDisplay.Changed;
    const double Flare=Age<1 ? FMath::Sin(UE_DOUBLE_PI*Age) : 0.;
    const double Y=Map->bCity && Field<710 ? 103. : 41.;
    const FVector2D P(120,Y);
    const bool Hover=CityHover(P,224,66);
    Art.Flat(P+FVector2D(9,2),196,56,0x68421e);
    Art.Flat(P+FVector2D(9,0),196,56,0x0d3547,Hover);
    const FVector2D Seal(45,Y);
    const double Side=65+Flare*4;
    if (Flare>0) Disc(Seal,Side*.53,0xffdf77,32);
    Art.Draw(Tamga,Seal.X-Side*.5,Seal.Y-Side*.5,Side,Side);
    const FString Title=Local(TEXT("Power"),TEXT("Хүч чадал"));
    Label(Title,{149,Y-13},16,0xffd280,true,136);
    Label(SteppeCity::Exact(PowerDisplay.At(Time)),{151,Y+10},24,Ivory,true,132,true);
    Button(P,224,66,EMapAction::Power);
    if (PowerDisplay.Gain && Age<1.24)
    {
        const bool Up=PowerDisplay.Gain>0;
        TGuardValue<float> Fade(Canvas->Canvas->AlphaModulate,1-FMath::SmoothStep(.84,1.24,Age));
        const FString Text=Title+(Up?TEXT("  +"):TEXT("  "))+SteppeCity::Exact(PowerDisplay.Gain);
        Label(Text,{155,Y+84-34*Age},23,Up ? 0xffdb64 : 0xffaa89,true,288,true);
    }
}
