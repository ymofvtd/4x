#include "SteppeHUD.h"
#include "SteppeFormat.h"
#include "SteppeUI.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace SatchelUI
{
constexpr int32 Columns=4;
using namespace SteppeUI;

bool IsSpeed(int32 Item) { return SteppeCity::Items[Item].Resource==SteppeCity::EResource::None; }

int32 FirstItem(bool bSpeed,int32 Resource=INDEX_NONE)
{
    for (int32 I=0; I<SteppeCity::ItemCount; ++I)
        if (IsSpeed(I)==bSpeed && (Resource<0 || int32(SteppeCity::Items[I].Resource)==Resource)) return I;
    return INDEX_NONE;
}

// Digits only. An invalid or out-of-range entry must never become a smaller valid request.
int64 ReadQuantity(const FString& Text)
{
    int64 Q=0;
    for (TCHAR C:Text)
    {
        if (C<'0' || C>'9' || Q>(MAX_int64-(C-'0'))/10) return 0;
        Q=Q*10+(C-'0');
    }
    return Q;
}

FString TimeText(int64 Seconds,bool bMN)
{
    return SteppeCity::DurationText(Seconds,bMN);
}

FString SpeedupName(int64 Seconds,bool bMN)
{
    if (Seconds%86400==0) return LexToString(Seconds/86400)+(bMN?TEXT(" өдрийн хурдасгуур"):TEXT("-Day Speedup"));
    if (Seconds%3600==0) return LexToString(Seconds/3600)+(bMN?TEXT(" цагийн хурдасгуур"):TEXT("-Hour Speedup"));
    if (Seconds%60==0) return LexToString(Seconds/60)+(bMN?TEXT(" минутын хурдасгуур"):TEXT("-Minute Speedup"));
    return LexToString(Seconds)+(bMN?TEXT(" секундын хурдасгуур"):TEXT("-Second Speedup"));
}
}

void ASteppeHUD::PickItem(int32 Index)
{
    if (Index<0 || Index>=SteppeCity::ItemCount) return;
    Bag.Item=Index;
    Bag.Quantity=TEXT("1");
    Bag.bEditing=Bag.bConfirm=false;
    Bag.Notice.Reset();
    Bag.ShownQuantity=0;
    Bag.Transaction.Invalidate();
}

void ASteppeHUD::OpenBagWindow()
{
    if (!Bag.bOpen) Bag.Motion.Show(GetWorld()->GetTimeSeconds());
    Bag.Confirmation={};
    Bag.bOpen=true;
    Bag.bTracking=false;
    Bag.RowOffset=0;
    Bag.Pressed=INDEX_NONE;
}

void ASteppeHUD::OpenPacks(int32 Resource)
{
    if (!Map || !Map->bReady) return;
    const int32 First=SatchelUI::FirstItem(false,Resource);
    if (First<0) return;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    Bag.bTools=Bag.bReset=false;
#endif
    OpenBagWindow();
    Bag.bJobOnly=false;
    Bag.Job.Invalidate();
    int32 Selected=First;
    for (int32 I=First; I<SteppeCity::ItemCount && !SatchelUI::IsSpeed(I); ++I)
    {
        if (Resource>=0 && int32(SteppeCity::Items[I].Resource)!=Resource) break;
        if (Map->Owned(I)>0) { Selected=I; break; }
    }
    PickItem(Selected);
    Bag.FirstRow=Selected/SatchelUI::Columns;
}

void ASteppeHUD::ChooseJob(int32 Direction)
{
    // Plot centres change when a building is dragged. Keep the selected job by GUID.
    const auto Jobs=Map->ActivePlots();
    const int32 Current=Jobs.IndexOfByKey(Map->FindJob(Bag.Job));
    if (Jobs.IsEmpty()) Bag.Job.Invalidate();
    else if (Current<0) Bag.Job=Map->JobAt(Jobs[0]);
    else Bag.Job=Map->JobAt(Jobs[(Current+Direction+Jobs.Num())%Jobs.Num()]);
}

void ASteppeHUD::OpenSpeedups(FGuid JobId)
{
    // A disappearing timer must never select the next job in the city.
    if (!Map || !Map->bReady) return;
    const int32 Plot=Map->FindJob(JobId);
    if (Plot>=0) OpenQuickUse({Map->PlanAt(Plot),Map->LevelAt(Plot)+1,Plot,JobId});
}

void ASteppeHUD::BrowseSpeedups(FGuid FixedJob)
{
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    Bag.bTools=Bag.bReset=false;
#endif
    OpenBagWindow();
    Bag.Job=FixedJob;
    Bag.bJobOnly=FixedJob.IsValid();
    if (!Bag.bJobOnly) ChooseJob(0);
    else
    {
        const int32 Plot=Map->FindJob(FixedJob);
        Bag.JobDesign=Map->PlanAt(Plot);
        Bag.JobLevel=Map->LevelAt(Plot)+1;
    }
    const int32 First=SatchelUI::FirstItem(true);
    int32 Selected=First;
    for (int32 I=First; I<SteppeCity::ItemCount; ++I)
        if (Map->UnlimitedSpeedups() || Map->Owned(I)>0) { Selected=I; break; }
    PickItem(Selected);
    Bag.FirstRow=Bag.bJobOnly ? Selected-First : (Selected-First)/SatchelUI::Columns;
}

void ASteppeHUD::ScrollItems(double Steps)
{
    const int32 Split=SatchelUI::FirstItem(true);
    const int32 Count=SatchelUI::IsSpeed(Bag.Item) ? SteppeCity::ItemCount-Split : Split;
    const int32 Across=Bag.bJobOnly ? 1 : SatchelUI::Columns;
    const int32 Last=FMath::Max(0,FMath::DivideAndRoundUp(Count,Across)-Bag.Rows);
    const double Row=FMath::Clamp(Bag.FirstRow+Bag.RowOffset+Steps,0.,double(Last));
    Bag.FirstRow=FMath::RoundToInt(Row);
    Bag.RowOffset=Row-Bag.FirstRow;
}

void ASteppeHUD::BagNotice(const TCHAR* EN,const TCHAR* MN,bool bSuccess)
{
    Bag.Notice=Local(EN,MN);
    Bag.bSuccess=bSuccess;
    Bag.NoticeUntil=FPlatformTime::Seconds()+3.;
}

// The item list and full inventory share the same revision and loss checks.
int64 ASteppeHUD::PreviewItem(int64 Quantity,int64 Max,int64 Remaining)
{
    const auto& Item=SteppeCity::Items[Bag.Item];
    const bool Speed=SatchelUI::IsSpeed(Bag.Item);
    const int64 Unit=Speed ? Item.Seconds : Item.Amount;
    const bool Valid=Quantity>0 && Quantity<=Max && Unit>0 && Quantity<=MAX_int64/Unit && !Map->SaveReadOnly();
    const int64 Value=Valid ? Quantity*Unit : 0;
    Bag.ShownExcess=Speed ? FMath::Max<int64>(0,Value-Remaining) : 0;
    // Hold the request shown by the confirmation, even when an unrelated job finishes.
    if (Bag.bConfirm && (!Valid || Bag.Revision!=Map->Revision() || Quantity!=Bag.ShownQuantity))
    {
        Bag.bConfirm=false;
        BagNotice(TEXT("Changed. Check quantity and try again."),TEXT("Өөрчлөгдлөө. Тоогоо дахин шалгана уу."));
    }
    if (!Bag.bConfirm)
    {
        Bag.Revision=Map->Revision();
        Bag.ShownQuantity=Quantity;
    }
    return Value;
}

