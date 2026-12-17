#include "SteppeHUD.h"
#include "SteppeFormat.h"
#include "SteppeUI.h"
#include "Engine/Canvas.h"
#include "CanvasTypes.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"

void ASteppeHUD::BuildingArt(FVector2D P,int32 Design,double Side)
{
    if (!CityIcons || !SteppeCity::Valid(Design)) return;
    DrawTexture(CityIcons,(P.X-Side*.5)*Scale,(P.Y-Side*.5)*Scale,Side*Scale,Side*Scale,
        (Design%8)*.125f,(Design/8)*.125f,.125f,.125f);
}

void ASteppeHUD::ProgressLine(FVector2D Start,double Width,double Completed,bool OnPaper)
{
    const double Thickness=FMath::Max(3.,2./Scale);
    const double Y=Start.Y-Thickness*.5;
    Box(Start.X,Y,Width,Thickness,OnPaper ? 0xab763d : 0x092233,.85f);
    const double Length=Width*FMath::Clamp(Completed,0.,1.);
    if (Length>0) Box(Start.X,Y,Length,Thickness,OnPaper ? SteppeUI::Green : 0x72ffe3);
}

void ASteppeHUD::UpgradeArrow(FVector2D P,double Size,uint32 Color)
{
    const double R=Size*.5;
    FCanvasUVTri Head;
    Head.V0_Pos=(P+FVector2D(-R,R*.1))*Scale;
    Head.V1_Pos=(P-FVector2D(0,R))*Scale;
    Head.V2_Pos=(P+FVector2D(R,R*.1))*Scale;
    Head.V0_Color=Head.V1_Color=Head.V2_Color=FLinearColor::FromSRGBColor(FColor(Color>>16,Color>>8,Color,255));
    Canvas->K2_DrawTriangle(nullptr,{Head});
    Box(P.X-R*.45,P.Y,R*.9,R,Color);
}

