#include "SteppeHUD.h"
#include "SteppeUI.h"
#include "SteppeFormat.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "CanvasItem.h"
#include "EngineFontServices.h"
#include "Fonts/FontMeasure.h"
#include "Internationalization/TextTransformer.h"
#include "Misc/Paths.h"
#include "Misc/ConfigCacheIni.h"
#include "RenderUtils.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr uint32 Cream=0xfff1ce, Gold=0xffce73, Ink=0x142335;
constexpr float PanelOpacity=.65f;
constexpr double ResourceTagRange=90.;
constexpr uint32 ZoneColors[]={0x52e6ff,0x96e997,0xffda5c,0xff8060};
constexpr uint32 Tiers[]={0x78cbff,0x71f5d7,0xffbe54,0xff743d};
const TCHAR* SiteTierName(int32 Tier,bool Mongolian)
{
    for (const auto& Plan:SteppeCity::Catalog)
        if (Plan.Placement==SteppeCity::EPlacement::Holy && Plan.Tier==Tier) return Mongolian ? Plan.Mongolian : Plan.Name;
    return TEXT("");
}
// The grid stores language-independent region, zone and terrain IDs.
constexpr const TCHAR* Lands[][2]={
    {TEXT("Central Grasslands"),TEXT("Төвийн тал нутаг")}, {TEXT("Northern Rainforest"),TEXT("Хойд ширэнгэн ой")},
    {TEXT("Western Highlands"),TEXT("Баруун өндөрлөг")}, {TEXT("Volcanic Range"),TEXT("Галт уулсын нуруу")},
    {TEXT("Gobi Desert"),TEXT("Говь цөл")}, {TEXT("River Valley"),TEXT("Голын хөндий")}
};
constexpr const TCHAR* Zones[][2]={
    {TEXT("Starting zone"),TEXT("Эхлэх бүс")}, {TEXT("Development"),TEXT("Хөгжлийн бүс")},
    {TEXT("Contested"),TEXT("Маргаантай бүс")}, {TEXT("Core region"),TEXT("Төвийн бүс")}
};
const TCHAR* Levels[]={TEXT("1 – 2"),TEXT("3 – 5"),TEXT("6 – 8"),TEXT("9 – 10")};
const TCHAR* Roman[]={TEXT("I"),TEXT("II"),TEXT("III"),TEXT("IV")};
constexpr const TCHAR* Terrain[][2]={
    {TEXT("Meadow"),TEXT("Нуга")}, {TEXT("Forest"),TEXT("Ой")}, {TEXT("Rock"),TEXT("Хад")},
    {TEXT("Alpine"),TEXT("Өндөр уул")}, {TEXT("Sand"),TEXT("Элс")}, {TEXT("Water"),TEXT("Ус")},
    {TEXT("Ford"),TEXT("Гарам")}, {TEXT("Lava"),TEXT("Хайлмаг")}, {TEXT("Pass"),TEXT("Даваа")}
};

// Read both sides of the cut from the grid so the label follows the terrain
// even when the order of gate instances changes.
FString PassZones(const FSteppeGrid& Grid,FVector2D Point)
{
    int32 Low=4,High=1;
    for (int32 Y=-1; Y<=1; ++Y)
        for (int32 X=-1; X<=1; ++X)
        {
            const int32 Id=Grid.CellAt(Point+FVector2D(X*8,Y*8));
            if (Id==INDEX_NONE) continue;
            const int32 Zone=Grid.Cells[Id].Zone;
            Low=FMath::Min(Low,Zone);
            High=FMath::Max(High,Zone);
        }
    return FString::Printf(TEXT("%s – %s"),Roman[Low-1],Roman[High-1]);
}

FLinearColor Tint(uint32 C,float Alpha=1)
{
    FLinearColor Result=FLinearColor::FromSRGBColor(FColor(C>>16,C>>8,C,255));
    Result.A=Alpha;
    return Result;
}

double MeasureLabel(const FString& Text,const FSlateFontInfo& Font)
{
    return FEngineFontServices::Get().GetFontMeasure()->Measure(Text,Font).X;
}
}

ASteppeHUD::ASteppeHUD()
{
    static ConstructorHelpers::FObjectFinder<UTexture2D> Tag(TEXT("/Game/Art/T_ResourceTag.T_ResourceTag"));
    ResourceTag=Tag.Object;
}

void ASteppeHUD::BeginPlay()
{
    Super::BeginPlay();
    // Automated tours never read or overwrite the player's choice.
    if (!FParse::Param(FCommandLine::Get(),TEXT("SteppeCheck")))
        GConfig->GetBool(TEXT("Steppe.UI"),TEXT("Mongolian"),Mongolian,GGameUserSettingsIni);
    else
        Mongolian=FParse::Param(FCommandLine::Get(),TEXT("SteppeMN"));
    HudFont=NewObject<UFont>(this,NAME_None,RF_Transient);
    HudFont->FontCacheType=EFontCacheType::Runtime;
    HudFont->GetMutableInternalCompositeFont().DefaultTypeface.AppendFont(TEXT("Regular"),
        FPaths::ProjectContentDir()/TEXT("Fonts/AGFuturaMon.ttf"),EFontHinting::AutoLight,EFontLoadingPolicy::LazyLoad);
    CityGlyphs=LoadObject<UTexture2D>(nullptr,TEXT("/Game/City/T_CityHUD.T_CityHUD"));
    CityIcons=LoadObject<UTexture2D>(nullptr,TEXT("/Game/City/T_Icons.T_Icons"));
    UpgradeTrim=LoadObject<UTexture2D>(nullptr,TEXT("/Game/City/T_UpgradeTrim.T_UpgradeTrim"));
    UpgradeItems=LoadObject<UTexture2D>(nullptr,TEXT("/Game/City/T_UpgradeItems.T_UpgradeItems"));
    UpgradeParchment=LoadObject<UTexture2D>(nullptr,TEXT("/Game/City/T_UpgradeParchment.T_UpgradeParchment"));
}