void ASteppeHUD::SubmitItem(bool bConfirmed)
{
    using namespace SatchelUI;
    if (Bag.bSubmitting || bConfirmed!=Bag.bConfirm || FPlatformTime::Seconds()-Bag.LastUse<.45) return;
    const int64 Q=ReadQuantity(Bag.Quantity);
    const int64 Max=Map->MaxUse(Bag.Item,Bag.Job);
    Bag.bConfirm=false;
    if (Q<=0 || Q>Max || Q!=Bag.ShownQuantity || Bag.Revision!=Map->Revision())
    {
        BagNotice(TEXT("Changed. Check quantity and try again."),TEXT("Өөрчлөгдлөө. Тоогоо дахин шалгана уу."));
        return;
    }
    const bool Speed=IsSpeed(Bag.Item);
    const int64 Seconds=SteppeCity::Items[Bag.Item].Seconds;
    if (Speed && (Seconds<=0 || Q>MAX_int64/Seconds)) return;
    const int64 Reduction=Speed ? Q*Seconds : 0;
    const int64 Remaining=Speed ? Map->RemainingAt(Map->FindJob(Bag.Job)) : 0;
    const int64 Excess=FMath::Max<int64>(0,Reduction-Remaining);
    const bool NeedsConfirm=SteppeCity::NeedsItemConfirmation(Q,Max,Reduction,Remaining);
    // A second may have ticked between drawing Confirm and releasing the button.
    // Re-display the updated loss, including a bulk action that now wastes time.
    if (bConfirmed && NeedsConfirm && Excess!=Bag.ShownExcess)
    {
        Bag.bConfirm=true;
        return;
    }
    if (!bConfirmed)
    {
        Bag.Transaction=FGuid::NewGuid();
        if (NeedsConfirm)
        {
            Bag.bConfirm=true;
            return;
        }
    }
    TGuardValue<bool> Busy(Bag.bSubmitting,true);
    Bag.LastUse=FPlatformTime::Seconds();
    const bool bOK=Map->UseItem(Bag.Item,Q,Bag.Job,bConfirmed,Bag.Revision,Bag.Transaction);
    Bag.ShownQuantity=0;
    if (!bOK)
        BagNotice(TEXT("Changed. Review and try again."),TEXT("Өөрчлөгдлөө. Шалгаад дахин оролдоно уу."));
    else
    {
        Bag.Quantity=TEXT("1");
        if (Speed)
            BagNotice(TEXT("Speedup applied"),TEXT("Хугацааг богиносголоо"),true);
        else
            BagNotice(TEXT("Resources added to your wallet"),TEXT("Нөөц нэмэгдлээ"),true);
    }
}

void ASteppeHUD::BackpackTap(int32 Index)
{
    using namespace SatchelUI;
    if (!Map || !Map->bReady || Bag.bSubmitting) return;
    if (Quick.Motion.IsOpen()) { QuickTap(Index); return; }
    if (!Bag.bOpen)
    {
        if (Index==Reveal) OpenPacks();
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        if (Index==Tools) OpenTestPanel();
#endif
        return;
    }
    Bag.bEditing=false;
    if (Bag.bConfirm)
    {
        if (Index==Accept) SubmitItem(true);
        if (Index==Decline || Index==Dismiss) Bag.bConfirm=false;
        return;
    }
    if (Index==Automatic) { OpenSpeedups(Bag.Job); return; }
    if (Bag.bJobOnly && Index!=Dismiss && Index!=Language && Index!=ScrollUp && Index!=ScrollDown)
    {
        // Action IDs refer to the actual stack, never its current position in the list.
        if (Index<SpeedUseBase) return;
        const bool Bulk=Index>=SpeedMaxBase;
        const int32 Item=Index-(Bulk ? SpeedMaxBase : SpeedUseBase);
        if (Item<0 || Item>=SteppeCity::ItemCount || !IsSpeed(Item)) return;
        const int64 Available=Map->MaxUse(Item,Bag.Job);
        if (Available<(Bulk ? 2 : 1)) return;
        PickItem(Item);
        Bag.ShownQuantity=Bulk ? Available : 1;
        Bag.Quantity=LexToString(Bag.ShownQuantity);
        SubmitItem(false);
        return;
    }
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (Bag.bTools) { TestPanelTap(Index); return; }
    if (Index==Tools) { OpenTestPanel(); return; }
#endif
    const int64 Max=Map->MaxUse(Bag.Item,Bag.Job);
    const int64 Q=ReadQuantity(Bag.Quantity);
    Bag.Notice.Reset();
    switch(Index)
    {
    case Dismiss: Bag.bOpen=false; break;
    case Language: ToggleLanguage(); break;
    case Supplies: OpenPacks(); break;
    case Timers: BrowseSpeedups(); break;
    case ScrollUp: ScrollItems(-1); break;
    case ScrollDown: ScrollItems(1); break;
    case Input: Bag.bEditing=Bag.bSelectAll=true; break;
    case Less: if (Q>1) Bag.Quantity=LexToString(Q-1); break;
    case More: if (Q<Max) Bag.Quantity=LexToString(Q+1); break;
    case Maximum: if (Max>0) Bag.Quantity=LexToString(Max); break;
    case Apply: SubmitItem(false); break;
    case PrevJob:
    case NextJob:
        ChooseJob(Index==PrevJob ? -1 : 1);
        PickItem(Bag.Item);
        break;
    default: if (Index>=TileBase) PickItem(Index-TileBase); break;
    }
}

bool ASteppeHUD::BackpackInput()
{
    using namespace SatchelUI;
    if (!Map || !Map->bReady || Map->CityTraveling()) return false;
    auto Key=[this](const FKey& K){ return Map->WasInputKeyJustPressed(K); };
    const double Now=GetWorld()->GetTimeSeconds();
    if (Quick.Motion.Visible(Now))
    {
        if (!Quick.Motion.IsOpen()) return true;
        if (Key(EKeys::Escape) || Key(EKeys::RightMouseButton) || Key(EKeys::B)) QuickTap(Decline);
        else
        {
            const auto& Sample=Map->PointerInput;
            if (Sample.Valid) BackpackPointer(Sample.Pixel,Sample.Pressed,Sample.Released);
            if (!Sample.Down) Bag.bTracking=false;
        }
        return true;
    }
    if (!Map->bUpgradeOpen && UpgradeMotion.Visible(Now)) return true;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (Key(EKeys::F8) && Map->CanTest())
    {
        if (Bag.bTools && Bag.bOpen) BackpackTap(Dismiss);
        else OpenTestPanel();
        return true;
    }
#endif
    if (!Bag.bEditing && Key(EKeys::B))
    {
        BackpackTap(Bag.bOpen ? Dismiss : Reveal);
        return true;
    }
    if (!Bag.bOpen) return Bag.Motion.Visible(Now);
    if (!Bag.Confirmation.IsOpen() && Bag.Confirmation.Visible(Now)) return true;
    if (Key(EKeys::Escape) || Key(EKeys::RightMouseButton))
    {
        BackpackTap(Dismiss);
        return true;
    }
    if (Bag.bEditing)
    {
        FString* Entry=&Bag.Quantity;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        if (Bag.bTools) Entry=&Bag.ClockStep;
#endif
        if (Key(EKeys::A) && (Map->IsInputKeyDown(EKeys::LeftControl) || Map->IsInputKeyDown(EKeys::RightControl)))
            Bag.bSelectAll=true;
        if (Key(EKeys::BackSpace) || Key(EKeys::Delete))
        {
            if (Bag.bSelectAll || Key(EKeys::Delete)) Entry->Reset();
            else if (!Entry->IsEmpty()) Entry->LeftChopInline(1);
            Bag.bSelectAll=false;
        }
        static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
            EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        static const FKey Numpad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,
            EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
        auto Append=[&](TCHAR Character) {
            if (Bag.bSelectAll || *Entry==TEXT("0")) Entry->Reset();
            Bag.bSelectAll=false;
            if (Entry->Len()<10) Entry->AppendChar(Character);
        };
        // Keep invalid signs and decimal separators visible. Dropping them could
        // turn an attempt to enter -1 or 1.5 into a valid order for 1 or 15.
        if (Key(EKeys::Hyphen) || Key(EKeys::Subtract)) Append('-');
        if (Key(EKeys::Decimal) || Key(EKeys::Period) || Key(EKeys::Comma)) Append('.');
        for (int32 I=0; I<10; ++I)
            if (Key(Digits[I]) || Key(Numpad[I])) Append(TCHAR('0'+I));
        if (Key(EKeys::Enter)) Bag.bEditing=false;
    }

    bool bGrid=!Bag.bConfirm;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    bGrid&=!Bag.bTools;
#endif
    if (bGrid && !Bag.bTracking)
    {
        float Wheel=Map->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
        if (!Wheel) Wheel=Key(EKeys::MouseScrollUp)-Key(EKeys::MouseScrollDown);
        if (Wheel) ScrollItems(Wheel>0 ? -1 : 1);
    }
    const auto& Sample=Map->PointerInput;
    if (Sample.Valid) BackpackPointer(Sample.Pixel,Sample.Pressed,Sample.Released);
    if (!Sample.Down)
    {
        Bag.bTracking=false;
        Bag.RowOffset=0;
    }
    return true;
}