void ASteppeHUD::PlotControls(double Field)
{
    using namespace SteppeCity;
    constexpr uint32 Ink=0x0b2537, Sun=0xffcf79, Mint=0x92f698;
    const int32 Selected=Map->SelectedPlot;
    const double Time=GetWorld()->GetTimeSeconds();
    const int32 VisiblePlot=Map->Preview<0 && !Map->bUpgradeOpen ? Selected : INDEX_NONE;
    if (Selection.Plot!=VisiblePlot)
    {
        if (Selection.Motion.IsOpen())
        {
            Outgoing=Selection;
            Outgoing.Motion.Hide(Time);
            Outgoing.Info.Hide(Time);
        }
        Selection={};
        Selection.Plot=VisiblePlot;
    }
    auto Jobs=Map->ActivePlots();
    // Draw the selected timer last. At a distance, neighbouring jobs share very
    // little screen space, so shrink those bars to fit their footprints.
    Jobs.Remove(Selected);
    if (Selected>=0 && Map->Preview<0) Jobs.Add(Selected);
    for (const int32 Plot:Jobs)
    {
        const int32 Design=Map->PlanAt(Plot);
        if (!IsSettlement(Design)) continue;
        const auto& Plan=Catalog[Design];
        const int32 Level=Map->LevelAt(Plot);
        const int64 Left=Map->RemainingAt(Plot);
        const bool Picked=Plot==Selected;
        const double Radius=Plan.Size*TileSize*50;
        FVector Ground=Location(Plot,Design);
        if (Design==int32(EBuilding::Watchtower) && Map->TowerCorner>=0)
        {
            const FVector Top=Map->RoofAt(Plot);
            Ground.X=Top.X;
            Ground.Y=Top.Y;
        }
        FVector2D Front,Side,Roof;
        if (!Map->ProjectWorldLocationToScreen(Ground-FVector(Radius,0,0),Front) ||
            !Map->ProjectWorldLocationToScreen(Ground+FVector(0,Radius,0),Side) ||
            !Map->ProjectWorldLocationToScreen(Map->RoofAt(Plot),Roof)) continue;
        Front/=Scale;
        Side/=Scale;
        Roof/=Scale;
        if (!Picked && (Front.X<0 || Front.X>Field || Front.Y<64 || Front.Y>H+20)) continue;
        const double Span=FMath::Max(0.,Side.X-Front.X);
        const double Width=Picked ? 196. : FMath::Clamp(2*Span-4,78.,164.);
        const double Height=Picked ? 32. : FMath::Clamp(Width*.21,20.,28.);
        // Leave room for the title and keep the action buttons off the lower-right tools.
        const double Y=FMath::Clamp(Front.Y+Height*.45,Picked?151.:86.,H-(Picked?152.:24.));
        const double Right=Field-(!Map->bCatalog && Y>H-350 ? 162. : 0.);
        const double X=FMath::Clamp(Front.X,Width*.5+6,Right-Width*.5-6);
        if (Left>0)
        {
            TimerJobs.Add(Plot,Map->JobAt(Plot));
            const bool Hover=Map->Preview<0 && CityHover({X,Y},Width,Height+6);
            const double Fill=FMath::Clamp(1.-double(Left)/FMath::Max<int64>(1,Map->DurationAt(Plot)),0.,1.);
            const double Start=X-Width*.5+Height, Track=Width-Height-3;
            ProgressLine({Start,Y+Height*.35},Track,Fill,false);
            FString Clock=Countdown(Left,Mongolian);
            if (Width<115 && Left<3600) Clock.RightInline(5);
            Label(Clock,{Start+Track*.5,Y-Height*.14},Picked?18:15,Hover?Sun:White,true,Track-4,true);
            const FVector2D Badge(Start-Height*.5,Y-1);
            if (Level)
            {
                UpgradeArrow(Badge-FVector2D(0,FMath::Sin(5*Time)*1.6),Height*.72,Mint);
                // A small pair of rising chevrons remains visible on the structure itself.
                const double Phase=FMath::Frac(Time*.82);
                const double Size=FMath::Clamp(Span*.12,5.,14.);
                for (int32 I=0; I<2; ++I)
                {
                    const FVector2D Tip(Front.X+Span*.65,Side.Y-Size*(.8+I+Phase));
                    const uint32 Color=(I==0)==(Phase<.5) ? Mint : 0x3fbe86;
                    for (int Sign:{-1,1})
                    {
                        const FVector2D End=Tip+FVector2D(Sign*Size,Size*.65);
                        Line(Tip,End,Ink,Size*.55);
                        Line(Tip,End,Color,Size*.32);
                    }
                }
            }
            else Glyph(Badge,EHudGlyph::Hammer,Height*.77);
            if (Map->Preview<0) Button({X,Y},Width,FMath::Max(36.,Height+6),EMapAction::Timer,Plot);
        }
        if (Plot!=VisiblePlot) continue;
        if (!Selection.Motion.IsOpen()) Selection.Motion.Show(Time);
        Selection.Design=Design;
        Selection.Level=Level;
        Selection.Busy=Left>0;
        Selection.X=Front.X;
        Selection.Y=Y;
        Selection.RoofY=Roof.Y;
        Selection.Right=Right;
        if (!Map->bBuildingInfo) Selection.Info.Hide(Time);
        else if (!Selection.Info.IsOpen()) Selection.Info.Show(Time);
    }
    if (Outgoing.Motion.Visible(Time)) DrawPlotPopup(Outgoing,Field,Time);
    if (Selection.Motion.Visible(Time)) DrawPlotPopup(Selection,Field,Time);
}

