#include "SteppeHUD.h"
#include "SteppeFormat.h"
#include "SteppeUI.h"
#include "Engine/Canvas.h"
#include "CanvasTypes.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Internationalization/TextTransformer.h"

void ASteppeHUD::DrawUpgrade()
{
    using namespace SteppeCity;
    constexpr int32 HQ=int32(EBuilding::Headquarters);
    using namespace SteppeUI;
    const double Now=GetWorld()->GetTimeSeconds();
    if (Map->bUpgradeOpen)
    {
        if (!UpgradeMotion.IsOpen() || UpgradePlot!=Map->SelectedPlot) UpgradeMotion.Show(Now);
        UpgradePlot=Map->SelectedPlot;
        UpgradeDesign=Map->PlanAt(UpgradePlot);
        UpgradeLevel=Map->LevelAt(UpgradePlot);
    }
    else UpgradeMotion.Hide(Now);
    if (!UpgradeMotion.Visible(Now) || !IsSettlement(UpgradeDesign)) return;
    Hits.Reset();
    TGuardValue<float> Fade(Canvas->Canvas->AlphaModulate,UpgradeMotion.Opacity(Now));
    const int32 Design=UpgradeDesign;
    const auto& Plan=Catalog[Design];
    const int32 Level=UpgradeLevel,Target=Level+1;
    auto Rules=Plan.At(Target);
    Rules.Seconds=Map->BuildSeconds(Design,Target);
    Rules.Price=Map->BuildCost(Design,Target);
    const TCHAR* Reason=Map->bUpgradeOpen ? Map->UpgradeBlock(UpgradePlot) : nullptr;
    const bool Refill=NeedsResources(Reason);
    const bool Enabled=!Reason || Refill;
    TArray<FBuildingRequirement,TInlineAllocator<3>> Needs;
    if (Design!=HQ && Rules.HQRequired>0) Needs.Add({HQ,Rules.HQRequired});
    Needs.Append(Rules.RequiredBuildings.GetData(),Rules.RequiredBuildings.Num());

    constexpr double Width=1120,Gap=10;
    const double RowH=Needs.Num()==1 ? 104 : Needs.Num()==2 ? 86 : 78;
    const double CostH=Needs.IsEmpty() ? 150 : 134;
    const double CostTop=Needs.IsEmpty() ? 184 : 160;
    const double RowsTop=CostTop+CostH+60;
    const double BonusY=Needs.IsEmpty() ? CostTop+CostH+44 : RowsTop+Needs.Num()*(RowH+Gap)+24;
    const double Height=BonusY+196;
    const double Fit=FMath::Min3(1.,W/(Width+32),H/(Height+32))*(1.+.13*UpgradeMotion.Offset(Now));
    Scale*=Fit;
    Mouse/=Fit;
    W/=Fit;
    H/=Fit;
    const double C=W*.5,L=C-Width*.5,R=L+Width,T=(H-Height)*.5,B=T+Height;
    const double X=L+412,Wide=R-44-X,Footer=B-108;
    const double RuleWidth=FMath::Max(1.5,1./Scale);
    const FUpgradeArt Art{*this,UpgradeTrim,Scale};
    auto Section=[&](const FString& Text,double Y,double Reserve=0.) {
        const FString Heading=FTextTransformer::ToUpper(Text);
        const double Room=Wide-Reserve-58;
        Label(Heading,{X,Y},21,Bronze,false,Room);
        const double Start=X+FMath::Min(Room,LabelWidth(Heading,21))+17,End=X+Wide-Reserve-6;
        Box(Start,Y,End-Start,RuleWidth,Ochre);
        Disc({End,Y+.75},5,Ochre,4);
    };

    Box(0,0,W,H,Scrim,UpgradeMotion.ScrimOpacity(Now));
    const FString Name=Local(Plan.Name,Plan.Mongolian);
    const FString Title=Mongolian ? Name+TEXT("  ·  Сайжруулах") : TEXT("Upgrade ")+Name;
    PaperWindow({L,T},Width,Height,Title,EMapAction::ViewUpgrade,0,Footer);

    const double PortraitX=L+213;
    const double LevelY=Footer-104;
    const double Side=FMath::Min(343.,LevelY-T-137);
    const double ArtY=(T+105+LevelY-37)*.5;
    Art.Draw(Shade,PortraitX-Side*.54,ArtY+Side*.145,Side*1.08,Side*.36,FLinearColor(1,1,1,.86f));
    BuildingArt({PortraitX,ArtY},Design,Side);
    const FString CurrentLevel=FString(Local(TEXT("Level "),TEXT("Түвшин ")))+LexToString(Level);
    const double LevelWidth=FMath::Min(181.,LabelWidth(CurrentLevel,30));
    const FString NextText=LexToString(Target);
    const double NextWidth=FMath::Min(61.,LabelWidth(NextText,38));
    const double Arrow=PortraitX+(LevelWidth-NextWidth)*.5;
    Label(CurrentLevel,{Arrow-39-LevelWidth*.5,LevelY},30,TextInk,true,181);
    Art.Draw(NextLevel,Arrow-26,LevelY-15,52,32);
    Label(NextText,{Arrow+39+NextWidth*.5,LevelY},38,Green,true,61);
    Label(FString(Local(TEXT("Power    ·    Max level  "),TEXT("Хүч чадал    ·    Дээд түвшин  ")))+LexToString(Plan.MaxLevel),
        {PortraitX,LevelY+38},18,Bronze,true,300);

    PowerPreview({PortraitX,Footer-28},352,Design,Level,17);

    // Keep prices exact. Late levels stack the icon above the figures so
    // all five resources fit in a single row.
    int32 CountCost=0;
    for (int64 Amount:Rules.Price.Units) CountCost+=Amount>0;
    const double CellW=(Wide+Gap)/FMath::Max(1,CountCost)-Gap;
    FString Detail;
    bool Short=false;
    int32 Column=0;
    for (int32 I=0; I<ResourceCount; ++I)
    {
        const int64 Price=Rules.Price[I];
        if (!Price) continue;
        const int64 Stock=Map->Stock(I),Missing=FMath::Max<int64>(0,Price-Stock);
        Short|=Missing>0;
        const double Left=X+Column++*(CellW+Gap),Top=T+CostTop;
        const FVector2D Cell(Left+CellW*.5,Top+CostH*.5);
        const bool Hover=CityHover(Cell,CellW,CostH);
        Art.Slice(Missing ? ShortageCard : ParchmentCard,Left,Top,CellW,CostH,15,
            Hover ? FLinearColor(1.1f,1.12f,1.17f) : FLinearColor::White);
        const FString Balance=Missing ? FString(Local(TEXT("Need "),TEXT("Дутуу ")))+Exact(Missing) :
            FString(Local(TEXT("Have "),TEXT("Байгаа ")))+Compact(Stock,Mongolian);
        const uint32 Status=Missing ? Warning : Green;
        const auto& Resource=Resources[I];
        if (CountCost==1)
        {
            ItemIcon({Left+83,Cell.Y-2},I,98);
            Label(Exact(Price)+TEXT(" ")+Local(Resource.Name,Resource.Mongolian),
                {Left+150,Cell.Y-2},30,TextInk,false,CellW*.5-165);
            Box(Cell.X,Top+25,RuleWidth,CostH-52,Ochre,.8f);
            Label(Balance,{Cell.X+CellW*.25,Cell.Y-2},24,Status,true,CellW*.5-38);
        }
        else if (CountCost>3)
        {
            ItemIcon({Cell.X,Top+37},I,58);
            Label(Exact(Price),{Cell.X,Top+82},20,TextInk,true,CellW-13);
            // Keep large Mongolian unit names legible on five-resource rows.
            if (!Missing && LabelWidth(Balance,16)>CellW-12)
            {
                Art.Draw(CheckMark,Left+7,Top+100,18,18);
                Label(Compact(Stock,Mongolian),{Cell.X+10,Top+109},16,Status,true,CellW-32);
            }
            else Label(Balance,{Cell.X,Top+109},16,Status,true,CellW-12);
        }
        else
        {
            const double Icon=CountCost==3 ? 66 : CostH*.72;
            const double Start=Left+CellW*.24;
            const double TextX=Start+Icon*.5+13;
            const double Room=Left+CellW-TextX-12;
            ItemIcon({Start,Cell.Y-2},I,Icon);
            Label(Exact(Price),{TextX,Cell.Y-20},CountCost==3?26:36,TextInk,false,Room);
            Label(Balance,{TextX,Cell.Y+19},CountCost==3?18:22,Status,false,Room);
        }
        if (Hover)
        {
            Detail=FString(Local(Resource.Name,Resource.Mongolian))+TEXT("    ")+Exact(Stock)+TEXT(" / ")+Exact(Price);
        }
        Button(Cell,CellW,CostH,EMapAction::Packs,I);
    }
    if (Detail.IsEmpty() && Short) Detail=Local(TEXT("Select a resource to open packs"),TEXT("Нөөц дээр дарж багц нээнэ"));
    const double Hint=Detail.IsEmpty()?0.:FMath::Min(394.,LabelWidth(Detail,16)+18);
    Section(Local(TEXT("Upgrade cost"),TEXT("Зардал")),T+CostTop-27,Hint);
    if (Hint>0) Label(Detail,{X+Wide-(Hint-18)*.5,T+CostTop-27},16,TextInk,true,Hint-18);

    bool Unmet=false;
    if (!Needs.IsEmpty())
        Section(Local(Needs.Num()==1 ? TEXT("Requirement") : TEXT("Requirements"),TEXT("Шаардлага")),T+RowsTop-26);
    for (int32 I=0; I<Needs.Num(); ++I)
    {
        const auto& Need=Needs[I];
        const auto& Required=Catalog[Need.Plan];
        const int32 Have=Map->HighestLevel(Need.Plan);
        const bool Ready=Have>=Need.Level;
        Unmet|=!Ready;
        const double Top=T+RowsTop+I*(RowH+Gap),Mid=Top+RowH*.5-1;
        Art.Slice(ParchmentCard,X,Top,Wide,RowH,15);
        BuildingArt({X+65,Mid},Need.Plan,RowH-11);
        Box(X+126,Top+15,RuleWidth,RowH-32,Ochre,.8f);
        Label(Local(Required.Name,Required.Mongolian),{X+148,Mid-15},22,TextInk,false,Wide-308);
        Label(FString(Local(TEXT("Level "),TEXT("Түвшин ")))+FString::Printf(TEXT("%d / %d"),Have,Need.Level),
            {X+148,Mid+15},20,Ready?Green:Warning,false,Wide-308);
        if (Ready)
            Art.Draw(CheckMark,X+Wide-86,Mid-25,50,50);
        else
        {
            const FVector2D Go(X+Wide-77,Mid);
            Art.Action(Go,110,48,true,CityHover(Go,110,48));
            Label(Local(TEXT("Go"),TEXT("Очих")),Go,20,Ivory,true,84);
            Button(Go,110,48,EMapAction::GoToBuilding,Need.Plan);
        }
    }

    const double Stats=T+BonusY+36;
    if (Rules.Hourly || Rules.ProtectedEach)
    {
        const auto Current=Plan.At(Level);
        const int64 Old=Rules.Hourly ? Current.Hourly : Current.ProtectedEach;
        const int64 Next=Rules.Hourly ? Rules.Hourly : Rules.ProtectedEach;
        FString Stat=Local(TEXT("Protection per resource"),TEXT("Нөөц тус бүрийн хамгаалалт"));
        if (Rules.Hourly)
        {
            const auto& Resource=Resources[int32(Plan.Output)];
            Stat=FString(Local(Resource.Name,Resource.Mongolian))+Local(TEXT(" per hour"),TEXT(" / цаг"));
        }
        Section(Stat,T+BonusY);
        double Cursor=X;
        if (Rules.Hourly)
        {
            ItemIcon({X+17,Stats},int32(Plan.Output),34);
            Cursor+=46;
        }
        auto Term=[&](const FString& Text,uint32 Color) {
            constexpr double Limit=190;
            Label(Text,{Cursor,Stats},22,Color,false,Limit);
            Cursor+=FMath::Min(Limit,LabelWidth(Text,22))+20;
        };
        Term(Exact(Old),TextInk);
        Term(TEXT("+ ")+Exact(Next-Old),Green);
        Term(TEXT("= ")+Exact(Next),TextInk);
    }
    else if (Design==HQ)
    {
        Section(Local(TEXT("Rewards"),TEXT("Шагнал")),T+BonusY);
        Label(Local(TEXT("5 resource packs   ·   2 five-minute speedups"),TEXT("5 нөөцийн багц   ·   5 минутын 2 хурдасгуур")),
            {X,Stats},20,TextInk,false,Wide);
    }
    else
    {
        Section(Local(TEXT("Building info"),TEXT("Барилгын мэдээлэл")),T+BonusY);
        Label(Local(Plan.Description,Plan.DescriptionMN),{X,Stats},20,TextInk,false,Wide);
    }

    // The footer stays in the same place for all prerequisite and payment states.
    const double Y=Footer+49;
    ItemIcon({L+80,Y},ResourceCount,70);
    Label(Local(TEXT("Upgrade time"),TEXT("Хугацаа")),{L+133,Y-16},18,Bronze,false,211);
    Label(DurationText(Rules.Seconds,Mongolian),{L+133,Y+15},26,TextInk,false,211);
    if (Reason && !Refill)
    {
        const TCHAR* Why=Map->SaveReadOnly() ? Local(TEXT("Save unavailable"),TEXT("Хадгалах боломжгүй")) :
            Unmet ? Local(TEXT("Building requirements unmet"),TEXT("Барилгын шаардлага хангаагүй")) :
            Local(TEXT("Another upgrade is in progress"),TEXT("Өөр барилга сайжруулж байна"));
        Label(Why,{C,Y},19,Warning,true,411);
    }
    const FVector2D Order(R-189,Y);
    ActionFaceAt(Order,290,72,!Enabled ? EActionColor::Disabled : Refill ? EActionColor::Obtain : EActionColor::Build,
        Refill ? Local(TEXT("Replenish"),TEXT("Нөөц нөхөх")) : Local(TEXT("Upgrade"),TEXT("Сайжруулах")),
        25,Refill ? Parcel : Chevrons,true);
    if (Enabled) Button(Order,290,72,EMapAction::Upgrade);
    if (!Map->bUpgradeOpen) Hits.Reset();
}