void ASteppeHUD::BackpackPointer(FVector2D Pixel,bool Pressed,bool Released)
{
    using namespace SatchelUI;
    if (!BackpackActive()) return;
    const FVector2D Point=Pixel/Scale;
    const FHit* Hit=HitTest(Point);
    const int32 Control=Hit && Hit->Action==EMapAction::Backpack ? Hit->Index : INDEX_NONE;
    if (Pressed)
    {
        Bag.bTracking=true;
        Bag.bDragged=false;
        Bag.PressOrigin=Pixel;
        Bag.Pressed=Control;
        Bag.bEditing=false;
        // Capture the gesture at press time. The scrollbar moves opposite to the list.
        Bag.DragStep=Bag.ListBounds.IsInside(Point) ? -Bag.RowHeight*Scale :
            Bag.ScrollTrack.IsInside(Point) ? Bag.ThumbStep*Scale : 0.;
    }
    if (!Bag.bTracking) return;
    if (!Bag.bDragged && FVector2D::DistSquared(Bag.PressOrigin,Pixel)>FMath::Square(Map->DragThreshold()))
    {
        Bag.bDragged=true;
        // Only floating confirmations dismiss on drag. Never release through
        // to the menu, even when the gesture began on the Confirm button.
        bool Popup=Bag.bConfirm || Quick.Motion.IsOpen();
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        Popup|=Bag.bReset;
#endif
        if (Popup)
        {
            Bag.bTracking=false;
            BackpackTap(Dismiss);
            return;
        }
    }
    if (Bag.bDragged && Bag.DragStep!=0)
    {
        ScrollItems((Pixel.Y-Bag.PressOrigin.Y)/Bag.DragStep);
        Bag.PressOrigin=Pixel;
    }
    if (Released)
    {
        Bag.bTracking=false;
        Bag.RowOffset=0; // Settle on the nearest full row.
        if (!Bag.bDragged && Control>=0 && Control==Bag.Pressed) BackpackTap(Control);
    }
}

void ASteppeHUD::LanguageButton(FVector2D P)
{
    using namespace SatchelUI;
    BagButton(P,114,40,Language,TEXT(""));
    Glyph(P-FVector2D(36,0),EHudGlyph::Globe,21,FLinearColor::FromSRGBColor(FColor(100,57,22)));
    Label(Local(TEXT("English"),TEXT("Монгол")),P+FVector2D(13,0),17,TextInk,true,72);
}

void ASteppeHUD::BagButton(FVector2D P,double Width,double Height,int32 Index,const FString& Text,
    bool bEnabled,bool bPrimary)
{
    using namespace SteppeUI;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    const bool Hover=bEnabled && CityHover(P,Width,Height);
    using SteppeCity::EActionColor;
    using namespace SatchelUI;
    if (Index==Decline || Index==Apply || Index==Accept || Index==Automatic ||
        Index>=SpeedUseBase || ((Index==Timers || Index==Supplies) && bPrimary))
    {
        const bool Fast=Quick.Motion.IsOpen() ? Quick.Target.Job.IsValid() : IsSpeed(Bag.Item);
        const EActionColor Style=!bEnabled ? EActionColor::Disabled : Index==Decline ? EActionColor::Cancel :
            Fast ? EActionColor::Speed : EActionColor::Obtain;
        ActionFaceAt(P,Width,Height,Style,Text,Height>=50 ? 21 : 17,
            Index==Decline ? Cross : Fast ? FastForward : Parcel,bPrimary && Height>=42);
    }
    else
    {
        if (bPrimary) Art.Action(P,Width,Height,bEnabled,Hover);
        else Art.Slice(ParchmentCard,P.X-Width*.5,P.Y-Height*.5,Width,Height,15,
            Hover ? FLinearColor(1.09f,1.14f,1.22f) : FLinearColor::White);
        Label(Text,P-FVector2D(0,1),Height>=50 ? 22 : 17,bPrimary ? Ivory : TextInk,true,Width-16);
    }
    if (bEnabled) Button(P,Width,Height,EMapAction::Backpack,Index);
}

// Both lists use the drawn bounds for gesture capture. During a drag the two
// partial rows need clipping, while the header, footer and arrows stay fixed.
void ASteppeHUD::DrawItemRows(FBox2D Bounds,double RowHeight,int32 TotalRows,TFunctionRef<void(int32,double)> DrawRow)
{
    Bag.ListBounds=Bounds;
    Bag.RowHeight=RowHeight;
    const double Position=Bag.FirstRow+Bag.RowOffset;
    const int32 First=FMath::FloorToInt(Position);
    const bool Partial=Bag.RowOffset!=0;
    auto* Surface=Canvas->Canvas;
    if (Partial)
    {
        Surface->Flush_GameThread();
        Surface->SetRenderTargetScissorRect(FIntRect(
            FMath::FloorToInt(Bounds.Min.X*Scale),FMath::FloorToInt(Bounds.Min.Y*Scale),
            FMath::CeilToInt(Bounds.Max.X*Scale),FMath::CeilToInt(Bounds.Max.Y*Scale)));
    }
    const int32 End=FMath::Min(TotalRows,First+Bag.Rows+int32(Partial));
    for (int32 I=First; I<End; ++I)
        DrawRow(I,Bounds.Min.Y+(I-Position)*RowHeight);
    if (Partial)
    {
        Surface->Flush_GameThread();
        Surface->SetRenderTargetScissorRect(FIntRect(0,0,0,0));
    }
}