void ASteppeHUD::DrawPlotPopup(const FPlotPopup& Popup,double Field,double Time)
{
    using namespace SteppeCity;
    using namespace SteppeUI;
    TGuardValue<float> Fade(Canvas->Canvas->AlphaModulate,Popup.Motion.Opacity(Time));
    const int32 Plot=Popup.Plot,Design=Popup.Design,Level=Popup.Level;
    TGuardValue<int32> OwnerPlot(DrawingPlot,Plot);
    const bool Left=Popup.Busy;
    const auto& Plan=Catalog[Design];
    const double Y=Popup.Y;
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    const double Rise=Popup.Motion.Offset(Time);
    constexpr uint32 Sun=0xffcf79;
    const int32 Before=Hits.Num();
    const FString Name=Local(Plan.Name,Plan.Mongolian);
    const FString Rank=Level ? FString(Local(TEXT("Lv. "),TEXT("Түвшин ")))+LexToString(Level) :
        Local(TEXT("Building"),TEXT("Баригдаж байна"));
    const double NameWidth=FMath::Min(210.,LabelWidth(Name,20));
    const double RankWidth=FMath::Min(114.,LabelWidth(Rank,17));
    const double TitleWidth=NameWidth+RankWidth+64;
    const bool Headquarters=Design==int32(EBuilding::Headquarters);
    const double Margin=FMath::Max(Headquarters ? 243. : 191.,TitleWidth*.5+8);
    const double Center=FMath::Clamp(Popup.X,Margin,Popup.Right-Margin);
    const double Top=FMath::Clamp(Popup.RoofY-41.,102.,Y-50.)-18*Rise;
    const FVector2D Ribbon(Center,Top);
    const double Divider=Center+(NameWidth-RankWidth)*.5;
    Art.Flat(Ribbon,TitleWidth,44,0x173349);
    Art.Draw(SteppeUI::Pointer,Center-16,Top+10,32,24,FLinearColor::FromSRGBColor(FColor(20,45,64)));
    Box(Divider,Top-10,1,20,Sun,.55f);
    Label(Name,{Divider-13-NameWidth*.5,Top},20,Ivory,true,NameWidth);
    Label(Rank,{Divider+13+RankWidth*.5,Top},17,Sun,true,RankWidth);
    Button(Ribbon,TitleWidth,44,EMapAction::Cancel);

    // The actions slide out from the footprint. Hit boxes follow the visible controls.
    const bool Maxed=Level>=Plan.MaxLevel;
    const FString InfoText=Local(TEXT("Info"),TEXT("Мэдээлэл"));
    const FString MainText=Left ? Local(TEXT("Speed up"),TEXT("Хурдасгах")) :
        Local(TEXT("Upgrade"),TEXT("Сайжруулах"));
    const int32 Actions=1+int(!Maxed)+int(Headquarters);
    const double Wide=Headquarters ? 174. : 0.;
    const double ButtonWidth=FMath::Min(148.,(Field-Wide-42.)/(Maxed ? 1 : 2));
    const double Full=(Maxed?1:2)*ButtonWidth+Wide+10*(Actions-1);
    double Start=FMath::Clamp(Center-Full*.5,5.,Field-Full-5.);
    auto Action=[&](double Width,double Delay,FTrim Mark,const FString& Text,
        EActionColor Style,EMapAction What,int32 Index) {
        const double Offset=Popup.Motion.Offset(Time,Delay);
        const double Pop=1.+.18*Offset;
        const FVector2D P(Start+Width*.5,Y+(Left?61:38)+20*Offset);
        Start+=Width+10;
        ActionFaceAt(P,Width*Pop,50*Pop,Style,Text,18*Pop,Mark,false,
            What==EMapAction::BuildingInfo && Popup.Info.IsOpen());
        Button(P,Width*Pop,50*Pop,What,Index);
    };
    Action(ButtonWidth,0,InfoMark,InfoText,EActionColor::Info,EMapAction::BuildingInfo,0);
    if (Headquarters)
        Action(Wide,.015,StatsMark,Local(TEXT("City Attributes"),TEXT("Хотын үзүүлэлт")),
            EActionColor::Info,EMapAction::Attributes,0);
    if (!Maxed)
        Action(ButtonWidth,.025,Left?FastForward:Chevrons,MainText,
            Left?EActionColor::Speed:EActionColor::Build,Left?EMapAction::Speed:EMapAction::ViewUpgrade,Left?Plot:0);

    if (!Popup.Motion.IsOpen()) Hits.SetNum(Before,EAllowShrinking::No);
    if (!Popup.Info.Visible(Time)) return;

    const int32 BeforeInfo=Hits.Num();
    TGuardValue<float> InfoFade(Canvas->Canvas->AlphaModulate,Popup.Info.Opacity(Time));
    const bool Removable=Design!=int32(EBuilding::Headquarters);
    const double CardW=468,CardH=Removable?332:308;
    const double CardX=Center<Field*.5 ? FMath::Max(6.,Field-CardW-(Map->bCatalog?12:98)) : 10.;
    const bool Above=Y+100>H-CardH-96;
    const double CardY=(Above ? 88. : H-CardH-(CardX>16 && !Map->bCatalog ? 94. : 20.))
        -20*Popup.Info.Offset(Time);
    const FVector2D CardOrigin(CardX,CardY);
    Button(CardOrigin+FVector2D(CardW,CardH)*.5,CardW,CardH,EMapAction::Ignore);
    PaperWindow(CardOrigin,CardW,CardH,Name);
    BuildingArt(CardOrigin+FVector2D(79,125),Design,97);
    Label(Rank+FString::Printf(TEXT("    ·    %dx%d"),Plan.Size,Plan.Size),CardOrigin+FVector2D(150,107),18,Bronze,false,292);
    FString Benefit;
    if (Plan.ProductionAt(Level))
    {
        const auto& Resource=Resources[int32(Plan.Output)];
        Benefit=TEXT("+")+Exact(Plan.ProductionAt(Level))+TEXT(" ")+Local(Resource.Name,Resource.Mongolian)+Local(TEXT("/h"),TEXT("/ц"));
        ItemIcon(CardOrigin+FVector2D(166,149),int32(Plan.Output),34);
    }
    else if (Plan.ProtectionAt(Level))
        Benefit=FString(Local(TEXT("Protected per resource   "),TEXT("Нөөц тус бүрээс хамгаалах хэмжээ   ")))+Exact(Plan.ProtectionAt(Level));
    else
        Benefit=FString(Local(TEXT("Max level  "),TEXT("Дээд түвшин  ")))+LexToString(Plan.MaxLevel);
    const double TextX=Plan.ProductionAt(Level)?191:150;
    Label(Benefit,CardOrigin+FVector2D(TextX,149),18,Green,false,CardW-TextX-24);

    // Break at a word boundary so even the longer Mongolian entries get two full lines.
    const FString Description=Local(Plan.Description,Plan.DescriptionMN);
    int32 Split=Description.Len();
    if (LabelWidth(Description,17)>CardW-52)
    {
        Split/=2;
        while (Split<Description.Len() && Description[Split]!=' ') ++Split;
    }
    Label(Description.Left(Split),CardOrigin+FVector2D(CardW*.5,Split<Description.Len()?192:203),17,TextInk,true,CardW-52);
    if (Split<Description.Len())
        Label(Description.Mid(Split+1),CardOrigin+FVector2D(CardW*.5,214),17,TextInk,true,CardW-52);
    Box(CardX+24,CardY+232,CardW-48,1,Ochre);
    PowerPreview({CardX+CardW*.5,CardY+256},CardW-58,Design,Level,18);
    const double Bottom=CardY+(Removable?297:284);
    Label(Local(TEXT("Hold, then drag to move"),TEXT("Удаан дарж чирнэ")),{CardX+27,Bottom},16,Bronze,false,184);
    if (Removable)
    {
        const FVector2D Remove(CardX+332,Bottom);
        ActionFaceAt(Remove,216,40,EActionColor::Cancel,Local(TEXT("Remove without refund"),TEXT("Нөөц буцаалгүй буулгах")),16,Cross);
        Button(Remove,216,40,EMapAction::Remove);
    }
    if (!Popup.Info.IsOpen()) Hits.SetNum(BeforeInfo,EAllowShrinking::No);
}
