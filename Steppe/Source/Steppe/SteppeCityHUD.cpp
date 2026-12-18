#include "SteppeHUD.h"
#include "SteppeCity.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"

#include "SteppeFormat.h"

void ASteppeHUD::CityMarker()
{
    if (Map->Distance>=395) return;
    FVector2D P=Screen(SteppeCity::Home);
    if (P.X<0 || P.X>W || P.Y<0 || P.Y>H) return;
    double R=Screen(SteppeCity::Home+FVector2D(9.5,0)).X-P.X;
    double Top=Screen(SteppeCity::Home,14.7).Y;
    double Bottom=Screen(SteppeCity::Home-FVector2D(0,12.1)).Y;
    Button({P.X,(Bottom+Top)*.5},2*R,Bottom-Top,EMapAction::City,0,true);
    if (Map->Distance>180 || Map->Selected>=0 || Map->Shrine>=0) return;
    FVector2D Tag(P.X,Bottom+16);
    if (Tag.X<88 || Tag.X>W-88 || Tag.Y>H-19 || Tag.Y<21) return;
    bool Hover=FMath::Abs(Mouse.X-P.X)<FMath::Max(80.,R) && Mouse.Y>=Top && Mouse.Y<Tag.Y+18;
    Panel(Tag,158,34,Black,Hover);
    Label(Local(TEXT("My city"),TEXT("Миний хот")),Tag-FVector2D(33,0),17,White,true,74);
    Box(Tag.X+11,Tag.Y-10,1,20,White,.4f);
    Label(Local(TEXT("SPACE"),TEXT("ЗАЙ")),Tag+FVector2D(44,0),13,White,true,54);
    Button(Tag,158,34,EMapAction::City,0,true);
}