void ASteppeHUD::DrawBagGrid(FVector2D Corner,double Height)
{
    using namespace SatchelUI;
    const bool Speed=IsSpeed(Bag.Item);
    const bool Unlimited=Speed && Map->UnlimitedSpeedups();
    const int32 Split=FirstItem(true);
    const int32 First=Speed ? Split : 0;
    const int32 Count=Speed ? SteppeCity::ItemCount-Split : Split;
    const int32 TotalRows=FMath::DivideAndRoundUp(Count,Columns);
    const int32 VisibleRows=FMath::Min(Bag.Rows,TotalRows);
    ScrollItems(0);
    const double X=Corner.X,Y=Corner.Y;
    const double Row=(Height-91)/VisibleRows;
    const double Step=TotalRows>VisibleRows ? 134 : 145;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    BagButton({X+140,Y+22},280,46,Supplies,Local(TEXT("Resources"),TEXT("Нөөц")),true,!Speed);
    BagButton({X+432,Y+22},280,46,Timers,Local(TEXT("Speedups"),TEXT("Хурдасгуур")),true,Speed);

    int32 OwnedStacks=0;
    if (!Unlimited)
        for (int32 I=0; I<Count; ++I) OwnedStacks+=(Map->Owned(I+First)>0);
    DrawItemRows({{X,Y+55},{X+Columns*Step-8,Y+Height-44}},Row,TotalRows,[&](int32 I,double Top) {
        for (int32 Col=0; Col<Columns; ++Col)
        {
            const int32 Index=First+I*Columns+Col;
            if (Index>=First+Count) break;
            const auto& Item=SteppeCity::Items[Index];
            const double L=X+Step*Col;
            const double Width=Step-8,Ht=Row-8;
            const FVector2D P(L+Width*.5,Top+Ht*.5);
            const bool Selected=Index==Bag.Item;
            const int64 Qty=Map->Owned(Index);
            const bool Hover=CityHover(P,Width,Ht);
            const bool Owned=Unlimited || Qty>0;
            if (Selected) Art.Action(P,Width,Ht,true,Hover);
            else Art.Slice(ParchmentCard,L,Top,Width,Ht,15,Hover ? FLinearColor(1.08f,1.12f,1.18f) : FLinearColor::White);
            const double Size=FMath::Min(Ht-55.,80.);
            ItemIcon({P.X,Top+(Ht-43.)*.5},int32(Item.Resource),Size);
            const FString Value=Speed ? TimeText(Item.Seconds,Mongolian) : SteppeCity::Exact(Item.Amount);
            Label(Value,{P.X,Top+Ht-37},17,Selected ? Ivory : TextInk,true,Width-14);
            const FString Quantity=Unlimited ? FString(Local(TEXT("Unlimited"),TEXT("Хязгааргүй"))) : TEXT("x ")+SteppeCity::Exact(Qty);
            Label(Quantity,{P.X,Top+Ht-17},14,Selected ? Ivory : Owned ? Green : Bronze,true,Width-18);
            Button(P,Width,Ht,EMapAction::Backpack,TileBase+Index);
        }
    });

    DrawItemScroll({X+552,Y+55},Height-99,TotalRows);
    const FString Status=Unlimited ? FString(Local(TEXT("Unlimited speedups"),TEXT("Хязгааргүй хурдасгуур"))) : OwnedStacks ?
        FString::FromInt(OwnedStacks)+TEXT(" / ")+FString::FromInt(Count)+Local(TEXT(" stacks owned"),TEXT(" төрөл байна")) :
        Local(TEXT("Empty. Upgrade headquarters to earn items."),TEXT("Хоосон байна. Ноёны өргөөг сайжруулж зүйлс авна уу."));
    Label(Status,{X+286,Y+Height-16},16,Bronze,true,562);
}

void ASteppeHUD::DrawItemScroll(FVector2D Top,double Length,int32 TotalRows)
{
    using namespace SatchelUI;
    if (TotalRows<=Bag.Rows) return;
    const double Thumb=(Length-88.)/TotalRows;
    Bag.ScrollTrack=FBox2D(Top+FVector2D(-20,44),Top+FVector2D(20,Length-44));
    Bag.ThumbStep=Thumb;
    Box(Top.X-2.5,Top.Y+44,5,Length-88,Ochre,.35f);
    Box(Top.X-2.5,Top.Y+44+(Bag.FirstRow+Bag.RowOffset)*Thumb,5,Bag.Rows*Thumb,Green);
    for (int32 Sign:{-1,1})
    {
        const bool Up=Sign<0;
        const bool Enabled=Up ? Bag.FirstRow>0 : Bag.FirstRow+Bag.Rows<TotalRows;
        const FVector2D P(Top.X,Top.Y+(Up?19:Length-19));
        BagButton(P,40,38,Up?ScrollUp:ScrollDown,TEXT(""),Enabled);
        for (double D:{-1.,1.}) Line(P+FVector2D(D*7,-Sign*3),P+FVector2D(0,Sign*4),Enabled ? Bronze : Ivory,2.5);
    }
}

void ASteppeHUD::DrawJobPicker(FVector2D P,double Width)
{
    using namespace SatchelUI;
    const int32 Plot=Map->FindJob(Bag.Job);
    const auto Jobs=Map->ActivePlots();
    const bool Arrows=Jobs.Num()>1 || (Plot<0 && !Jobs.IsEmpty());
    FString Title=Local(TEXT("No active construction"),TEXT("Идэвхтэй барилга алга"));
    if (Plot>=0)
    {
        const auto& Plan=SteppeCity::Catalog[Map->PlanAt(Plot)];
        Title=FString(Local(Plan.Name,Plan.Mongolian))+Local(TEXT("   ·   Lv. "),TEXT("   ·   Түвшин "))+FString::FromInt(Map->LevelAt(Plot)+1);
        if (Arrows) Title+=TEXT("   #")+LexToString(Plot);
    }
    else if (Arrows) Title=Local(TEXT("Choose a job"),TEXT("Ажлаа сонгоно уу"));
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    Art.Slice(ParchmentCard,P.X-Width*.5,P.Y-22,Width,44,15);
    Label(Title,P,17,Plot>=0 ? TextInk : Bronze,true,Width-(Arrows ? 104 : 16));
    if (Arrows)
    {
        BagButton(P-FVector2D(Width*.5-21,0),42,40,PrevJob,TEXT("<"));
        BagButton(P+FVector2D(Width*.5-21,0),42,40,NextJob,TEXT(">"));
    }
}

void ASteppeHUD::SetConfirmation(const FString& Heading,const FString& Message,const FString& Detail)
{
    Bag.ConfirmHeading=Heading;
    Bag.ConfirmMessage=Message;
    Bag.ConfirmDetail=Detail;
    if (!Bag.Confirmation.IsOpen()) Bag.Confirmation.Show(GetWorld()->GetTimeSeconds());
}

void ASteppeHUD::DrawConfirmation()
{
    using namespace SatchelUI;
    const double Now=GetWorld()->GetTimeSeconds();
    bool Confirm=Bag.bConfirm;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    Confirm|=Bag.bReset;
#endif
    if (!Confirm) Bag.Confirmation.Hide(Now);
    if (!Bag.Confirmation.Visible(Now)) return;
    Hits.Reset();
    TGuardValue<bool> Hover(bHoverEnabled,bHoverEnabled && Confirm);
    TGuardValue<float> Fade(Canvas->Canvas->AlphaModulate,Bag.Confirmation.Opacity(Now));
    const double Pop=1.+.13*Bag.Confirmation.Offset(Now);
    Scale*=Pop;
    W/=Pop;
    H/=Pop;
    Mouse/=Pop;
    const FVector2D Center(W*.5,H*.5);
    Box(0,0,W,H,Scrim,Bag.Confirmation.ScrimOpacity(Now));
    PaperWindow(Center-FVector2D(280,127),560,254,Bag.ConfirmHeading,EMapAction::Backpack,Decline);
    Label(Bag.ConfirmMessage,Center-FVector2D(0,27),19,TextInk,true,490);
    Label(Bag.ConfirmDetail,Center+FVector2D(0,11),18,Bronze,true,490);
    BagButton(Center+FVector2D(-124,71),230,54,Decline,Local(TEXT("Cancel"),TEXT("Болих")));
    BagButton(Center+FVector2D(124,71),230,54,Accept,Local(TEXT("Confirm"),TEXT("Батлах")),true,true);
    if (!Confirm) Hits.Reset();
}

