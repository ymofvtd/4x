#include "SteppeHUD.h"
#include "SteppeFormat.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

void ASteppeHUD::OpenReplenish(int32 Design,int32 Plot)
{
    if (Map && Map->bCity)
        OpenQuickUse({Design,Plot<0 ? 1 : Map->LevelAt(Plot)+1,Plot,{}});
}

void ASteppeHUD::OpenQuickUse(SteppeCity::FItemTarget Target)
{
    Quick.Target=Target;
    Quick.Batch=Map->SuggestItems(Target);
    Quick.Revision=Map->Revision();
    Quick.CheckedAt=Map->Now();
    Quick.Transaction=FGuid::NewGuid();
    Quick.Motion.Show(GetWorld()->GetTimeSeconds());
    Bag.bEditing=Bag.bTracking=false;
    Bag.Pressed=INDEX_NONE;
}

void ASteppeHUD::QuickTap(int32 Index)
{
    using namespace SatchelUI;
    if (!Quick.Motion.IsOpen()) return;
    const auto& Target=Quick.Target;
    const bool Speed=Target.Job.IsValid();
    if (Index==Accept)
    {
        if (!Map->ApplyItems(Target,Quick.Batch,Quick.Revision,Quick.Transaction)) return;
        // Opening packs never pays the building cost. Resume the requested
        // placement or leave the same upgrade preview open for the player.
        if (!Speed && Target.Plot<0 && Map->InspectedPlan==Target.Design)
            Map->Action(EMapAction::Preview,Target.Design);
    }
    else if (Index==Manual)
    {
        if (Speed) BrowseSpeedups(Target.Job);
        else for (int32 R=0; R<SteppeCity::ResourceCount; ++R)
            if (Quick.Batch.Needed[R]) { OpenPacks(R); break; }
    }
    else if (Index!=Decline && Index!=Dismiss) return;
    Bag.bTracking=false;
    Quick.Motion.Hide(GetWorld()->GetTimeSeconds());
}

