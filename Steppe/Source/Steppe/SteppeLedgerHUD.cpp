#include "SteppeHUD.h"
#include "SteppeFormat.h"
#include "Engine/Canvas.h"
#include "CanvasTypes.h"
#include "Engine/World.h"
#include "GameFramework/PlayerState.h"
#include "Internationalization/TextTransformer.h"

namespace CityLedger
{
constexpr int32 Close=0,Back=8,Up=9,Down=10,Resource=100,Details=200,Power=5;
constexpr uint32 Teal=0x07596a, Navy=0x112f40, Gold=0xffd984;
constexpr uint32 Pigments[]={0x137b85,0x7652a4,0xbf5546,0xc57c23,0x52698e};
constexpr const TCHAR* Names[]={TEXT("Overview"),TEXT("Economy"),TEXT("Development"),TEXT("Military"),TEXT("Other"),TEXT("Power")};
constexpr const TCHAR* NamesMN[]={TEXT("Ерөнхий"),TEXT("Эдийн засаг"),TEXT("Хөгжил"),TEXT("Цэрэг"),TEXT("Бусад"),TEXT("Хүч чадал")};
constexpr SteppeUI::FTrim Icons[]={SteppeUI::StatsMark,SteppeUI::Parcel,SteppeUI::Chevrons,
    SteppeUI::Knot,SteppeUI::InfoMark,SteppeUI::Tamga};
}

void ASteppeHUD::OpenLedger(bool Power)
{
    Ledger={};
    Ledger.Tab=Power ? CityLedger::Power : 0;
    Ledger.Motion.Show(GetWorld()->GetTimeSeconds());
    Map->bBuildingInfo=false;
}

void ASteppeHUD::LedgerTap(int32 Control)
{
    using namespace CityLedger;
    if (!Ledger.Motion.IsOpen()) return;
    if (Control==Close)
    {
        Ledger.Motion.Hide(GetWorld()->GetTimeSeconds());
        Ledger.Tracking=false;
        Hits.Reset();
    }
    else if (Control==Back)
    {
        Ledger.Detail=INDEX_NONE;
        Ledger.First=Ledger.SavedFirst;
    }
    else if (Control==Up || Control==Down)
        Ledger.First=FMath::Clamp(Ledger.First+(Control==Up ? -1 : 1),0,FMath::Max(0,Ledger.Rows-Ledger.Visible));
    else
    {
        Ledger.SavedFirst=Ledger.First;
        Ledger.First=0;
        Ledger.Detail=INDEX_NONE;
        if (Control>=Details) Ledger.Detail=Control-Details;
        else if (Control>=Resource && Control<Resource+SteppeCity::ResourceCount) Ledger.Resource=Control-Resource;
        else if (Control>=1 && Control<=Power+1) Ledger.Tab=Control-1;
    }
}

bool ASteppeHUD::LedgerInput()
{
    if (!Ledger.Motion.IsOpen()) return Ledger.Motion.Visible(GetWorld()->GetTimeSeconds());
    auto Key=[&](FKey K) { return Map->WasInputKeyJustPressed(K); };
    if (Key(EKeys::Escape) || Key(EKeys::RightMouseButton))
    {
        LedgerTap(Ledger.Detail>=0 ? CityLedger::Back : CityLedger::Close);
        return true;
    }
    if (Key(EKeys::Tab)) LedgerTap((Ledger.Tab+1)%(CityLedger::Power+1)+1);
    const auto& Sample=Map->PointerInput;
    if (!Ledger.Tracking)
    {
        const float Wheel=Map->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
        if (Wheel>0 || Key(EKeys::Up) || Key(EKeys::MouseScrollUp)) LedgerTap(CityLedger::Up);
        if (Wheel<0 || Key(EKeys::Down) || Key(EKeys::MouseScrollDown)) LedgerTap(CityLedger::Down);
    }
    if (!Sample.Valid) { Ledger.Tracking=false; return true; }
    const FVector2D Point=Sample.Pixel/Scale;
    const auto* Hit=HitTest(Point);
    const int32 Control=Hit && Hit->Action==EMapAction::Ledger ? Hit->Index : INDEX_NONE;
    if (Sample.Pressed)
    {
        Ledger.Tracking=true;
        Ledger.Dragged=false;
        Ledger.Pressed=Control;
        Ledger.Origin=Sample.Pixel;
        Ledger.ScrollOrigin=Ledger.First;
        Ledger.Scrolling=Ledger.Bounds.IsInside(Point);
    }
    if (Ledger.Tracking)
    {
        const FVector2D Shift=Ledger.Origin-Sample.Pixel;
        Ledger.Dragged|=Shift.Size()>Map->DragThreshold();
        if (Ledger.Dragged && Ledger.Scrolling)
            Ledger.First=FMath::Clamp(FMath::RoundToInt(Ledger.ScrollOrigin+Shift.Y/(Ledger.Step*Scale)),
                0,FMath::Max(0,Ledger.Rows-Ledger.Visible));
        if (Sample.Released && !Ledger.Dragged && Control>=0 && Control==Ledger.Pressed)
        {
            Chime(false);
            LedgerTap(Control);
        }
        if (!Sample.Down) Ledger.Tracking=false;
    }
    return true;
}