void ASteppeHUD::DrawSpeedupMenu(int32 Plot,bool Compact)
{
    using namespace SatchelUI;
    using SteppeCity::Exact;
    const int32 Design=Bag.JobDesign,Target=Bag.JobLevel;
    const auto& Plan=SteppeCity::Catalog[Design];
    const int64 Remaining=Map->RemainingAt(Plot);
    const int64 Q=ReadQuantity(Bag.Quantity);
    const int64 Value=PreviewItem(Q,Map->MaxUse(Bag.Item,Bag.Job),Remaining);
    const int32 First=FirstItem(true),Count=SteppeCity::ItemCount-First;
    Bag.Rows=FMath::Min(Count,Compact ? 7 : 5);
    ScrollItems(0);

    constexpr double Row=108;
    const double Width=Compact?644:1048,Height=260+Row*Bag.Rows;
    const double C=W*.5,L=C-Width*.5,T=(H-Height)*.5,R=L+Width;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    PaperWindow({L,T},Width,Height,Local(TEXT("Speed Up"),TEXT("Хурдасгах")),EMapAction::Backpack,Dismiss);
    LanguageButton({R-(Compact?138:167),T+(Compact?43:49)});

    // The target stays fixed while the list scrolls or the player confirms a stack.
    const double Bar=Compact ? 432 : 608,Start=C+50-Bar*.5;
    BuildingArt({Start-65,T+151},Design,104);
    const FString Name=FString(Local(Plan.Name,Plan.Mongolian))+Local(TEXT("   ·   Level "),TEXT("   ·   Түвшин "))+LexToString(Target);
    Label(Name,{C+50,T+130},22,TextInk,true,Bar);
    const double Completed=FMath::Clamp(1.-double(Remaining)/FMath::Max<int64>(1,Map->DurationAt(Plot)),0.,1.);
    Label(SteppeCity::Countdown(Remaining,Mongolian),{C+50,T+163},21,Green,true,Bar-16);
    ProgressLine({Start,T+187},Bar,Completed,true);

    const bool Unlimited=Map->UnlimitedSpeedups();
    const double Time=FPlatformTime::Seconds();
    const bool Ready=!Bag.bSubmitting && Time-Bag.LastUse>=.45;
    const double X=L+24,End=R-74,Top=T+217;
    const double TextX=X+113,Room=End-TextX-(Compact?150:294);
    DrawItemRows({{X,Top},{End,Top+Row*Bag.Rows-10}},Row,Count,[&](int32 I,double RowTop) {
        const int32 Item=First+I;
        const int64 Seconds=SteppeCity::Items[Item].Seconds;
        const int64 Max=Map->MaxUse(Item,Bag.Job);
        const bool Owned=Unlimited || Map->Owned(Item)>0;
        const double Y=RowTop+49;
        const bool Hover=CityHover({(X+End)*.5,Y},End-X,98);
        Art.Slice(ParchmentCard,X,Y-49,End-X,98,15,Hover ? FLinearColor(1.08f,1.12f,1.18f) : FLinearColor::White);
        ItemIcon({X+55,Y-11},SteppeCity::ResourceCount,60);
        Label(TimeText(Seconds,Mongolian),{X+55,Y+29},16,Bronze,true,86);
        Box(X+94,Y-34,1.5,68,Ochre,.8f);
        Label(SpeedupName(Seconds,Mongolian),{TextX,Y-26},22,TextInk,false,Room);
        FString After;
        if (Seconds<Remaining)
            After=FString(Local(TEXT("After use   "),TEXT("Үлдэх хугацаа   ")))+SteppeCity::Countdown(Remaining-Seconds,Mongolian);
        else
        {
            After=Local(TEXT("Finishes now"),TEXT("Одоо дуусна"));
            if (Seconds>Remaining)
                After+=TEXT("   ·   ")+TimeText(Seconds-Remaining,Mongolian)+Local(TEXT(" lost"),TEXT(" алдагдана"));
        }
        Label(After,{TextX,Y+1},16,Seconds>Remaining ? Warning : Bronze,false,Room);
        FString Stock=Unlimited ? FString(Local(TEXT("Unlimited"),TEXT("Хязгааргүй"))) :
            FString(Local(TEXT("Owned   "),TEXT("Байгаа   ")))+Exact(Map->Owned(Item));
        if (!Unlimited && Map->Pending(Item)>0)
            Stock+=FString(Local(TEXT("   ·   Queued   "),TEXT("   ·   Хүлээгдэж буй   ")))+Exact(Map->Pending(Item));
        Label(Stock,{TextX,Y+26},16,Owned ? Green : Bronze,false,Room);

        auto ApplyButton=[&](FVector2D P,double Wide,double Tall,bool Bulk)
        {
            BagButton(P,Wide,Tall,(Bulk?SpeedMaxBase:SpeedUseBase)+Item,
                Bulk ? Local(TEXT("Max"),TEXT("Дээд")) : Local(TEXT("Use"),TEXT("Ашиглах")),Max && Ready,!Bulk);
        };
        const bool Stack=Compact && Max>1;
        ApplyButton({End-(Compact?73:92),Y-(Stack?22:0)},Compact?118:152,Stack?40:54,false);
        if (Max>1)
            ApplyButton({End-(Compact?73:230),Y+(Stack?22:0)},Compact?118:100,Stack?36:48,true);
    });
    DrawItemScroll({R-42,Top},Row*Bag.Rows-10,Count);
    FString Status=FString::Printf(TEXT("%d - %d   /   %d"),Bag.FirstRow+1,Bag.FirstRow+Bag.Rows,Count);
    uint32 Color=Bronze;
    if (Map->SaveReadOnly() || Map->bSaveFailed)
    {
        Status=Local(TEXT("Save unavailable"),TEXT("Хадгалах боломжгүй"));
        Color=Warning;
    }
    else if (Time<Bag.NoticeUntil && !Bag.Notice.IsEmpty())
    {
        Status=Bag.Notice;
        Color=Bag.bSuccess ? Green : Warning;
    }
    else if (!Unlimited)
    {
        bool Empty=true;
        for (int32 I=First; I<SteppeCity::ItemCount; ++I)
            if (Map->Owned(I)>0) { Empty=false; break; }
        if (Empty)
        {
            Status=Local(TEXT("Upgrade headquarters to earn speedups."),TEXT("Ноёны өргөөг сайжруулж хурдасгуур авна уу."));
            Color=Bronze;
        }
    }
    Label(Status,{C,T+Height-28},16,Color,true,Width-50);
    if (Bag.bConfirm)
    {
        const int64 Excess=Bag.ShownExcess;
        SetConfirmation(Excess ? Local(TEXT("Lose excess time?"),TEXT("Илүү хугацааг алдах уу?")) :
                Local(TEXT("Use maximum quantity?"),TEXT("Дээд хэмжээгээр ашиглах уу?")),
            SpeedupName(SteppeCity::Items[Bag.Item].Seconds,Mongolian)+TEXT("   x   ")+Exact(Q),
            Excess ? Exact(Excess)+Local(TEXT(" seconds will be lost."),TEXT(" секунд алдагдана.")) :
                FString(Local(TEXT("Reduce by "),TEXT("Хасах хугацаа ")))+TimeText(Value,Mongolian));
    }
}