void ASteppeHUD::ToggleLanguage()
{
    Mongolian=!Mongolian;
    Bag.Notice.Reset();
    if (FParse::Param(FCommandLine::Get(),TEXT("SteppeCheck"))) return;
    GConfig->SetBool(TEXT("Steppe.UI"),TEXT("Mongolian"),Mongolian,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

void ASteppeHUD::Box(double X,double Y,double Width,double Height,uint32 Color,float Alpha)
{
    DrawRect(Tint(Color,Alpha),X*Scale,Y*Scale,Width*Scale,Height*Scale);
}

void ASteppeHUD::Line(FVector2D A,FVector2D B,uint32 Color,double Thickness)
{
    DrawLine(A.X*Scale,A.Y*Scale,B.X*Scale,B.Y*Scale,Tint(Color),Thickness*Scale);
}

void ASteppeHUD::Disc(FVector2D P,double R,uint32 Color,int32 Sides)
{
    Canvas->K2_DrawPolygon(nullptr,P*Scale,FVector2D(R,R)*Scale,Sides,Tint(Color));
}

double ASteppeHUD::LabelWidth(const FString& Text,double Size) const
{
    const int32 Raster=FMath::Max(10,FMath::RoundToInt(Size*Scale));
    return MeasureLabel(Text,FSlateFontInfo(HudFont.Get(),Raster*.75f))/Scale;
}

void ASteppeHUD::Label(const FString& Text,FVector2D P,double Size,uint32 Color,bool Center,double MaxWidth,bool Outline)
{
    // Cache whole pixel sizes even while the camera or a popup is animating.
    const double Pixels=Size*Scale;
    int32 Raster=FMath::Max(10,FMath::RoundToInt(Pixels));
    FSlateFontInfo Font(HudFont.Get(),Raster*.75f);
    double Fit=Outline ? Pixels/Raster : 1.;
    if (MaxWidth>0)
    {
        const double Room=MaxWidth*Scale;
        double Width=MeasureLabel(Text,Font);
        // Re-rasterize long labels at their fitted size before any fractional
        // scaling. Outlined world markers need to scale continuously with zoom.
        if (!Outline && Width>Room && Raster>10)
        {
            Raster=FMath::Max(10,FMath::FloorToInt(Raster*Room/Width));
            Font.Size=Raster*.75f;
            Width=MeasureLabel(Text,Font);
        }
        if (Width>0) Fit=FMath::Min(Fit,Room/Width);
    }
    // Optically center AGFutura Mon and snap moving labels to whole pixels.
    const FVector2D Anchor(FMath::RoundToDouble(P.X*Scale),FMath::RoundToDouble(P.Y*Scale+.05*Raster*Fit));
    FCanvasTextStringViewItem Item(Anchor,Text,Font,Tint(Color));
    Item.Scale=FVector2D(Fit,Fit);
    if (Outline)
    {
        Item.bOutlined=true;
        Item.OutlineColor=Tint(Black,.9f);
    }
    Item.bCentreX=Center;
    Item.bCentreY=true;
    Canvas->DrawItem(Item);
}

void ASteppeHUD::Glyph(FVector2D P,EHudGlyph Slot,double Side,FLinearColor Color)
{
    DrawTexture(CityGlyphs,(P.X-Side*.5)*Scale,(P.Y-Side*.5)*Scale,Side*Scale,Side*Scale,
        int32(Slot)*.25f,0,.25f,1,Color);
}

void ASteppeHUD::CornerControl(FVector2D P,EHudGlyph Slot,EMapAction Action,int32 Index)
{
    const double Side=CityHover(P,64,64)?48:43;
    // Trace the white strokes so the control stays legible against bright roofs.
    for (FVector2D Offset : {FVector2D(-1.25,0),FVector2D(1.25,0),FVector2D(0,-1.25),FVector2D(0,2)})
        Glyph(P+Offset,Slot,Side,FLinearColor(0,0,0,.48f));
    Glyph(P,Slot,Side);
    Button(P,64,64,Action,Index);
}

void ASteppeHUD::ItemIcon(FVector2D P,int32 Slot,double Side)
{
    // RebuildUpgradeHUD packs EResource order, with the hourglass in the None slot.
    static_assert(SteppeCity::ResourceCount+1==3*2);
    check(Slot>=0 && Slot<=SteppeCity::ResourceCount);
    DrawTexture(UpgradeItems,(P.X-Side*.5)*Scale,(P.Y-Side*.5)*Scale,Side*Scale,Side*Scale,
        (Slot%3)/3.f,(Slot/3)*.5f,1/3.f,.5f);
}

void ASteppeHUD::Panel(FVector2D P,double Width,double Height,uint32 Color,bool Hover)
{
    // Nine-slice the final mask in CityHUD.svg. The corners stay circular on
    // wide panels and each pixel receives the translucent fill exactly once.
    constexpr double Corner=6;
    constexpr float UV[]={2,6,26,30};
    constexpr float Slot=int32(EHudGlyph::Panel)*32;
    const double X[]={0,Corner,Width-Corner,Width};
    const double Y[]={0,Corner,Height-Corner,Height};
    const FVector2D Origin=P-FVector2D(Width,Height)*.5;
    const FLinearColor Fill=Tint(Color,Hover ? .85f : PanelOpacity);
    for (int32 Row=0; Row<3; ++Row)
        for (int32 Col=0; Col<3; ++Col)
            DrawTexture(CityGlyphs,(Origin.X+X[Col])*Scale,(Origin.Y+Y[Row])*Scale,
                (X[Col+1]-X[Col])*Scale,(Y[Row+1]-Y[Row])*Scale,
                (Slot+UV[Col])/128.f,UV[Row]/32.f,(UV[Col+1]-UV[Col])/128.f,(UV[Row+1]-UV[Row])/32.f,Fill);
}

// Clipped corners, recessed brass frame and a short shadow in reference screen units.
void ASteppeHUD::Frame(FVector2D P,double Width,double Height,uint32 Trim)
{
    auto Layer=[&](double Inset,double Drop,uint32 C,float Alpha)
    {
        double X=P.X-Width*.5+Inset,Y=P.Y-Height*.5+Inset+Drop;
        double L=Width-2*Inset,B=Height-2*Inset;
        double Bevel=FMath::Min(8.,B*.22);
        Box(X,Y+Bevel,L,B-2*Bevel,C,Alpha);
        for (int32 I=0; I<4; ++I)
        {
            double Gap=Bevel*(4-I)/4;
            Box(X+Gap,Y+Bevel*I/4,L-2*Gap,Bevel/4+.1,C,Alpha);
            Box(X+Gap,Y+B-Bevel*(I+1)/4,L-2*Gap,Bevel/4+.1,C,Alpha);
        }
    };
    Layer(0,3,0x0d1922,.44f);
    Layer(0,0,0x36291e,1);
    Layer(1.5,0,Trim,1);
    Layer(3,0,Ink,1);
}

void ASteppeHUD::MapButton()
{
    const FVector2D P(338,41);
    const bool Hover=FMath::Abs(Mouse.X-P.X)<93 && FMath::Abs(Mouse.Y-P.Y)<26;
    Panel(P,186,52,Black,Hover);
    if (Map->Overhead())
    {
        Line({263,41},{287,41},White,3);
        Line({263,41},{273,31},White,3);
        Line({263,41},{273,51},White,3);
    }
    else Glyph({274,41},EHudGlyph::Globe,29);
    Label(Map->Overhead()?Local(TEXT("RETURN"),TEXT("БУЦАХ")):Local(TEXT("WORLD MAP"),TEXT("ГАЗРЫН ЗУРАГ")),{357,41},16,White,true,126);
    Button(P,186,52,EMapAction::Toggle);
}

// The paired blue roofs, sunlit stone and dark arch echo the gatehouse mesh.
void ASteppeHUD::PassGlyph(FVector2D P)
{
    Box(P.X-15,P.Y-6,30,17,Ink);
    Box(P.X-13,P.Y-3,26,11,0xbf8147);
    Box(P.X-13,P.Y-3,26,2,Gold);
    for (double X:{P.X-9,P.X+9})
    {
        Box(X-4,P.Y-4,8,12,0xffda86);
        Box(X-1.5,P.Y-1,3,5,0x205874);
        Disc({X,P.Y-6},8.5,Ink,4);
        Disc({X,P.Y-6},6,0x299cd4,4);
        Box(X-6,P.Y-5,12,2,Ink);
        Box(X-6,P.Y-6,12,2,Cream);
        Box(X-1,P.Y-12,2,3,Gold);
    }
    Disc({P.X,P.Y+4},4,Ink,12);
    Box(P.X-4,P.Y+4,8,6,Ink);
}

void ASteppeHUD::PassTag(FVector2D P,int32 Index)
{
    P.X=FMath::Clamp(P.X,116.,W-116.);
    Frame(P,220,33,Gold);
    Label(Local(TEXT("Mountain pass"),TEXT("Уулын даваа")),P-FVector2D(36,0),15,White,true,124);
    Box(P.X+32,P.Y-8,1,16,0x8a704a);
    Label(PassZones(Map->Grid,Map->Grid.Gates[Index]),P+FVector2D(70,0),15,White,true,62);
    Button(P,220,34,EMapAction::Gate,Index,true);
}

// Keep the silhouettes legible inside even the smallest atlas marker.
void ASteppeHUD::SiteGlyph(FVector2D P,ESiteKind Kind,double Size,uint32 Color)
{
    auto At=[&](double X,double Y) { return P+FVector2D(X,Y)*Size; };
    auto Stroke=[&](double X,double Y,double U,double V) {
        Line(At(X,Y),At(U,V),Color,Size*.27);
    };
    switch (Kind)
    {
    case ESiteKind::Heaven:
        Disc(At(0,-.53),.32*Size,Color);
        Stroke(-.5,.12,.5,.12);
        Stroke(-.83,.66,.83,.66);
        break;
    case ESiteKind::Wolf:
        for (double X:{-1.,1.})
        {
            Stroke(0,.86,X*.78,-.15);
            Stroke(X*.78,-.1,X*.75,-.84);
            Stroke(X*.75,-.8,0,-.3);
        }
        break;
    case ESiteKind::Spring:
        Disc(At(0,.02),Size*.46,Color);
        Stroke(0,-.85,-.33,0); Stroke(0,-.85,.33,0);
        Stroke(-.66,.77,.66,.77);
        break;
    case ESiteKind::Gate:
        for (double X:{-.64,.64})
        {
            Stroke(X,.69,X,-.24);
            Stroke(X,-.2,0,-.8);
        }
        Disc(At(0,.25),.18*Size,Color);
        break;
    case ESiteKind::Golden:
    case ESiteKind::Black:
    case ESiteKind::White:
        Stroke(0,-.57,0,.92);
        Stroke(-.65,-.39,.65,-.39);
        for (double X:{-.48,.48}) Stroke(X,-.39,X,.32);
        if (Kind==ESiteKind::Golden) Disc(At(0,-.68),Size*.33,Gold,4);
        if (Kind==ESiteKind::White) Disc(At(0,-.71),Size*.27,Cream);
        if (Kind==ESiteKind::Black) Stroke(-.3,-.8,.3,-.8);
        break;
    case ESiteKind::Peak:
        Stroke(-.85,.6,0,-.71); Stroke(0,-.71,.85,.6);
        Stroke(-.75,.55,.75,.55);
        break;
    case ESiteKind::Ancestors:
        Stroke(-.61,.64,-.61,-.23); Stroke(0,.64,0,-.78); Stroke(.61,.64,.61,-.23);
        break;
    case ESiteKind::Lake:
        for (double X:{-.95,.95})
        {
            Stroke(X,0,0,-.64); Stroke(X,0,0,.64);
        }
        Disc(P,Size*.22,Cream);
        break;
    case ESiteKind::Flame:
        Disc(At(0,.17),Size*.64,Color);
        Line(At(-.35,0),At(.17,-.9),Color,Size*.57);
        Disc(At(.07,.29),Size*.3,Cream);
        break;
    case ESiteKind::Palace:
        Stroke(-.91,-.04,0,-.56); Stroke(0,-.56,.91,-.04);
        Stroke(-.68,-.1,-.68,.57); Stroke(.68,-.1,.68,.57);
        Stroke(-.8,.55,.8,.55); Stroke(-.2,-.82,.2,-.82);
        break;
    default: break;
    }
}

void ASteppeHUD::SiteTag(FVector2D P,int32 Index)
{
    const auto& Site=Map->Grid.Sites[Index];
    const FString& Name=Mongolian?Site.Mongolian:Site.Name;
    const double Width=FMath::Min(W-12,LabelWidth(Name,15)+62);
    const uint32 Color=Tiers[Site.Tier-1];
    P.X=FMath::Clamp(P.X,Width*.5+6,W-Width*.5-6);
    Frame(P,Width,33,Color);
    Label(Roman[Site.Tier-1],P+FVector2D(19-Width*.5,0),14,White,true,26);
    Label(Name,P+FVector2D(13,0),15,White,true,Width-52);
    Button(P,Width,34,EMapAction::Site,Index,true);
}

void ASteppeHUD::Button(FVector2D P,double Width,double Height,EMapAction Action,int32 Index,bool World)
{
    FVector2D Extent(Width*.5,Height*.5);
    Hits.Add(FHit{FBox2D(P-Extent,P+Extent),Action,Index,World,DrawingPlot});
}

const ASteppeHUD::FHit* ASteppeHUD::HitTest(FVector2D P) const
{
    for (int32 I=Hits.Num()-1; I>=0; --I)
    {
        const auto& Hit=Hits[I];
        // Selection can change twice between draws. A dismissed popup must
        // release its hit area even before the next canvas pass.
        if (Hit.SelectionPlot>=0 && (Map->SelectedPlot!=Hit.SelectionPlot || Map->Preview>=0)) continue;
        if (Hit.Box.IsInside(P)) return &Hit;
    }
    return nullptr;
}

FVector2D ASteppeHUD::Screen(FVector2D P,double Lift) const
{
    FVector V=Project(Map->Grid.World(P,Lift));
    return V.Z>0 ? FVector2D(V.X,V.Y)/Scale : FVector2D(-10000,-10000);
}

void ASteppeHUD::Tap(FVector2D Pixel)
{
    if (!Map || !Map->bReady) return;
    const FVector2D P=Pixel/Scale;
    if (const auto* Hit=HitTest(P))
    {
        if (!Hit->World && Hit->Action!=EMapAction::Ignore) Chime(false);
        switch (Hit->Action)
        {
        case EMapAction::Power: OpenLedger(true); break;
        case EMapAction::Attributes: OpenLedger(false); break;
        case EMapAction::Ledger: LedgerTap(Hit->Index); break;
        case EMapAction::Backpack: BackpackTap(Hit->Index); break;
        case EMapAction::Packs: OpenPacks(Hit->Index); break;
        case EMapAction::Timer:
        case EMapAction::Speed: OpenSpeedups(TimerJobs.FindRef(Hit->Index)); break;
        case EMapAction::Upgrade:
            if (!Map->bUpgradeOpen || Map->SelectedPlot!=UpgradePlot) break;
            if (SteppeCity::NeedsResources(Map->UpgradeBlock(UpgradePlot)))
                OpenReplenish(UpgradeDesign,UpgradePlot);
            else if (Map->OrderUpgrade(UpgradePlot,OrderRevision,OrderRequest))
                Map->Action(EMapAction::ViewUpgrade);
            break;
        default: Map->Action(Hit->Action,Hit->Index); break;
        }
        return;
    }
    if (BackpackActive() || Ledger.Motion.IsOpen()) return;
    if (Map->bCity) { Map->CityTap(Pixel); return; }
    if (Map->bSurvey)
    {
        FVector2D Point;
        Map->Inspect(Map->GroundPoint(Pixel,Point) ? Map->Grid.CellAt(Point) : INDEX_NONE);
        return;
    }
    if (Map->Overhead())
    {
        FVector2D Point;
        if (Map->GroundPoint(Pixel,Point)) Map->Travel(Point,145,true);
        return;
    }
    Map->Select();
}

void ASteppeHUD::Markers()
{
    const auto& Grid=Map->Grid;
    const double D=Map->Distance;
    auto Visible=[&](FVector2D P,double Gap=12.) {
        return P.X>Gap && P.Y>Gap && P.X<W-Gap && P.Y<H-Gap && (P.X>210 || P.Y>85);
    };
    if (D>=395)
    {
        for (int32 I=0; I<Grid.Gates.Num(); ++I)
        {
            FVector2D P=Screen(Grid.Gates[I]);
            if (!Visible(P,18.)) continue;
            PassGlyph(P);
            Button(P,36,28,EMapAction::Gate,I,true);
        }
    }
    for (int32 I=Grid.Sites.Num()-1; I>=0; --I)
    {
        const auto& S=Grid.Sites[I];
        FVector2D P=Screen(S.Point);
        uint32 Color=Tiers[S.Tier-1];
        if (D<395)
        {
            if (!Visible(P,0.)) continue;
            // Project the footprint and the crown separately as the camera tilts.
            const double R=17.*S.Scale;
            double Half=FMath::Max(22.,Screen(S.Point+FVector2D(R,0)).X-P.X);
            double Top=Screen(S.Point+FVector2D(0,R)).Y;
            double Bottom=Screen(S.Point-FVector2D(0,R)).Y;
            Button({P.X,(Bottom+Top)*.5},Half*2,Bottom-Top,EMapAction::Site,I,true);
            double Crown=Screen(S.Point,20.*S.Scale).Y;
            if (Crown>=0 && Crown<Top)
                Button({P.X,(P.Y+Crown)*.5},Half*1.25,P.Y-Crown,EMapAction::Site,I,true);
        }
        else if (Visible(P))
        {
            double R=8+S.Tier*2;
            Disc(P,R+2,Ink); Disc(P,R,Color); Disc(P,R-2,Ink);
            SiteGlyph(P,S.Kind,R-3,Color);
            Button(P,2*R+4,2*R+4,EMapAction::Site,I,true);
        }
    }
    // Worksites stay clickable beyond the close view where their tags appear.
    if (D<215)
    {
        for (int32 Id:Grid.Nodes)
        {
            FVector2D P=Grid.Centre(Id);
            if (FVector2D::DistSquared(P,Map->Focus)>D*D*FMath::Square(1.1*W/H+1.)) continue;
            FVector2D Base=Screen(P);
            if (!Visible(Base,0.)) continue;
            const auto& Cell=Grid.Cells[Id];
            const double Radius=Cell.NodeRadius();
            const FVector2D Rim=P+FVector2D(Radius,0);
            const double R=Screen(Rim,Grid.Height(P)-Grid.Height(Rim)).X-Base.X;
            const double HitRadius=FMath::Max(12.,R);
            Button(Base-FVector2D(0,HitRadius*.24),2*HitRadius,2*HitRadius,EMapAction::Node,Id,true);
            if (D>=ResourceTagRange || !ResourceTag) continue;

            // Project a fixed point on the footprint and size the entire tag from its radius.
            const FVector2D Anchor=P+FVector2D(.60,-.60)*Radius;
            const FVector2D Number=Screen(Anchor,Grid.Height(P)-Grid.Height(Anchor));
            const double Size=.52*R;
            // The pendant fills the middle 64% of the square. Its round face sits below the loop.
            const FVector2D Center=Number-FVector2D(0,.16*Size);
            if (!Visible(Center,Size*.5)) continue;
            const FVector2D Origin=(Center-FVector2D(Size*.5,Size*.5))*Scale;
            const double Pixels=Size*Scale;
            const double Pad=Pixels*.032;
            DrawTexture(ResourceTag,Origin.X-Pad,Origin.Y-Pad*.5,Pixels+2*Pad,Pixels+2*Pad,0,0,1,1,Tint(0x170d05,.76f));
            DrawTexture(ResourceTag,Origin.X,Origin.Y,Pixels,Pixels,0,0,1,1);
            Label(FString::FromInt(Cell.Level),Number,Size*(Cell.Level<10 ? .48 : .35),White,true,Size*.45,true);
            Button(Center,.64*Size,Size,EMapAction::Node,Id,true);
        }
    }
}

void ASteppeHUD::Atlas()
{
    static const FVector2D Places[]={{1095,1536},{1020,1965},{-45,853},{2170,1108},{1043,-355},{1132,293}};
    for (int32 I=0; I<6; ++I)
    {
        const FString Text=FTextTransformer::ToUpper(FString(Lands[I][Mongolian]));
        FVector2D P=Screen(Places[I]);
        const double L=LabelWidth(Text,13.5)+32;
        Frame(P,L,31);
        Label(Text,P,13.5,White,true,L-18);
        Button(P,L,32,EMapAction::Region,I,true);
    }
    for (int32 I=0; I<4; ++I)
    {
        FVector2D A=Map->Starts[I];
        A.Y=I<2?2228:-112;
        FVector2D P=Screen(A);
        Frame(P,94,31,ZoneColors[0]);
        Label(FString(Local(TEXT("START "),TEXT("ЭХЛЭЛ ")))+FString::Chr('A'+I),P,14,White,true,78);
        Button(P,94,32,EMapAction::Start,I,true);
    }
    if (W-H<485 || Map->Distance<Map->Limit*.975) return;
    const double L=(W-H)*.25, R=W-L, Mid=H*.5;
    for (double X:{L,R}) Button({X,Mid},232,370,EMapAction::Ignore);
    Frame({L,Mid},232,370);
    Frame({R,Mid},232,370);
    Label(Local(TEXT("LEVEL ZONES"),TEXT("БҮСИЙН ТҮВШИН")),{L,Mid-151},17,White);
    Label(Local(TEXT("HOLY SITES"),TEXT("ТАХИЛГАТ ГАЗРУУД")),{R,Mid-151},17,White);
    for (double X:{L,R})
    {
        Box(X-92,Mid-126,184,1,0x665537);
        Box(X-92,Mid+74,184,1,0x665537);
        Disc({X,Mid+74},4,Gold,4);
    }
    for(int32 I=0; I<4; ++I)
    {
        double Y=Mid-105+I*36;
        Box(L-104,Y-8,3,16,ZoneColors[I]);
        Label(Roman[I],{L-83,Y},15,White,true,28);
        Label(Zones[I][Mongolian],{L-62,Y},15,White,false,108);
        Label(Levels[I],{L+77,Y},15,White,true,50);
        Button({L,Y},219,35,EMapAction::Zone,I);
        Y=Mid-99+I*46;
        Disc({R-83,Y},11,Tiers[I]); Disc({R-83,Y},8,0x213545);
        Label(Roman[I],{R-83,Y},10,White,true,16);
        Label(SiteTierName(I+1,Mongolian),{R-62,Y},15,White,false,126);
        int32 Count=0;
        for (const auto& Site:Map->Grid.Sites) Count+=Site.Tier==I+1;
        Label(FString::FromInt(Count),{R+83,Y},16,White);
        Button({R,Y},219,45,EMapAction::Tier,I);
    }
    Box(L-92,Mid+23,184,1,0x665537);
    PassGlyph({L-86,Mid+48});
    Label(Local(TEXT("Mountain passes"),TEXT("Уулын даваа")),{L-62,Mid+48},15,White,false,126);
    Label(FString::FromInt(Map->Grid.Gates.Num()),{L+83,Mid+48},16,White);
    Label(Local(TEXT("NEAREST RESOURCE"),TEXT("ОЙРЫН НӨӨЦ")),{L,Mid+99},14,White,true,204);
    Label(Local(TEXT("STARTING AREAS"),TEXT("ЭХЛЭХ БҮСҮҮД")),{R,Mid+99},14,White);
    for(int32 I=0; I<SteppeCity::ResourceCount; ++I)
    {
        FVector2D P(L+(I-2)*41,Mid+141);
        Disc(P,19,0x31495b); ItemIcon(P,I,32);
        Button(P,41,42,EMapAction::Find,I);
        if ((P-Mouse).Size()<20)
        {
            Panel({L,Mid+205},108,32,Black);
            const auto& Resource=SteppeCity::Resources[I];
            Label(Local(Resource.Name,Resource.Mongolian),{L,Mid+205},16,White,true,98);
        }
    }
    for(int32 I=0; I<4; ++I)
    {
        FVector2D P(R+(I-1.5)*50,Mid+141);
        Disc(P,19,0x29485b);
        Label(FString::Chr('A'+I),P,18,White);
        Button(P,48,42,EMapAction::Start,I);
    }
}

void ASteppeHUD::Card()
{
    const int32 Id=Map->Selected;
    if (!Map->Grid.Cells.IsValidIndex(Id) || !Map->Grid.Cells[Id].Level) return;
    const auto& C=Map->Grid.Cells[Id];
    const auto& Resource=SteppeCity::Resources[C.Resource];
    const FVector2D Point=Map->Grid.Centre(Id);
    const FVector2D Base=Screen(Point);
    if (Base.X<0 || Base.X>W || Base.Y<0 || Base.Y>H) { Map->Select(); OpenNode=INDEX_NONE; return; }

    // Open inward from the chosen node. A small dead band prevents the card
    // from changing sides repeatedly while panning across the centre.
    const double Now=GetWorld()->GetTimeSeconds();
    if (OpenNode!=Id)
    {
        OpenNode=Id;
        OpenTime=Now;
        bOpensRight=Base.X<=W*.5+.5;
    }
    else if (FMath::Abs(Base.X-W*.5)>18.) bOpensRight=Base.X<W*.5;

    // Pop out from the pointer and rise, with a slight settle over 220 ms.
    constexpr double Width=402, Height=216;
    const double Ease=SteppeUI::OpeningOffset(Now-OpenTime);
    const double Pop=(1.+.12*Ease)*FMath::Min3(1.,(W-28)/(Width+4),(H-100)/(Height+4));
    const FVector2D Half=FVector2D(Width,Height)*(.5*Pop);
    const double Side=bOpensRight?1.:-1.;
    const FVector2D Rim=Point+FVector2D(C.NodeRadius(),0);
    const double Radius=Screen(Rim,Map->Grid.Height(Point)-Map->Grid.Height(Rim)).X-Base.X;
    const double Gap=Radius+31.+Half.X+6.*Ease;
    FVector2D P(FMath::Clamp(Base.X+Side*Gap,Half.X+12,W-Half.X-12),
        FMath::Clamp(Base.Y-56.-17.*Ease,Half.Y+14,H-Half.Y-14));
    if (P.X-Half.X<438 && P.Y-Half.Y<84) P.Y=84+Half.Y;
    ResourceBounds=FBox2D((P-Half)*Scale,(P+Half)*Scale);
    Button(P,Half.X*2,Half.Y*2,EMapAction::Ignore);

    // Use the same transform for artwork, hover feedback and hit boxes.
    TGuardValue<double> AnimatedScale(Scale,Scale*Pop);
    const FVector2D Origin=(P-Half)/Pop;
    TGuardValue<FVector2D> AnimatedMouse(Mouse,Mouse/Pop);
    const double TargetY=(Base.Y-P.Y)/Pop;
    const double RootY=FMath::Clamp(TargetY,-Height*.5+24,Height*.5-24);
    const FVector2D Root=P/Pop+FVector2D(-Side*Width*.5,RootY);
    const FVector2D Tip=Root+FVector2D(-Side*20,FMath::Clamp(TargetY-RootY,-12.,12.));
    auto Pointer=[&](double HalfHeight,double Length,uint32 Color) {
        FCanvasTriangleItem Triangle((Root-FVector2D(0,HalfHeight))*Scale,
            (Root+(Tip-Root)*Length)*Scale,(Root+FVector2D(0,HalfHeight))*Scale,GWhiteTexture);
        Triangle.SetColor(Tint(Color));
        Triangle.BlendMode=SE_BLEND_Translucent;
        Canvas->DrawItem(Triangle);
    };
    Pointer(16,1.1,0x392315);
    Pointer(13,.95,0xe7a953);

    using namespace SteppeUI;
    PaperWindow(Origin,Width,Height,Local(Resource.Worksite,Resource.WorksiteMN));
    ItemIcon(Origin+FVector2D(58,103),C.Resource,62);
    Label(Local(Resource.Name,Resource.Mongolian),Origin+FVector2D(103,103),23,TextInk,false,154);
    Label(FString(Local(TEXT("Level "),TEXT("Түвшин ")))+LexToString(int(C.Level)),
        Origin+FVector2D(322,103),18,Bronze,true,106);
    Box(Origin.X+25,Origin.Y+138,Width-50,FMath::Max(1.5,1./Scale),Ochre);
    Label(FTextTransformer::ToUpper(Local(TEXT("Reserves"),TEXT("Нөөц"))),
        Origin+FVector2D(104,157),14,Bronze,true,158);
    Label(SteppeCity::Exact(Map->Reserves(Id)),Origin+FVector2D(104,183),22,TextInk,true,158);

    const int64 Amount=Map->GatherAmount(Id);
    const FVector2D Collect=Origin+FVector2D(284,172);
    const FString Caption=Amount ? FString(Local(TEXT("Gather +"),TEXT("Цуглуулах +")))+LexToString(Amount) :
        Map->SaveReadOnly() ? Local(TEXT("Save unavailable"),TEXT("Хадгалах боломжгүй")) :
        !Map->Reserves(Id) ? Local(TEXT("Depleted"),TEXT("Дууссан")) : Local(TEXT("Wallet full"),TEXT("Нөөц дүүрсэн"));
    ActionFaceAt(Collect,182,48,Amount ? SteppeCity::EActionColor::Collect : SteppeCity::EActionColor::Disabled,
        Caption,19,TickMark);
    if (Amount) Button(Collect*Pop,182*Pop,48*Pop,EMapAction::Gather,Id);
}

void ASteppeHUD::Survey()
{
    // A single eight-metre throat shrinks to two pixels on the full atlas.
    if (Map->Layer==4 && Map->Distance>950)
    {
        for (FVector2D Gate:Map->Grid.Gates)
        {
            const FVector2D Point=Screen(Gate);
            Disc(Point,6,Ink,4);
            Disc(Point,4,0x6cf2ff,4);
        }
    }
    FVector2D P;
    bool bValid=Map->GroundPoint(Mouse*Scale,P);
    int32 Id=Map->Inspected>=0 ? Map->Inspected : Map->Grid.CellAt(bValid?P:Map->Focus);
    if (Id<0) return;
    const auto& C=Map->Grid.Cells[Id];
    double X=W-168;
    const double Legend=Map->Layer==4 ? 33. : 0.;
    const FVector2D Center(X,141+Legend*.5);
    Frame(Center,302,246+Legend);
    Label(FString(Local(TEXT("SURVEY  /  SEED "),TEXT("СУДАЛГАА  /  КОД ")))+LexToString(Map->Grid.Seed),{X,49},16,White,true,276);
    Label(Lands[C.Region][Mongolian],{X,81},19,White,true,276);
    const FString Area=C.IsPass() ? PassZones(Map->Grid,Map->Grid.Centre(Id)) : FString(Roman[C.Zone-1]);
    Label(FString::Printf(TEXT("X %d   Y %d  ·  %s  ·  %s"),Id%384,Id/384,Terrain[C.Terrain][Mongolian],*Area),{X,112},15,White,true,276);
    const FString Travel=C.Travel>0 ? FString(Local(TEXT("Travel"),TEXT("Хөдөлгөөн")))+
        FString::Printf(TEXT(" x%.2f  ·  %s"),C.Travel,C.Settle?Local(TEXT("Buildable"),TEXT("Барих боломжтой")):
        Local(TEXT("Reserved"),TEXT("Нөөцөлсөн"))) : FString(Local(TEXT("Impassable"),TEXT("Нэвтрэх боломжгүй")));
    Label(Travel,{X,143},15,White,true,276);
    FString Detail;
    if (C.Level)
    {
        const auto& Resource=SteppeCity::Resources[C.Resource];
        Detail=FString(Local(Resource.Worksite,Resource.WorksiteMN))+Local(TEXT("  ·  Level "),TEXT("  ·  Түвшин "))+LexToString(int(C.Level));
    }
    else Detail=FString(Local(TEXT("Elevation    "),TEXT("Өндөр    ")))+
        FString::Printf(TEXT("%.1f"),Map->Grid.Height(Map->Grid.Centre(Id)))+Local(TEXT(" m"),TEXT(" м"));
    Label(Detail,{X,173},16,White,true,276);
    Box(X-123,197,246,1,0x665537);
    if (Legend>0)
    {
        auto Key=[&](double Offset,uint32 Color,const TCHAR* Text) {
            Disc({X+Offset,222},5,Color);
            Label(Text,{X+Offset+10,222},13,White,false,53);
        };
        Key(-132,0x32cc64,Local(TEXT("Open"),TEXT("Чөлөөтэй")));
        Key(-64,0xffab26,Local(TEXT("Slow"),TEXT("Удаан")));
        Key(1,0xf43035,Local(TEXT("Blocked"),TEXT("Хаалттай")));
        Key(72,0x6cf2ff,Local(TEXT("Pass"),TEXT("Даваа")));
    }
    const TCHAR* LayerTitles[]={Local(TEXT("Off"),TEXT("Унтраах")),Local(TEXT("Zones"),TEXT("Бүс")),
        Local(TEXT("Regions"),TEXT("Нутаг")),Local(TEXT("Resources"),TEXT("Нөөц")),Local(TEXT("Travel"),TEXT("Хөдөлгөөн"))};
    Label(FString(Local(TEXT("G  Grid    Tab  "),TEXT("G  Тор    Tab  ")))+LayerTitles[Map->Layer]+
        Local(TEXT("    F1  Close"),TEXT("    F1  Хаах")),{X,227+Legend},14,White,true,276);
    Button(Center,302,246+Legend,EMapAction::Ignore);
}

void ASteppeHUD::DrawHUD()
{
    Super::DrawHUD();
    Map=Cast<ASteppeController>(PlayerOwner);
    if (!Map || !Canvas) return;
    Scale=FMath::Max(.55,FMath::Min(Canvas->SizeY/900.,Canvas->SizeX/880.));
    W=Canvas->SizeX/Scale;
    H=Canvas->SizeY/Scale;
    Hits.Reset();
    ResourceBounds=FBox2D(ForceInit);
    if (Map->CityTraveling()) Quick={};
    if (!Map->bCity || Map->CityTraveling())
    {
        Selection={};
        Outgoing={};
        UpgradeMotion={};
    }
    if (Map->CityTraveling()) return;
    if (Map->Selected<0) OpenNode=INDEX_NONE;
    if (!Map->bReady)
    {
        Label(Local(TEXT("World data unavailable. Check Content/WorldData."),TEXT("Газрын зургийн өгөгдөл олдсонгүй. Content/WorldData хавтсыг шалгана уу.")),{W*.5,H*.5},24,White,true,W-40,true);
        return;
    }
    if (!Map->GetMousePosition(Mouse.X,Mouse.Y)) Mouse={-10,-10};
    Mouse/=Scale;
    const double Now=GetWorld()->GetTimeSeconds();
    const bool LedgerVisible=Ledger.Motion.Visible(Now),QuickVisible=Quick.Motion.Visible(Now);
    const bool BagVisible=Bag.bOpen || Bag.Motion.Visible(Now);
    const bool ModalVisible=BagVisible || QuickVisible || LedgerVisible;
    const bool BagInteractive=!QuickVisible && !LedgerVisible && (!BagVisible || Bag.bOpen);
    // Modal panels share the screen with their background, but only the top
    // panel responds to pointer hover and press, including during exit motion.
    bHoverEnabled=!ModalVisible;
    if (Map->bCity)
    {
        bHoverEnabled&=!Map->bUpgradeOpen && !UpgradeMotion.Visible(Now);
        DrawCompletion();
        BuildMenu();
        bHoverEnabled=!ModalVisible && Map->bUpgradeOpen;
        DrawUpgrade();
        bHoverEnabled=BagInteractive;
        if (!UpgradeMotion.Visible(Now) || BagVisible) DrawBackpack();
        bHoverEnabled=!LedgerVisible && Quick.Motion.IsOpen();
        DrawQuickUse();
        bHoverEnabled=Ledger.Motion.IsOpen();
        DrawLedger();
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        DrawCityDebug();
#endif
        return;
    }
    if (Map->bSurvey)
    {
        Survey();
        bHoverEnabled=BagInteractive;
        DrawBackpack();
        bHoverEnabled=!LedgerVisible && Quick.Motion.IsOpen();
        DrawQuickUse();
        return;
    }
    Markers();
    CityMarker();
    if (Map->Overhead()) Atlas();
    DrawPowerBadge(W);
    MapButton();
    if (Map->Distance>=395)
    {
        const auto* Hit=HitTest(Mouse);
        if (Hit && (Hit->Action==EMapAction::Site || Hit->Action==EMapAction::Gate))
        {
            FVector2D P=Hit->Box.GetCenter();
            P.Y+=P.Y>66?-41:41;
            if (Hit->Action==EMapAction::Gate) PassTag(P,Hit->Index);
            else SiteTag(P,Hit->Index);
        }
    }
    Card();
    bHoverEnabled=BagInteractive;
    DrawBackpack();
    bHoverEnabled=!LedgerVisible && Quick.Motion.IsOpen();
    DrawQuickUse();
    bHoverEnabled=Ledger.Motion.IsOpen();
    DrawLedger();
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    DrawCityDebug();
#endif
}