void ASteppeHUD::DrawQuickUse()
{
    using namespace SteppeCity;
    using namespace SteppeUI;
    using namespace SatchelUI;
    const double Now=GetWorld()->GetTimeSeconds();
    if (!Quick.Motion.Visible(Now)) return;
    const auto& Target=Quick.Target;
    const bool Speed=Target.Job.IsValid();
    const auto& Plan=Catalog[Target.Design];
    // The economy ticks in whole seconds. Replan sooner on a discrete transaction.
    if (Quick.Motion.IsOpen() && (Quick.CheckedAt!=Map->Now() || Quick.Revision!=Map->Revision()))
    {
        Quick.CheckedAt=Map->Now();
        const auto Live=Map->SuggestItems(Target);
        bool Needed=false;
        for (int64 N:Live.Needed) Needed|=N>0;
        if (!Needed) QuickTap(Decline);
        else
        {
            if (!Live.SameItems(Quick.Batch) || Quick.Revision!=Map->Revision())
            {
                // A finger already down on Confirm only authorizes the old list.
                if (Bag.Pressed==Accept) Bag.Pressed=INDEX_NONE;
                Quick.Transaction=FGuid::NewGuid();
            }
            Quick.Batch=Live;
            Quick.Revision=Map->Revision();
        }
    }
    const auto& Batch=Quick.Batch;
    Hits.Reset();
    Bag.ListBounds.Init();
    Bag.ScrollTrack.Init();
    TGuardValue<bool> Hover(bHoverEnabled,bHoverEnabled && Quick.Motion.IsOpen());
    TGuardValue<float> Fade(Canvas->Canvas->AlphaModulate,Quick.Motion.Opacity(Now));

    int32 RowCount=0,Stacks=0;
    for (int64 N:Batch.Needed) RowCount+=N>0;
    for (int64 N:Batch.Quantity) Stacks+=N>0;
    if (Speed) RowCount=FMath::Max(1,(Stacks+2)/3);
    const double Width=736,RowH=Speed ? 78 : 92;
    const double Top=Speed ? 208 : 164;
    const double Height=Top+RowCount*RowH+136;
    const double PixelsX=Canvas->SizeX,PixelsY=Canvas->SizeY;
    if (PixelsX<1 || PixelsY<1) return;
    Mouse*=Scale;
    Scale=FMath::Min3(PixelsX/(Width+36),PixelsY/(Height+36),PixelsY/820.)*(1+.13*Quick.Motion.Offset(Now));
    Mouse/=Scale;
    W=PixelsX/Scale;
    H=PixelsY/Scale;
    const double C=W*.5,L=C-Width*.5,T=(H-Height)*.5;
    const double X=L+34,Wide=Width-68;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    Box(0,0,W,H,Scrim,Quick.Motion.ScrimOpacity(Now));
    PaperWindow({L,T},Width,Height,Speed ? Local(TEXT("Speed up"),TEXT("Хурдасгах")) :
        Local(TEXT("Replenish resources"),TEXT("Нөөц нөхөх")),EMapAction::Backpack,Decline);
    BuildingArt({X+36,T+121},Target.Design,72);
    const FString Name=FString(Local(Plan.Name,Plan.Mongolian))+
        Local(TEXT("   ·   Level "),TEXT("   ·   Түвшин "))+LexToString(Target.Level);
    Label(Name,{X+86,T+119},23,TextInk,false,Wide-92);

    FString Note;
    uint32 NoteColor=Bronze;
    if (Speed)
    {
        const int64 Left=Batch.Needed[ResourceCount],Value=Batch.Added[ResourceCount];
        const int64 After=FMath::Max<int64>(0,Left-Value);
        const FString Result=After ? Countdown(After,Mongolian) : Local(TEXT("Finishes now"),TEXT("Одоо дуусна"));
        Label(Countdown(Left,Mongolian),{C-Wide*.26,T+169},21,TextInk,true,Wide*.45);
        Art.Draw(NextLevel,C-22,T+156,44,27);
        Label(Result,{C+Wide*.26,T+169},21,Green,true,Wide*.45);
        ProgressLine({X,T+190},Wide,1.-double(Left)/FMath::Max<int64>(1,Map->DurationAt(Map->FindJob(Target.Job))),true);
        int32 N=0;
        for (int32 I=ItemCount-1; I>=0; --I)
        {
            if (!Batch.Quantity[I]) continue;
            // Distribute cards evenly, including the last row of a mixed stack.
            const int32 Across=FMath::DivideAndRoundUp(Stacks,RowCount);
            const int32 Row=N/Across;
            const int32 OnRow=FMath::Min(Across,Stacks-Row*Across);
            const double CellW=(Wide+10)/OnRow-10;
            const double Start=X+(N%Across)*(CellW+10),Y=T+Top+Row*RowH;
            const double Inset=FMath::Max(0.,(CellW-180)*.5);
            Art.Slice(ParchmentCard,Start,Y,CellW,RowH-8,15);
            ItemIcon({Start+Inset+35,Y+34},ResourceCount,48);
            Label(Exact(Batch.Quantity[I])+TEXT(" x ")+DurationText(Items[I].Seconds,Mongolian),
                {Start+Inset+64,Y+34},21,TextInk,false,CellW-Inset-79);
            ++N;
        }
        if (!Stacks)
        {
            ItemIcon({C-160,T+Top+33},ResourceCount,52);
            Label(Local(TEXT("No speedups in your backpack"),TEXT("Үүргэвчинд хурдасгуур алга")),
                {C+28,T+Top+33},19,Warning,true,308);
            Note=Local(TEXT("Upgrade your headquarters to earn speedups."),TEXT("Ноёны өргөөг сайжруулж хурдасгуур авна уу."));
        }
        else
        {
            Note=FString(Local(TEXT("Total   "),TEXT("Нийт   ")))+DurationText(Value,Mongolian);
            if (Value>Left)
            {
                Note+=TEXT("   ·   ")+DurationText(Value-Left,Mongolian)+Local(TEXT(" unused"),TEXT(" илүүдэнэ"));
                NoteColor=Warning;
            }
        }
    }
    else
    {
        int32 N=0;
        for (int32 R=0; R<ResourceCount; ++R)
        {
            const int64 Need=Batch.Needed[R],Add=Batch.Added[R];
            if (!Need) continue;
            const double Y=T+Top+RowH*N++;
            Art.Slice(Add<Need ? ShortageCard : ParchmentCard,X,Y,Wide,RowH-8,15);
            ItemIcon({X+42,Y+41},R,61);
            Label(Local(Resources[R].Name,Resources[R].Mongolian),{X+84,Y+24},20,TextInk,false,147);
            Label(FString(Local(TEXT("Need  "),TEXT("Дутуу  ")))+Exact(Need),{X+235,Y+24},18,Bronze,false,206);
            Label(TEXT("+")+Exact(Add),{X+Wide-112,Y+24},20,Add<Need ? Warning : Green,true,191);
            FString Mix;
            for (int32 I=ItemCount-1; I>=0; --I)
            {
                if (int32(Items[I].Resource)!=R || !Batch.Quantity[I]) continue;
                if (!Mix.IsEmpty()) Mix+=TEXT("   ·   ");
                Mix+=Exact(Batch.Quantity[I])+TEXT(" x ")+Exact(Items[I].Amount);
            }
            if (Mix.IsEmpty()) Mix=Local(TEXT("No packs in your backpack"),TEXT("Үүргэвчинд энэ нөөцийн багц алга"));
            Label(Mix,{X+84,Y+56},17,Add ? TextInk : Warning,false,Wide-105);
        }
        Note=Batch.Ready ? Local(TEXT("Extra resources stay in your wallet."),TEXT("Илүү гарсан нөөцийг дараа ашиглаж болно.")) :
            Local(TEXT("You need more packs. No packs will be opened."),TEXT("Багц дутуу байна. Одоогоор багц задлахгүй."));
        if (!Batch.Ready) NoteColor=Warning;
    }

    const double Bottom=T+Height;
    Label(Note,{C,Bottom-113},18,NoteColor,true,Wide);
    Box(X,Bottom-89,Wide,1.5,Ochre);
    Art.Draw(Finial,C-15,Bottom-103,30,30);
    const double Y=Bottom-51;
    BagButton({X+92,Y},184,52,Decline,Local(TEXT("Cancel"),TEXT("Болих")));
    BagButton({C-15,Y},220,52,Manual,Speed ? Local(TEXT("Choose items"),TEXT("Өөрөө сонгох")) :
        Local(TEXT("Backpack"),TEXT("Үүргэвч")));
    BagButton({X+Wide-107,Y},214,52,Accept,Local(TEXT("Confirm"),TEXT("Батлах")),Batch.Ready,true);
    if (!Quick.Motion.IsOpen()) Hits.Reset();
}