void ASteppeHUD::DrawBagDetails(FVector2D Corner,double Width)
{
    using namespace SatchelUI;
    using SteppeCity::Exact;
    const auto& Item=SteppeCity::Items[Bag.Item];
    const bool Speed=IsSpeed(Bag.Item);
    const bool Unlimited=Speed && Map->UnlimitedSpeedups();
    const int32 Plot=Speed ? Map->FindJob(Bag.Job) : INDEX_NONE;
    const int64 Remain=Map->RemainingAt(Plot);
    const int64 Owned=Map->Owned(Bag.Item), Pending=Map->Pending(Bag.Item);
    const int64 Max=Map->MaxUse(Bag.Item,Bag.Job);
    const int64 Q=ReadQuantity(Bag.Quantity);
    const int64 Before=Speed ? 0 : Map->Stock(int32(Item.Resource));
    const int64 Value=PreviewItem(Q,Max,Remain);
    const bool Valid=Value>0;
    const int64 Reduction=FMath::Min(Value,Remain);
    const int64 Excess=Bag.ShownExcess;

    const double X=Corner.X,Y=Corner.Y,C=X+Width*.5;
    const double Space=Width-44;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    Art.Slice(ParchmentCard,X,Y,Width,570,15);
    Art.Draw(Shade,C-55,Y+93,110,25,FLinearColor(1,1,1,.43f));
    ItemIcon({C,Y+64},int32(Item.Resource),106);
    const FString Type=Speed ? FString(Local(TEXT("Construction"),TEXT("Барилга"))) :
        FString(Local(SteppeCity::Resources[int32(Item.Resource)].Name,SteppeCity::Resources[int32(Item.Resource)].Mongolian));
    const FString Unit=Speed ? TimeText(Item.Seconds,Mongolian) : Exact(Item.Amount);
    Label(Type+TEXT("   ·   ")+Unit,{C,Y+136},24,TextInk,true,Space);
    FString Ownership=FString(Local(TEXT("Owned   "),TEXT("Байгаа   ")))+
        (Unlimited ? FString(Local(TEXT("Unlimited"),TEXT("Хязгааргүй"))) : Exact(Owned));
    if (Pending>0) Ownership+=FString(Local(TEXT("   ·   Queued   "),TEXT("   ·   Хүлээгдэж буй   ")))+Exact(Pending);
    Label(Ownership,{C,Y+164},17,(Unlimited || Owned) ? Green : Bronze,true,Space);

    auto Row=[&](double Offset,const TCHAR* Name,const FString& Number,uint32 Color=TextInk)
    {
        Label(Name,{X+22,Y+Offset},16,Bronze,false,Space*.375);
        Label(Number,{C+Space*.2,Y+Offset},17,Color,true,Space*.58);
    };
    FString Benefit;
    if (!Speed)
    {
        Box(X+22,Y+190,Space,1,Ochre);
        Row(217,Local(TEXT("Before"),TEXT("Өмнө")),Exact(Before));
        Row(253,Local(TEXT("From packs"),TEXT("Задлах")),Valid ? TEXT("+")+Exact(Value) : FString(TEXT("-")),Green);
        Box(X+22,Y+277,Space,1,Ochre);
        Row(302,Local(TEXT("After"),TEXT("Дараа")),Valid ? Exact(Before+Value) : FString(TEXT("-")),TextInk);
        Label(Local(TEXT("Unopened packs stay in your backpack."),TEXT("Задлаагүй багц үүргэвчинд үлдэнэ.")),{C,Y+345},15,Bronze,true,Space);
        Benefit=TEXT("+")+Exact(Value)+TEXT("   ")+Type;
    }
    else
    {
        DrawJobPicker({C,Y+205},Space);
        if (Plot>=0)
        {
            Row(249,Local(TEXT("Remaining"),TEXT("Үлдсэн")),TimeText(Remain,Mongolian));
            Row(280,Local(TEXT("Reduction"),TEXT("Хасах")),TimeText(Reduction,Mongolian),Green);
            const int64 Left=Remain-Reduction;
            const int64 Now=Map->Now();
            FString Finish=Left ? TimeText(Left,Mongolian) : FString(Local(TEXT("Now"),TEXT("Одоо")));
            if (Left && Now<=FDateTime::MaxValue().ToUnixTimestamp()-Left)
                Finish=FDateTime::FromUnixTimestamp(Now+Left).ToString(TEXT("%m-%d  %H:%M:%S UTC"));
            Row(311,Local(TEXT("Finish"),TEXT("Дуусах")),Finish);
            Row(342,Local(TEXT("Excess lost"),TEXT("Алдагдал")),Exact(Excess)+Local(TEXT(" s"),TEXT(" с")),Excess?Warning:Bronze);
        }
        else
            Label(Local(TEXT("Select a building or upgrade in progress."),TEXT("Барьж эсвэл сайжруулж буй барилгыг сонгоно уу.")),
                {C,Y+286},16,Bronze,true,Space);
        Benefit=Excess ? Exact(Excess)+Local(TEXT(" seconds will be lost."),TEXT(" секунд алдагдана.")) :
            FString(Local(TEXT("Reduce by "),TEXT("Хасах хугацаа ")))+TimeText(Reduction,Mongolian);
    }

    Box(X+22,Y+370,Space,1,Ochre);
    Label(Local(TEXT("Quantity"),TEXT("Тоо ширхэг")),{X+22,Y+394},17,TextInk,false,Space*.4);
    Label(FString(Local(TEXT("Max   "),TEXT("Дээд   ")))+Exact(Max),{C+Space*.23,Y+394},15,Bronze,true,Space*.54);
    BagButton({X+45,Y+434},46,44,Less,TEXT("-"),Q>1);
    const FString Entry=Bag.bEditing ? Bag.Quantity+TEXT("|") : Q>999 ? Exact(Q) : Bag.Quantity;
    BagButton({C-45,Y+434},Space-210,44,Input,Entry,
        true,Bag.bEditing);
    BagButton({X+Width-135,Y+434},46,44,More,TEXT("+"),Q<Max);
    BagButton({X+Width-63,Y+434},82,44,Maximum,Local(TEXT("Max"),TEXT("Дээд")),Max>0);

    const double Time=FPlatformTime::Seconds();
    FString Status;
    uint32 StatusColor=Warning;
    if (Map->SaveReadOnly() || Map->bSaveFailed) Status=Local(TEXT("Save unavailable"),TEXT("Хадгалах боломжгүй"));
    else if (Time<Bag.NoticeUntil && !Bag.Notice.IsEmpty())
    {
        Status=Bag.Notice;
        if (Bag.bSuccess) StatusColor=Green;
    }
    else if (!Unlimited && !Owned) Status=Local(TEXT("None owned"),TEXT("Энэ зүйл байхгүй байна"));
    else if (Speed && Plot<0) Status=Local(TEXT("No job selected"),TEXT("Ажил сонгоогүй байна"));
    else if (Max==0) Status=Local(TEXT("Not enough room in the wallet"),TEXT("Нөөцийн зай хүрэлцэхгүй байна"));
    else if (!Valid) Status=Local(TEXT("Check quantity and try again"),TEXT("Тоо ширхгээ дахин шалгана уу"));
    Label(Status,{C,Y+479},16,StatusColor,true,Space);
    const bool CanAuto=Speed && Plot>=0;
    const double ActionWidth=CanAuto ? (Space-12)*.5 : Space;
    BagButton({X+22+ActionWidth*.5,Y+525},ActionWidth,52,Apply,Local(TEXT("Use"),TEXT("Ашиглах")),
        Valid && !Bag.bSubmitting && Time-Bag.LastUse>=.45,true);
    if (CanAuto)
        BagButton({X+Width-22-ActionWidth*.5,Y+525},ActionWidth,52,Automatic,
            Local(TEXT("Auto"),TEXT("Автоматаар")));
    if (Bag.bConfirm)
        SetConfirmation(Excess ? Local(TEXT("Lose excess time?"),TEXT("Илүү хугацааг алдах уу?")) :
            Local(TEXT("Use maximum quantity?"),TEXT("Дээд хэмжээгээр ашиглах уу?")),
            Type+TEXT("   ·   ")+Unit+TEXT("   x   ")+Exact(Q),Benefit);
}