void ASteppeHUD::BuildMenu()
{
    using SteppeCity::Catalog;
    using SteppeCity::Exact;
    using SteppeCity::Compact;
    auto DurationText=[this](int64 Seconds) { return SteppeCity::DurationText(Seconds,Mongolian); };
    TimerJobs.Reset();
    if (OrderRevision!=Map->Revision())
    {
        OrderRevision=Map->Revision();
        OrderRequest=FGuid::NewGuid();
    }
    using SteppeCity::FPlan;
    using SteppeCity::ResourceCount;
    using SteppeCity::Resources;
    constexpr uint32 Gold=0xffcf79, Brass=0xb88646;
    constexpr uint32 Warning=0xffb08c, Ready=0xa7e8ba;
    Scale=SteppeCity::Scale(Canvas->SizeX,Canvas->SizeY);
    W=Canvas->SizeX/Scale;
    H=Canvas->SizeY/Scale;
    Mouse.X=Mouse.Y=-1;
    if (Map->GetMousePosition(Mouse.X,Mouse.Y)) Mouse/=Scale;
    const double L=W-SteppeCity::PanelWidth, Center=L+200;
    const double Field=Map->bCatalog ? L : W;
    auto Footprint=[](const FPlan& Plan) {
        // AGFutura Mon maps the multiplication sign to Cyrillic Che.
        return FString::Printf(TEXT("%dx%d"),Plan.Size,Plan.Size);
    };
    auto Name=[&](const FPlan& Plan) { return Local(Plan.Name,Plan.Mongolian); };
    auto StatusText=[&](const TCHAR* Reason,int32 HQ) -> FString {
        if (!Reason) return FString();
        if (FCString::Strcmp(Reason,TEXT("HQ required"))==0)
            return FString(Local(TEXT("Requires HQ level "),TEXT("Өргөөний түвшин ")))+LexToString(HQ);
        if (SteppeCity::NeedsResources(Reason))
            return Local(TEXT("Replenish resources"),TEXT("Нөөц нөхөх"));
        if (FCString::Strcmp(Reason,TEXT("Limit reached"))==0)
            return Local(Reason,TEXT("Тоо гүйцсэн"));
        if (FCString::Strcmp(Reason,TEXT("Building required"))==0)
            return Local(TEXT("Building level too low"),TEXT("Барилгын түвшин дутуу"));
        if (FCString::Strcmp(Reason,TEXT("Upgrade in progress"))==0)
            return Local(Reason,TEXT("Сайжруулж байна"));
        return Local(Reason,TEXT("Хадгалах боломжгүй"));
    };
    auto Price=[&](int32 Design,double X,double Y,double Width) {
        const auto Cost=Map->BuildCost(Design,1);
        int32 Count=0;
        for (int64 Amount:Cost.Units) Count+=Amount>0;
        if (!Count) Label(Local(TEXT("Free"),TEXT("Үнэгүй")),{X,Y},16,White,false);
        const double Step=FMath::Min(80.,Width/FMath::Max(1,Count));
        for (int32 I=0; I<ResourceCount; ++I)
        {
            if (!Cost[I]) continue;
            ItemIcon({X+10,Y},I,22);
            Label(Exact(Cost[I]),{X+25,Y},15,Map->Stock(I)<Cost[I]?Warning:White,false,Step-29);
            X+=Step;
        }
    };
    // The gold roof wheel repeats the crown on the headquarters.
    auto Wheel=[&](FVector2D P,double R) {
        Disc(P,R,Gold,32); Disc(P,R*.84,0x173349,32);
        for (int I=0; I<8; ++I)
        {
            double A=I*UE_PI*.25;
            Line(P,P+FVector2D(FMath::Cos(A),FMath::Sin(A))*R,Gold,1.65);
        }
        Disc(P,R*.47,0x173349);
        Disc(P,R*.32,Gold);
    };
    PlotControls(Field);
    DrawPowerBadge(Field);

    // Keep one row against the right edge of the lawn, clear of the open drawer.
    constexpr double Margin=16, CounterGap=5;
    const double Cell=FMath::Min(140.,(Field-(Field>=710?228.:0.)-2*Margin+CounterGap)/ResourceCount-CounterGap);
    const double Left=Field-Margin-ResourceCount*(Cell+CounterGap)+CounterGap;
    // Reserve the full icon in the hit box, but tuck the panel under its left edge.
    const double Icon=FMath::Min(56.,Cell*.44);
    const double Inset=Icon*.22, Height=Icon*.68;
    for (int32 I=0; I<ResourceCount; ++I)
    {
        const double X=Left+I*(Cell+CounterGap);
        const FVector2D Counter(X+Cell*.5,37);
        const int64 Amount=Map->Stock(I);
        Panel(Counter+FVector2D(Inset*.5,0),Cell-Inset,Height,Black);
        Button(Counter,Cell,Icon,EMapAction::Ignore);
        ItemIcon({X+Icon*.5,Counter.Y},I,Icon);
        const bool Full=Amount==SteppeCity::WalletMaxEach;
        Label(Compact(Amount,Mongolian),Counter+FVector2D(Icon*.5-3,0),
            Cell<108?15:18,Full?Gold:White,true,Cell-Icon-8,true);
        if (Full) Label(Local(TEXT("FULL"),TEXT("ДҮҮРЭН")),Counter+FVector2D(0,31),14,Gold,true,Cell-8,true);
    }
    if (Map->Preview>=0)
    {
        const int32 Design=Map->Preview;
        const auto& Plan=Catalog[Design];
        const bool Blocked=Map->HoverTile>=0 && !Map->CanPlace(Map->HoverTile);
        FString Hint=Map->MovingPlot() ? Local(TEXT("Release to move"),TEXT("Тавьж зөөнө")) :
            Local(TEXT("Click clear ground to build"),TEXT("Сул талбайд дарж барина"));
        if (Blocked) Hint=SteppeCity::Fits(Map->HoverTile,Design) ? Local(TEXT("Space occupied"),TEXT("Талбай эзэнтэй")) :
            Local(TEXT("Outside the build area"),TEXT("Талбайгаас гадна"));
        if (!Map->MovingPlot())
            if (const TCHAR* Reason=Map->BuildBlock(Design)) Hint=StatusText(Reason,Plan.HQFor(1));
        // Keep the entire lawn available for the drop, with a single unobtrusive hint.
        const FVector2D Tip(Field*.5,H-40);
        Panel(Tip,454,46,0x071929,true);
        Label(FString(Name(Plan))+TEXT("   ·   ")+Hint,Tip-FVector2D(46,0),17,Blocked?Warning:White,true,336);
        const FVector2D Cancel=Tip+FVector2D(178,0);
        Box(Cancel.X-47,Cancel.Y-13,1,26,Gold,.55f);
        Label(Local(TEXT("Cancel"),TEXT("Болих")),Cancel,16,CityHover(Cancel,92,46)?White:Gold,true,78);
        Button(Cancel,92,46,EMapAction::Cancel);
    }
    if (Map->bSaveFailed)
        Label(Local(TEXT("City save unavailable"),TEXT("Хадгалах боломжгүй")),{Field*.5,H-92},19,Warning,true,Field-32,true);
    if (!Map->bCatalog)
    {
        CornerControl({W-52,H-122},EHudGlyph::Hammer,EMapAction::Catalog);
        CornerControl({W-52,H-52},EHudGlyph::Globe,EMapAction::City);
        return;
    }
    // Single drawer, with all of a category's designs visible at once.
    Button({Center,H*.5},400,H,EMapAction::Ignore);
    for (int32 I=0; I<8; ++I) Box(L-2*I-2,0,2,H,0x101b23,.31f-.042f*I);
    Box(L,0,400,H,0x101f2c);
    Box(L,0,4,H,Brass);
    Box(L+1,0,1,H,Gold);
    Box(L+5,0,395,81,0x192f42);
    Box(L+5,79,395,1,0x675333);
    Wheel({L+45,40},20);
    Label(Local(TEXT("Buildings"),TEXT("Барилга")),{L+78,37},26,White,false,150);
    Label(FString(Local(TEXT("HQ "),TEXT("Өргөө ")))+LexToString(Map->HQLevel()),{L+284,39},17,Gold,true,108);
    const FVector2D Fold(W-39,39);
    if (CityHover(Fold,52,52)) Disc(Fold,20,0x345265);
    for (int Sign:{-1,1}) Line(Fold+FVector2D(-5,Sign*9),Fold+FVector2D(5,0),Gold,2.5);
    Button(Fold,52,52,EMapAction::Catalog);

    constexpr const TCHAR* Titles[]={TEXT("Main"),TEXT("Military"),TEXT("Economic"),TEXT("Special")};
    constexpr const TCHAR* TitlesMN[]={TEXT("Үндсэн"),TEXT("Цэрэг"),TEXT("Эдийн засаг"),TEXT("Тусгай")};
    static_assert(UE_ARRAY_COUNT(Titles)==SteppeCity::Groups);
    for (int32 I=0; I<SteppeCity::Groups; ++I)
    {
        const FVector2D P(L+63+I*92,111);
        const bool Selected=Map->CityGroup==I;
        Box(P.X-44,P.Y-18,88,36,Selected?0xb7894b:CityHover(P,88,36)?0x345265:0x1c3445);
        if (Selected)
        {
            Box(P.X-43,P.Y-17,86,34,0x624323);
            Box(P.X-43,P.Y+15,86,2,Gold);
        }
        Label(Local(Titles[I],TitlesMN[I]),P,15,White,true,78);
        Button(P,88,38,EMapAction::Category,I);
    }
    // Order only the visible rows. Art, inspection and placement all use the original plan ID.
    struct FBuildRow
    {
        int32 Index, Used, Limit;
        const TCHAR* Reason;
        int32 Rank() const
        {
            // Buildable first, then upcoming HQ unlocks, then full slots.
            if (!Reason || SteppeCity::NeedsResources(Reason)) return -1;
            return Used>=Limit ? MAX_int32 : SteppeCity::Catalog[Index].HQFor(1);
        }
    };
    TArray<FBuildRow,TInlineAllocator<16>> Plans;
    for (int32 I=0; I<SteppeCity::Count; ++I)
        if (SteppeCity::IsSettlement(I) && I!=SteppeCity::TowerPlan && int32(Catalog[I].Group)==Map->CityGroup)
            Plans.Add({I,Map->InstanceCount(I),Map->InstanceLimit(I),Map->BuildBlock(I)});
    Plans.StableSort([](const FBuildRow& A,const FBuildRow& B) {
        return A.Rank()<B.Rank();
    });
    const double Row=FMath::Min(106.,(H-178)/FMath::Max(Plans.Num(),1));
    for (int32 N=0; N<Plans.Num(); ++N)
    {
        const int32 I=Plans[N].Index;
        const auto& Plan=Catalog[I];
        const bool Short=SteppeCity::NeedsResources(Plans[N].Reason);
        const TCHAR* Reason=Short ? nullptr : Plans[N].Reason;
        const double Y=140+Row*(N+.5)-2;
        const bool Pick=(Map->Preview==I || Map->InspectedPlan==I) && Map->SelectedPlot<0;
        const bool Hover=CityHover({Center,Y},372,Row-4);
        Box(L+14,Y-Row*.5+2,372,Row-4,Pick?0x24505f:Hover?0x203e50:Reason?0x192d3d:0x1c3946);
        if (Pick || !Reason) Box(L+14,Y-Row*.5+2,3,Row-4,Pick?Gold:Ready);
        const double Size=Row*.62;
        if (CityIcons)
            DrawTexture(CityIcons,(L+59-Size*.5)*Scale,(Y-Row*.45)*Scale,Size*Scale,Size*Scale,
                (I%8)*.125f,(I/8)*.125f,.125f,.125f,FLinearColor(1,1,1,Reason&&!Hover?.7f:1.f));
        const double Gap=Row*.20;
        Label(Name(Plan),{L+91,Y-Gap},19,White,false,164);
        const double IconSide=22;
        SteppeUI::FUpgradeArt{*this,UpgradeTrim,Scale}.Draw(SteppeUI::Tamga,L+260,Y-Gap-11,IconSide,IconSide);
        Label(TEXT("+")+Exact(Plan.PowerAt(1)),{L+306,Y-Gap},15,Gold,true,47);
        Label(FString::Printf(TEXT("%d/%d"),Plans[N].Used,Plans[N].Limit),{W-44,Y-Gap},17,White,true,44);
        Label(Footprint(Plan),{W-44,Y+Gap},15,0xb8cbd6,true,44);
        // An unaffordable row offers one combined preview for every missing resource.
        Button({Center,Y},372,Row-4,Plans[N].Reason?EMapAction::InspectPlan:EMapAction::Preview,I);
        const double StatusY=Y+Gap, BarHeight=FMath::Min(28.,Row*.30);
        if (Reason)
        {
            const bool Locked=FCString::Strcmp(Reason,TEXT("HQ required"))==0;
            const bool Full=Plans[N].Used>0 && Plans[N].Used>=Plans[N].Limit;
            FString Status=StatusText(Reason,Plan.HQFor(1));
            if (Locked) Status=FString(Local(TEXT("Needs HQ "),TEXT("Өргөөний түвшин ")))+LexToString(Plan.HQFor(1));
            Label(Status,{L+100,StatusY},15,Warning,false,161);
            if (Locked || Full)
            {
                const FVector2D Go(L+299,StatusY);
                Box(Go.X-28,Go.Y-BarHeight*.5,56,BarHeight,CityHover(Go,56,BarHeight)?0x348895:0x24526a);
                Label(Local(TEXT("Go"),TEXT("Очих")),Go,15,White,true,50);
                Button(Go,56,BarHeight,EMapAction::GoToBuilding,Full?I:int32(SteppeCity::EBuilding::Headquarters));
            }
        }
        else
        {
            const FVector2D Build(L+107,StatusY);
            ActionFaceAt(Build,170,BarHeight,Short ? SteppeCity::EActionColor::Obtain : SteppeCity::EActionColor::Build,
                Short ? FString(Local(TEXT("Replenish"),TEXT("Нөөц нөхөх"))) :
                FString(Local(TEXT("Build   ·   "),TEXT("Барих   ·   ")))+DurationText(Map->BuildSeconds(I,1)),
                15,Short ? SteppeUI::Parcel : SteppeUI::Chevrons);
            Price(I,L+204,StatusY,128);
        }
    }
    if (Map->Preview>=0)
        Label(Local(TEXT("Right-click to cancel"),TEXT("Баруун товчоор цуцална")),{Center,H-19},15,White,true,364);
}