void ASteppeHUD::DrawLedger()
{
    using namespace SteppeCity;
    using namespace SteppeUI;
    namespace UI=CityLedger;
    const double Now=GetWorld()->GetTimeSeconds();
    if (!Ledger.Motion.Visible(Now)) return;
    Hits.Reset();
    const bool Narrow=W/H<1.12;
    const double Width=Narrow ? 716 : 1080,Height=Narrow ? 990 : 796;
    const double Fit=FMath::Min3(1.,W/(Width+32),H/(Height+36))*(1.+.1*Ledger.Motion.Offset(Now));
    Scale*=Fit;
    Mouse/=Fit;
    W/=Fit;
    H/=Fit;
    TGuardValue<float> Fade(Canvas->Canvas->AlphaModulate,Ledger.Motion.Opacity(Now));
    const double L=(W-Width)*.5,T=(H-Height)*.5,R=L+Width,B=T+Height;
    const int32 Tab=Ledger.Tab;
    const bool IsPower=Tab==UI::Power;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    Box(0,0,W,H,Scrim,Ledger.Motion.ScrimOpacity(Now));
    PaperWindow({L,T},Width,Height,IsPower ? Local(TEXT("Power"),TEXT("Хүч чадал")) :
        Local(TEXT("City Attributes"),TEXT("Хотын үзүүлэлт")),EMapAction::Ledger,UI::Close);
    auto TabName=[&](int32 I) { return Local(UI::Names[I],UI::NamesMN[I]); };
    const double Rail=L+162,Top=T+(Narrow ? 102 : 122);
    const double X=Narrow ? L+42 : L+330,Wide=R-X-54,C=X+Wide*.5;
    if (!Narrow)
    {
        Art.Flat({Rail,T+435},262,624,0x744421);
        Art.Flat({Rail,T+433},258,622,UI::Navy);
        for (int I=-1; I<=1; ++I)
            Art.Draw(Knot,Rail+I*78-42,Top+16,84,84,FLinearColor(.58f,.91f,1.f,.08f));
        Art.Draw(Tamga,Rail-47,Top+11,94,94);
        Label(TabName(UI::Power),{Rail,Top+124},18,UI::Gold,true,220);
        Label(Exact(Map->Power()),{Rail,Top+155},31,Ivory,true,222);
        Box(Rail-102,Top+187,204,1,0xce9950);
        Art.Draw(Finial,Rail-14,Top+173,28,28);
    }
    for (int32 I=0; I<=UI::Power; ++I)
    {
        const double Size=Narrow ? (Width-84)/3-6 : 224;
        const FVector2D P=Narrow ? FVector2D(X+Size*.5+(Size+8)*(I%3),Top+22+(I/3)*54) :
            FVector2D(Rail,Top+238+I*64);
        const bool Active=Tab==I;
        if (Active || Narrow || CityHover(P,Size,50))
        {
            if (Active) Art.Flat(P,Size+3,52,0xd09a4f);
            Art.Flat(P,Size,48,Active ? 0x117786 : UI::Navy,CityHover(P,Size,50));
        }
        const auto Mark=UI::Icons[I];
        Art.Draw(Mark,P.X-Size*.5+12,P.Y-14,28,28,I==UI::Power ? FLinearColor::White : FLinearColor(1,.68f,.27f));
        Label(TabName(I),{P.X-Size*.5+51,P.Y},19,Active?White:Ivory,false,Size-58);
        Button(P,Size,50,EMapAction::Ledger,I+1);
    }
    double Y=Narrow ? Top+134 : Top+14;
    auto Heading=[&](const FString& Caption) {
        const double Length=FMath::Min(Wide-54,LabelWidth(Caption,23));
        Label(Caption,{X,Y},23,UI::Teal,false,Length);
        Box(X+Length+16,Y,Wide-Length-16,1.5,Ochre);
        Art.Draw(Finial,X+Wide-13,Y-13,26,26);
        Y+=31;
    };
    auto Format=[&](int64 Value,EAttributeFormat Type) {
        FString Text=Exact(Value);
        if (Type==EAttributeFormat::Percent) Text+=TEXT("%");
        if (Type==EAttributeFormat::Hour) Text+=Local(TEXT(" / h"),TEXT(" / ц"));
        if (Type==EAttributeFormat::Day) Text+=Local(TEXT(" / day"),TEXT(" / хоног"));
        return Text;
    };
    const auto& Values=Map->Attributes();
    const auto& Buildings=Map->PowerRows();
    struct FLine { FString Name,Value; int32 Id=INDEX_NONE; bool Muted=false; };
    TArray<FLine> Lines;
    auto Row=[&](const FString& Key,const FString& Value,int32 Id=INDEX_NONE,bool Muted=false) {
        Lines.Add({Key,Value,Id,Muted});
    };
    const bool Inspect=Values.IsValidIndex(Ledger.Detail);
    if (IsPower)
    {
        const int64 Total=Map->Power();
        const double Mid=X+Wide*.5;
        const auto& Cat=PowerCategories[0];
        Heading(FTextTransformer::ToUpper(Local(TEXT("Power breakdown"),TEXT("Хүчний бүтэц"))));
        Label(Exact(Total),{X,Y+11},33,TextInk,false,Wide*.47);
        const int64 Pending=Map->PendingPower();
        const FString PendingText=FString(Local(TEXT("In progress   +"),TEXT("Баригдаж буй   +")))+Exact(Pending);
        Label(PendingText,{Mid+Wide*.25,Y+10},18,Green,true,Wide*.48);
        Y+=43;
        Box(X,Y,Wide,13,0xb59062);
        double Cursor=X;
        for (int32 I=0; I<int32(EPower::Count); ++I)
        {
            const auto& Category=PowerCategories[I];
            const int64 Amount=Map->Power(EPower(I));
            const double Part=Total ? Wide*(double(Amount)/Total) : 0.;
            if (Part>0) Box(Cursor,Y,Part,13,UI::Pigments[I]);
            Cursor+=Part;
            const double Left=X+(I%2)*(Wide*.5+6);
            const double LineY=Y+40+34*(I/2);
            Disc({Left+7,LineY},6,UI::Pigments[I],4);
            Label(Local(Category.Name,Category.Mongolian),{Left+22,LineY},17,TextInk,false,Wide*.27);
            Label(Exact(Amount),{Left+Wide*.40,LineY},18,UI::Teal,true,Wide*.18);
        }
        Y+=158;
        Heading(FTextTransformer::ToUpper(Local(Cat.Name,Cat.Mongolian)));
        Label(Local(TEXT("Building"),TEXT("Барилга")),{X+12,Y},16,Bronze,false,Wide*.33);
        Label(Local(TEXT("Level"),TEXT("Түвшин")),{X+Wide*.427,Y},16,Bronze,true,Wide*.105);
        Label(Local(TEXT("Count"),TEXT("Тоо")),{X+Wide*.53,Y},16,Bronze,true,Wide*.085);
        Label(Local(TEXT("Total"),TEXT("Нийт")),{X+Wide*.69,Y},16,Bronze,true,Wide*.17);
        Label(Local(TEXT("Next / one"),TEXT("Дараах / нэг")),{X+Wide*.894,Y},16,Bronze,true,Wide*.19);
        Y+=19;
    }
    else if (Inspect)
    {
        const auto& A=Values[Ledger.Detail];
        const FString What=A.Resource<0 ? FString() :
            FString(Local(Resources[A.Resource].Name,Resources[A.Resource].Mongolian))+TEXT("   ·   ");
        Heading(FTextTransformer::ToUpper(What+Local(A.Name,A.Mongolian)));
        if (A.Resource>=0 && (A.Format==EAttributeFormat::Hour || A.Format==EAttributeFormat::Day))
        {
            for (const auto& Contribution:Buildings)
            {
                const auto& Plan=Catalog[Contribution.Plan];
                if (int32(Plan.Output)!=A.Resource || !Contribution.Level) continue;
                const int64 Output=Plan.ProductionAt(Contribution.Level)*Contribution.Instances*
                    (A.Format==EAttributeFormat::Day ? 24 : 1);
                const FString Source=FString(Local(Plan.Name,Plan.Mongolian))+
                    Local(TEXT("   ·   Lv. "),TEXT("   ·   Түвшин "))+Exact(Contribution.Level)+
                    TEXT("   x ")+Exact(Contribution.Instances);
                Row(Source,Format(Output,A.Format));
            }
        }
        if (A.Id==TEXT("Power.Building") || A.Id==TEXT("TotalPower"))
        {
            for (const auto& Contribution:Buildings)
            {
                const auto& Plan=Catalog[Contribution.Plan];
                Row(FString(Local(Plan.Name,Plan.Mongolian))+TEXT("  x ")+Exact(Contribution.Instances),Exact(Contribution.Total));
            }
            if (A.Id==TEXT("TotalPower"))
                for (int32 I=1; I<int32(EPower::Count); ++I)
                    if (Map->Power(EPower(I))>0)
                        Row(Local(PowerCategories[I].Name,PowerCategories[I].Mongolian),Exact(Map->Power(EPower(I))));
        }
        if (A.Resource>=0 && (A.Id.ToString().StartsWith(TEXT("Potential.")) || A.Id.ToString().StartsWith(TEXT("Backpack."))))
        {
            if (A.Id.ToString().StartsWith(TEXT("Potential.")))
                Row(Local(TEXT("Available"),TEXT("Байгаа нөөц")),Exact(Map->Stock(A.Resource)));
            for (int32 I=0; I<ItemCount; ++I)
                if (int32(Items[I].Resource)==A.Resource && Map->Owned(I)>0)
                    Row(Exact(Items[I].Amount)+TEXT("  x  ")+Exact(Map->Owned(I)),Exact(Map->Owned(I)*Items[I].Amount));
        }
        Row(Local(TEXT("Base"),TEXT("Суурь утга")),Format(A.Base,A.Format));
        for (const auto& Mod:A.Modifiers)
        {
            FString Source=Local(Mod.Name,Mod.Mongolian);
            if (Mod.Expires>0) Source+=TEXT("  ·  ")+Countdown(Mod.Expires-Map->Now(),Mongolian);
            FString Modifier;
            if (Mod.Flat) Modifier=(Mod.Flat>0?TEXT("+"):TEXT(""))+Exact(Mod.Flat);
            if (Mod.Percent) Modifier+=FString(Mod.Percent>0?TEXT("  +"):TEXT("  "))+Exact(Mod.Percent)+TEXT("%");
            Row(Source,Modifier);
        }
        if (A.Modifiers.IsEmpty()) Row(Local(TEXT("No active modifiers"),TEXT("Идэвхтэй нэмэгдэл алга")),TEXT(""),INDEX_NONE,true);
        Row(Local(TEXT("Effective value"),TEXT("Эцсийн утга")),Format(A.Value,A.Format));
    }
    else
    {
        Heading(FTextTransformer::ToUpper(TabName(Tab)));
        if (!Tab)
        {
            Row(Local(TEXT("Settlement"),TEXT("Хот")),Local(TEXT("My city"),TEXT("Миний хот")));
            const APlayerState* OwnerState=Map->GetPlayerState<APlayerState>();
            const FString Player=OwnerState ? OwnerState->GetPlayerName() : FString();
            Row(Local(TEXT("Player"),TEXT("Тоглогч")),Player.IsEmpty() ? Local(TEXT("Unavailable"),TEXT("Боломжгүй")) : Player);
        }
        if (Tab==int32(EAttributeGroup::Economic))
        {
            const double Step=Wide/ResourceCount;
            for (int32 I=0; I<ResourceCount; ++I)
            {
                const FVector2D P(X+Step*(I+.5),Y+35);
                const bool Active=Ledger.Resource==I;
                const auto& Res=Resources[I];
                if (Active) Art.Flat(P,Step-6,78,UI::Teal);
                else Art.Slice(ParchmentCard,P.X-Step*.5+3,Y-4,Step-6,78,13);
                ItemIcon(P-FVector2D(0,12),I,43);
                Label(Local(Res.Name,Res.Mongolian),P+FVector2D(0,20),16,Active?Ivory:TextInk,true,Step-14);
                Button(P,Step-6,78,EMapAction::Ledger,UI::Resource+I);
            }
            Y+=87;
        }
        for (int32 I=0; I<Values.Num(); ++I)
        {
            const auto& A=Values[I];
            if (int32(A.Group)!=Tab || (A.Resource>=0 && Ledger.Resource!=A.Resource)) continue;
            Row(Local(A.Name,A.Mongolian),A.Available ? Format(A.Value,A.Format) :
                FString(Local(TEXT("Unavailable"),TEXT("Боломжгүй"))),A.Available ? I : INDEX_NONE,!A.Available);
        }
        Lines.StableSort([](const FLine& A,const FLine& D) { return !A.Muted && D.Muted; });
    }
    Ledger.Rows=IsPower ? Buildings.Num() : Lines.Num();
    Ledger.Step=IsPower ? 63 : 52;
    Ledger.Visible=FMath::Max(1,FMath::FloorToInt((B-82-Y)/Ledger.Step));
    const int32 Limit=FMath::Max(0,Ledger.Rows-Ledger.Visible);
    Ledger.First=FMath::Clamp(Ledger.First,0,Limit);
    const double Length=Ledger.Step*Ledger.Visible;
    Ledger.Bounds=FBox2D(FVector2D(X,Y),FVector2D(X+Wide,Y+Length));
    if (Limit)
    {
        const double Thumb=Length*Ledger.Visible/Ledger.Rows;
        Box(X+Wide+12,Y,4,Length,Ochre,.46f);
        Box(X+Wide+10,Y+(Length-Thumb)*Ledger.First/Limit,8,Thumb,UI::Teal);
    }
    for (int32 I=Ledger.First; I<FMath::Min(Ledger.First+Ledger.Visible,Ledger.Rows); ++I)
    {
        const double Mid=Y+Ledger.Step*(I-Ledger.First+.5);
        const FVector2D P(C,Mid);
        const bool Hover=!IsPower && Lines[I].Id>=0 && CityHover(P,Wide,Ledger.Step);
        Art.Slice(ParchmentCard,X,Mid-Ledger.Step*.5,Wide,Ledger.Step-3,14,Hover ? Lit : FLinearColor::White);
        if (IsPower)
        {
            const auto& Entry=Buildings[I];
            const auto& Plan=Catalog[Entry.Plan];
            BuildingArt({X+34,Mid-2},Entry.Plan,55);
            Label(Local(Plan.Name,Plan.Mongolian),{X+68,Mid},18,TextInk,false,Wide*.364-68);
            Label(Exact(Entry.Level),{X+Wide*.427,Mid},18,TextInk);
            Label(Exact(Entry.Instances),{X+Wide*.53,Mid},18,Bronze);
            Label(Exact(Entry.Total),{X+Wide*.69,Mid},18,UI::Teal,true,Wide*.184);
            Label(Entry.Gain>0 ? TEXT("+")+Exact(Entry.Gain) : FString(Local(TEXT("Max"),TEXT("Дээд"))),
                {X+Wide*.894,Mid},18,Green,true,Wide*.172);
        }
        else
        {
            const auto& Entry=Lines[I];
            Label(Entry.Name,{X+21,Mid-1},19,Entry.Muted ? Bronze : TextInk,false,Wide*.55);
            Label(Entry.Value,{X+Wide*.765,Mid-1},19,Entry.Muted ? Bronze : UI::Teal,true,Wide*.32);
            if (Entry.Id>=0)
            {
                for (int Sign:{-1,1}) Line({X+Wide-25,Mid+6*Sign},{X+Wide-19,Mid},Ochre,2);
                Button(P,Wide,Ledger.Step,EMapAction::Ledger,UI::Details+Entry.Id);
            }
        }
    }
    const double Bottom=B-48;
    const FVector2D Return(X+84,Bottom);
    ActionFaceAt(Return,168,43,EActionColor::Info,Inspect ? Local(TEXT("Back"),TEXT("Буцах")) :
        Local(TEXT("Close"),TEXT("Хаах")),18,Inspect ? InfoMark : Cross);
    Button(Return,168,43,EMapAction::Ledger,Inspect ? UI::Back : UI::Close);
    if (Limit)
    {
        const FString Interval=FString::Printf(TEXT("%d - %d  /  %d"),Ledger.First+1,Ledger.First+Ledger.Visible,Ledger.Rows);
        Label(Interval,{X+Wide-188,Bottom},17,Bronze,true,146);
        for (int I=0; I<2; ++I)
        {
            const FVector2D Point(X+Wide-84+I*58,Bottom);
            const bool Enabled=I ? Ledger.First<Limit : Ledger.First>0;
            Art.Flat(Point,48,42,Enabled?UI::Teal:ActionColors[int32(EActionColor::Disabled)],Enabled && CityHover(Point,48,42));
            const double Sign=I ? 1. : -1.;
            for (double D:{-1.,1.}) Line(Point+FVector2D(9*D,-5*Sign),Point+FVector2D(0,5*Sign),Ivory,3);
            if (Enabled) Button(Point,48,42,EMapAction::Ledger,I?UI::Down:UI::Up);
        }
    }
    if (!Ledger.Motion.IsOpen()) Hits.Reset();
}