#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
void ASteppeHUD::OpenTestPanel()
{
    if (!Map || !Map->CanTest()) return;
    Bag.bJobOnly=false;
    Bag.bEditing=Bag.bConfirm=Bag.bReset=false;
    OpenBagWindow();
    Bag.bTools=true;
    Bag.Notice.Reset();
    if (Map->IsTestProfile()) ChooseJob(0);
}

void ASteppeHUD::TestPanelTap(int32 Index)
{
    using namespace SatchelUI;
    if (!Map->CanTest()) return;
    if (Bag.bReset)
    {
        Bag.bReset=false;
        if (Index!=Accept) return;
        Index=TestBase+int32(ESteppeTest::Reset);
    }
    else if (Index==TestBase+int32(ESteppeTest::Reset))
    {
        if (Map->IsTestProfile()) Bag.bReset=true;
        return;
    }

    if (Index==Dismiss) { Bag.bOpen=false; return; }
    if (Index==Language) { ToggleLanguage(); return; }
    if (Index==Switch)
    {
        if (Map->SwitchProfile(!Map->IsTestProfile()))
        {
            PickItem(0);
            Bag.Job.Invalidate();
            if (Map->IsTestProfile()) ChooseJob(0);
            else Bag.bOpen=false;
        }
        else BagNotice(TEXT("Could not switch saves"),TEXT("Хадгаламж солих боломжгүй"));
        return;
    }
    if (!Map->IsTestProfile()) return;
    if (Index==Reveal)
    {
        Bag.bTools=false;
        PickItem(Bag.Item);
        Bag.FirstRow=(Bag.Item-FirstItem(IsSpeed(Bag.Item)))/Columns;
    }
    if (Index==ClockInput) Bag.bEditing=Bag.bSelectAll=true;
    if (Index==PrevJob || Index==NextJob) ChooseJob(Index==PrevJob ? -1 : 1);
    if (Index==PrevStack || Index==NextStack)
        PickItem((Bag.Item+(Index==PrevStack?-1:1)+SteppeCity::ItemCount)%SteppeCity::ItemCount);
    if (Index<TestBase || Index>TestBase+int32(ESteppeTest::ToggleUnlimited)) return;
    const ESteppeTest Op=ESteppeTest(Index-TestBase);
    TGuardValue<bool> Busy(Bag.bSubmitting,true);
    if (Map->TestAction(Op,Bag.Item,Bag.Job,ReadQuantity(Bag.ClockStep)))
    {
        if (Op==ESteppeTest::Reset) PickItem(0);
        BagNotice(TEXT("Test profile updated"),TEXT("Туршилтын бүртгэл шинэчлэгдлээ"),true);
    }
    else BagNotice(TEXT("Test action unavailable"),TEXT("Үйлдэл хийх боломжгүй"));
}

void ASteppeHUD::DrawTestPanel()
{
    using namespace SatchelUI;
    const bool Test=Map->IsTestProfile();
    const double C=W*.5,Y=H*.5-(Test?394.:153.);
    PaperWindow({C-311,Y},622,Test?788:306,Local(TEXT("Developer tools"),TEXT("Хөгжүүлэгчийн хэрэгсэл")),
        EMapAction::Backpack,Dismiss);
    LanguageButton({C+176,Y+43});
    Label(Local(TEXT("Local test save   ·   No transfers"),TEXT("Тусдаа туршилтын файл   ·   Шилжүүлэхгүй")),
        {C,Y+107},18,Bronze,true,554);

    if (!Test)
    {
        Label(Local(TEXT("Your settlement will be saved before switching."),TEXT("Солихын өмнө таны сууриныг хадгална.")),
            {C,Y+154},17,TextInk,true,554);
        BagButton({C,Y+217},410,54,Switch,Local(TEXT("Enter test profile"),TEXT("Туршилтын бүртгэл нээх")),true,true);
    }
    else
    {
        auto Action=[&](ESteppeTest Type,double X,double Top,double Width,const TCHAR* EN,const TCHAR* MN,bool Enabled=true) {
            BagButton({C+X,Y+Top},Width,44,TestBase+int32(Type),Local(EN,MN),Enabled);
        };
        const auto& Item=SteppeCity::Items[Bag.Item];
        ItemIcon({C-186,Y+151},int32(Item.Resource),46);
        const bool Unlimited=Map->UnlimitedSpeedups();
        const FString Quantity=Unlimited && IsSpeed(Bag.Item) ? FString(Local(TEXT("Unlimited"),TEXT("Хязгааргүй"))) :
            TEXT("x ")+SteppeCity::Exact(Map->Owned(Bag.Item));
        FString ItemName;
        if (IsSpeed(Bag.Item)) ItemName=SpeedupName(Item.Seconds,Mongolian);
        else
        {
            const auto& Resource=SteppeCity::Resources[int32(Item.Resource)];
            ItemName=FString(Local(Resource.Name,Resource.Mongolian))+TEXT(" ")+SteppeCity::Exact(Item.Amount);
        }
        Label(ItemName+TEXT("   ")+Quantity,{C+34,Y+151},16,TextInk,true,361);
        BagButton({C-257,Y+151},48,42,PrevStack,TEXT("<"));
        BagButton({C+257,Y+151},48,42,NextStack,TEXT(">"));
        Action(ESteppeTest::Fill,-144,212,274,TEXT("Fill all stacks"),TEXT("Бүгдийг дүүргэх"));
        Action(ESteppeTest::Refill,144,212,274,TEXT("Refill selected"),TEXT("Сонгосныг дүүргэх"));
        Action(ESteppeTest::Clear,-144,266,274,TEXT("Clear backpack"),TEXT("Үүргэвч хоослох"));
        BagButton({C+144,Y+266},274,44,Reveal,Local(TEXT("Open backpack"),TEXT("Үүргэвч нээх")),true,true);
        Label(Local(TEXT("Wallet   ·   Each resource"),TEXT("Нөөц тус бүр")),{C,Y+321},18,Bronze);
        Action(ESteppeTest::Empty,-194,365,174,TEXT("Empty"),TEXT("Хоослох"));
        Action(ESteppeTest::Billion,0,365,190,TEXT("1 billion"),TEXT("1 тэрбум"));
        Action(ESteppeTest::Maximum,194,365,174,TEXT("Maximum"),TEXT("Дээд хэмжээ"));
        Box(C-281,Y+413,562,1,Bronze);
        Label(Local(TEXT("Seconds"),TEXT("Секунд")),{C-275,Y+457},16,TextInk,false,90);
        BagButton({C-96,Y+457},160,44,ClockInput,Bag.ClockStep+(Bag.bEditing ? TEXT("|") : TEXT("")),true,Bag.bEditing);
        Action(ESteppeTest::Advance,140,457,282,TEXT("Advance test clock"),TEXT("Цаг урагшлуулах"),ReadQuantity(Bag.ClockStep)>0);
        DrawJobPicker({C,Y+517},562);
        Action(ESteppeTest::Finish,0,573,562,TEXT("Finish selected job"),TEXT("Сонгосон ажлыг дуусгах"),Map->FindJob(Bag.Job)>=0);
        BagButton({C,Y+626},562,44,TestBase+int32(ESteppeTest::ToggleUnlimited),
            Unlimited ? Local(TEXT("Unlimited speedups   ·   ON"),TEXT("Хязгааргүй хурдасгуур   ·   АСААЛТТАЙ")) :
                        Local(TEXT("Unlimited speedups   ·   OFF"),TEXT("Хязгааргүй хурдасгуур   ·   УНТРААЛТТАЙ")),
            true,Unlimited);
        Box(C-281,Y+669,562,1,Bronze);
        Action(ESteppeTest::Reset,-144,708,274,TEXT("Reset test profile"),TEXT("Туршилтыг шинэчлэх"));
        BagButton({C+144,Y+708},274,44,Switch,Local(TEXT("Return to normal"),TEXT("Үндсэн бүртгэлд буцах")),true,true);
    }
    if (FPlatformTime::Seconds()<Bag.NoticeUntil) Label(Bag.Notice,{C,Y+(Test?756:271)},16,Bag.bSuccess?Green:Warning,true,546);
    if (Bag.bReset) SetConfirmation(Local(TEXT("Reset test profile?"),TEXT("Туршилтыг шинэчлэх үү?")),
        Local(TEXT("This replaces the entire test city and inventory."),TEXT("Туршилтын хот, үүргэвчийг шинээр үүсгэнэ.")),
        Local(TEXT("Your regular save is unchanged."),TEXT("Үндсэн хадгаламж өөрчлөгдөхгүй.")));
}
#endif

void ASteppeHUD::DrawBackpack()
{
    using namespace SatchelUI;
    Bag.ListBounds.Init();
    Bag.ScrollTrack.Init();
    const int32 TimedPlot=Bag.bJobOnly ? Map->FindJob(Bag.Job) : INDEX_NONE;
    if (Bag.bOpen && Bag.bJobOnly && TimedPlot<0)
    {
        Bag.bOpen=Bag.bConfirm=false;
        Bag.Pressed=INDEX_NONE;
    }
    const double Now=GetWorld()->GetTimeSeconds();
    if (!Bag.bOpen) Bag.Motion.Hide(Now);
    if (!Bag.Motion.Visible(Now))
    {
        // Keep the former target only for the exit animation. A later quick
        // confirmation uses the same pointer capture as this menu.
        if (Bag.bJobOnly)
        {
            Bag.bJobOnly=false;
            Bag.Job.Invalidate();
        }
        FVector2D P(Map->bCity ? W-122 : W-52,H-52);
        if (!Map->bCity && ResourceBounds.bIsValid &&
            ResourceBounds.ExpandBy(FVector2D(236,36)*Scale).IsInside(P*Scale))
            P.Y=52;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        if (Map->IsTestProfile())
        {
            const FVector2D Badge=Map->bCity ? FVector2D(96,H-39) : P-FVector2D(142,0);
            Panel(Badge,174,34,Black);
            Label(Local(TEXT("TEST   ·   F8"),TEXT("ТУРШИЛТ   ·   F8")),Badge,16,Ivory);
            Button(Badge,174,34,EMapAction::Backpack,Tools);
        }
#endif
        if (Map->bCatalog) return;
        const bool Hover=CityHover(P,64,64);
        CornerControl(P,EHudGlyph::Backpack,EMapAction::Backpack,Reveal);
        if (Hover)
        {
            const FVector2D Tip=P-FVector2D(142,0);
            Panel(Tip,184,38,Black);
            Label(Local(TEXT("Backpack   ·   B"),TEXT("Үүргэвч   ·   B")),Tip,16,Ivory,true,166);
        }
        return;
    }

    TGuardValue<float> Fade(Canvas->Canvas->AlphaModulate,Bag.Motion.Opacity(Now));
    bool Confirm=Bag.bConfirm || Bag.Confirmation.Visible(Now);
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    Confirm|=Bag.bReset;
#endif
    {
        TGuardValue<bool> Hover(bHoverEnabled,bHoverEnabled && !Confirm);
        DrawBagContents(TimedPlot);
    }
    DrawConfirmation();
    if (!Bag.bOpen) Hits.Reset();
}

void ASteppeHUD::DrawBagContents(int32 TimedPlot)
{
    using namespace SatchelUI;
    // Render last. A modal owns the complete hit map, and can use its own scale in portrait.
    Hits.Reset();
    const double PixelsX=Canvas->SizeX,PixelsY=Canvas->SizeY;
    if (PixelsX<1 || PixelsY<1) return;
    const bool Stack=Bag.bJobOnly ? PixelsX<PixelsY : PixelsX<1.25*PixelsY || PixelsX<850;
    Mouse*=Scale;
    if (Bag.bJobOnly)
        Scale=Stack ? FMath::Min(PixelsX/680.,PixelsY/1040.) : FMath::Min(PixelsX/1100.,PixelsY/850.);
    else
        Scale=Stack ? FMath::Min(PixelsX/648.,PixelsY/1040.) : FMath::Min(PixelsX/1100.,PixelsY/874.);
    // Center the opening animation in physical screen space. Text, art, mouse and
    // touch targets share this frame's scale, including the compact layout.
    const double Now=GetWorld()->GetTimeSeconds();
    Scale*=1.+.13*Bag.Motion.Offset(Now);
    W=PixelsX/Scale; H=PixelsY/Scale;
    Mouse/=Scale;
    Box(0,0,W,H,Scrim,Bag.Motion.ScrimOpacity(Now));
    if (Bag.bJobOnly)
    {
        DrawSpeedupMenu(TimedPlot,Stack);
        return;
    }
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (Bag.bTools)
    {
        if (Map->CanTest()) DrawTestPanel();
        else Bag.bOpen=false;
        return;
    }
#endif
    const double Width=Stack?620:1080,Height=Stack?1014:716;
    const double L=(W-Width)*.5,T=(H-Height)*.5,R=L+Width;
    PaperWindow({L,T},Width,Height,Local(TEXT("Backpack"),TEXT("Үүргэвч")),EMapAction::Backpack,Dismiss);
    const double HeaderY=T+(Stack?43:49);
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (Map->CanTest())
        BagButton({L+(Stack?137:167),HeaderY},Stack?108:124,40,Tools,Map->IsTestProfile() ?
            Local(TEXT("TEST   F8"),TEXT("ТЕСТ   F8")) : Local(TEXT("Tools   F8"),TEXT("Хэрэгсэл   F8")));
#endif
    LanguageButton({R-(Stack?137:167),HeaderY});
    Bag.Rows=Stack?2:4;
    DrawBagGrid(Stack ? FVector2D(L+24,T+99) : FVector2D(R-604,T+118),Stack?303:570);
    DrawBagDetails(Stack ? FVector2D(L+24,T+420) : FVector2D(L+32,T+118),Stack?572:420);
}
