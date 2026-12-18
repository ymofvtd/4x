#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SteppeGame.h"
#include "SteppeUI.h"
#include "SteppeHUD.generated.h"

namespace SatchelUI
{
enum EControl : int32
{
    Reveal, Dismiss, Supplies, Timers, Language, Less, More, Maximum, Input, Apply, Accept, Decline,
    ScrollUp, ScrollDown, PrevJob, NextJob, Manual, Automatic,
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    Tools=20, Switch, PrevStack, NextStack, ClockInput, TestBase=30,
#endif
    TileBase=100, SpeedUseBase=200, SpeedMaxBase=300
};
static_assert(SteppeCity::ItemCount<=SpeedMaxBase-SpeedUseBase);

}

UCLASS()
class ASteppeHUD : public AHUD
{
    GENERATED_BODY()
public:
    ASteppeHUD();
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
    void Tap(FVector2D Pixel);
    void DrawBackpack();
    bool BackpackInput();
    void BackpackPointer(FVector2D Pixel,bool Pressed,bool Released);
    void BackpackTap(int32 Index);
    bool BackpackActive() const { return Bag.bOpen || Quick.Motion.IsOpen(); }
    void OpenReplenish(int32 Design,int32 Plot=INDEX_NONE);
    void OpenPacks(int32 Resource=INDEX_NONE);
    void OpenSpeedups(FGuid JobId);
    bool Mongolian=false;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    void OpenTestPanel();
#endif
    bool OverHUD(FVector2D Pixel) const { return HitTest(Pixel/Scale)!=nullptr; }
    FBox2D GetResourceBounds() const { return ResourceBounds; }
#if !UE_BUILD_SHIPPING
    bool HasHudTypeface() const;
    bool CheckItemDrag(int32 Control);
    bool HasCityIcons() const { return CityIcons && CityGlyphs && UpgradeTrim && UpgradeItems && UpgradeParchment; }
    bool TapAction(EMapAction Action,int32 Index)
    {
        for (const auto& Hit:Hits)
            if (Hit.Action==Action && Hit.Index==Index)
            {
                const FVector2D P=Hit.Box.GetCenter();
                if (P.X<0 || P.X>W || P.Y<0 || P.Y>H || HitTest(P)!=&Hit) return false;
                Tap(P*Scale);
                return true;
            }
        return false;
    }
    FBox2D GetHitBounds(FVector2D Pixel) const
    {
        if (const auto* Hit=HitTest(Pixel/Scale))
            return FBox2D(Hit->Box.Min*Scale,Hit->Box.Max*Scale);
        return FBox2D(ForceInit);
    }
#endif
private:
    friend class ASteppeController;
    bool BlocksPan(FVector2D Pixel) const;
    static constexpr uint32 Black=0x000000, White=0xffffff;
    struct FHit
    {
        FBox2D Box;
        EMapAction Action;
        int32 Index;
        bool World;
        int32 SelectionPlot;
    };
    TArray<FHit> Hits;
    int32 DrawingPlot=INDEX_NONE;
    UPROPERTY(Transient) TObjectPtr<UFont> HudFont;
    UPROPERTY() TObjectPtr<UTexture2D> ResourceTag;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> CityIcons;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> CityGlyphs;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> UpgradeTrim;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> UpgradeItems;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> UpgradeParchment;
    FBox2D ResourceBounds{ForceInit};
    int32 OpenNode=INDEX_NONE;
    double OpenTime=0;
    bool bOpensRight=true;
    FVector2D Mouse;
    double Scale=1,W=1440,H=900;
    ASteppeController* Map=nullptr;
    void Box(double X,double Y,double Width,double Height,uint32 Color,float Alpha=1);
    void Line(FVector2D A,FVector2D B,uint32 Color,double Thickness=1);
    void Disc(FVector2D P,double R,uint32 Color,int32 Sides=24);
    void Label(const FString& Text,FVector2D P,double Size,uint32 Color,bool Center=true,double MaxWidth=0,bool Outline=false);
    double LabelWidth(const FString& Text,double Size) const;
    enum class EHudGlyph : uint8 { Backpack, Hammer, Globe, Panel };
    void Glyph(FVector2D P,EHudGlyph Slot,double Side,FLinearColor Color=FLinearColor::White);
    void CornerControl(FVector2D P,EHudGlyph Slot,EMapAction Action,int32 Index=0);
    void ItemIcon(FVector2D P,int32 Slot,double Side);
    void PaperWindow(FVector2D Origin,double Width,double Height,const FString& Title,
        EMapAction Outside=EMapAction::Ignore,int32 OutsideIndex=0,double Footer=0);
    void Panel(FVector2D P,double Width,double Height,uint32 Color,bool Hover=false);
    void Frame(FVector2D P,double Width,double Height,uint32 Trim=0xc4974f);
    void MapButton();
    void PassGlyph(FVector2D P);
    void PassTag(FVector2D P,int32 Index);
    void SiteGlyph(FVector2D P,ESiteKind Kind,double Size,uint32 Color);
    void SiteTag(FVector2D P,int32 Index);
    void Button(FVector2D P,double Width,double Height,EMapAction Action,int32 Index=0,bool World=false);
    const FHit* HitTest(FVector2D P) const;
    FVector2D Screen(FVector2D P,double Lift=0) const;
    void Markers();
    void Atlas();
    void Card();
    void Survey();
    void BuildMenu();
    void BuildingArt(FVector2D P,int32 Design,double Side);
    void DrawUpgrade();
    void DrawCompletion();
    void ProgressLine(FVector2D Start,double Width,double Completed,bool OnPaper);
    void PlotControls(double Field);
    void UpgradeArrow(FVector2D P,double Size,uint32 Color);
    void ActionFaceAt(FVector2D P,double Width,double Height,SteppeCity::EActionColor Style,
        const FString& Text,double Size,SteppeUI::FTrim Mark,bool Raised=false,bool Focused=false);
    void PowerPreview(FVector2D P,double Width,int32 Plan,int32 Level,double Size);
    void DrawPowerBadge(double Field);
    void PowerChange(int64 NewValue,double Time);
    void Chime(bool Reward,bool Headquarters=false);
    struct FPowerDisplay
    {
        uint64 Epoch=MAX_uint64;
        int64 From=0,To=0,Gain=0;
        double Changed=-10;
        int64 At(double Time) const;
    } PowerDisplay;
    struct FLedger
    {
        SteppeUI::FPopupMotion Motion;
        int32 Tab=0,Resource=0,Detail=INDEX_NONE,Pressed=INDEX_NONE;
        int32 Rows=0,Visible=0,First=0,SavedFirst=0;
        bool Tracking=false,Dragged=false,Scrolling=false;
        FVector2D Origin=FVector2D::ZeroVector;
        FBox2D Bounds{ForceInit};
        double ScrollOrigin=0,Step=1;
    } Ledger;
    bool LedgerInput();
    void LedgerTap(int32 Control);
    void DrawLedger();
    void OpenLedger(bool Power);
    bool bHoverEnabled=true;
    bool CityHover(FVector2D P,double Width,double Height) const
    {
        return bHoverEnabled && FMath::Abs(Mouse.X-P.X)<Width*.5 && FMath::Abs(Mouse.Y-P.Y)<Height*.5;
    }
    void CityMarker();
    struct FPlotPopup
    {
        int32 Plot=INDEX_NONE,Design=INDEX_NONE,Level=0;
        bool Busy=false;
        double X=0,Y=0,RoofY=0,Right=0;
        SteppeUI::FPopupMotion Motion,Info;
    };
    FPlotPopup Selection,Outgoing;
    void DrawPlotPopup(const FPlotPopup& Popup,double Field,double Time);
    SteppeUI::FPopupMotion UpgradeMotion;
    int32 UpgradePlot=INDEX_NONE,UpgradeDesign=INDEX_NONE,UpgradeLevel=0;
    int64 OrderRevision=-1;
    FGuid OrderRequest;
    TMap<int32,FGuid> TimerJobs;

    struct FQuickUse
    {
        SteppeUI::FPopupMotion Motion;
        SteppeCity::FItemTarget Target;
        SteppeCity::FItemBatch Batch;
        FGuid Transaction;
        int64 Revision=-1,CheckedAt=-1;
    } Quick;
    void OpenQuickUse(SteppeCity::FItemTarget Target);
    void DrawQuickUse();
    void QuickTap(int32 Index);

    struct FBackpackView
    {
        bool bOpen=false,bEditing=false,bSelectAll=false,bConfirm=false,bSubmitting=false;
        bool bJobOnly=false;
        int32 Item=0,FirstRow=0,Rows=4,Pressed=INDEX_NONE;
        FGuid Job,Transaction;
        FString Quantity=TEXT("1"),Notice;
        bool bSuccess=false;
        int64 Revision=-1,ShownQuantity=0,ShownExcess=0;
        double LastUse=-1,NoticeUntil=0;
        SteppeUI::FPopupMotion Motion,Confirmation;
        FString ConfirmHeading,ConfirmMessage,ConfirmDetail;
        int32 JobDesign=INDEX_NONE,JobLevel=0;
        FVector2D PressOrigin=FVector2D::ZeroVector;
        bool bTracking=false,bDragged=false;
        FBox2D ListBounds{ForceInit},ScrollTrack{ForceInit};
        double RowHeight=0,ThumbStep=0,DragStep=0,RowOffset=0;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
        bool bTools=false,bReset=false;
        FString ClockStep=TEXT("3600");
#endif
    } Bag;
    const TCHAR* Local(const TCHAR* EN,const TCHAR* MN) const { return Mongolian ? MN : EN; }
    void ToggleLanguage();
    void LanguageButton(FVector2D P);
    void OpenBagWindow();
    void BrowseSpeedups(FGuid FixedJob={});
    void DrawSpeedupMenu(int32 Plot,bool Compact);
    void DrawItemRows(FBox2D Bounds,double RowHeight,int32 TotalRows,TFunctionRef<void(int32,double)> DrawRow);
    void DrawItemScroll(FVector2D Top,double Length,int32 TotalRows);
    int64 PreviewItem(int64 Quantity,int64 Max,int64 Remaining);
    void PickItem(int32 Index);
    void ChooseJob(int32 Direction);
    void ScrollItems(double Steps);
    void BagNotice(const TCHAR* EN,const TCHAR* MN,bool bSuccess=false);
    void SubmitItem(bool bConfirmed);
    void BagButton(FVector2D P,double Width,double Height,int32 Index,const FString& Text,
        bool bEnabled=true,bool bPrimary=false);
    void DrawBagGrid(FVector2D Corner,double Height);
    void DrawBagDetails(FVector2D Corner,double Width);
    void DrawJobPicker(FVector2D P,double Width);
    void DrawBagContents(int32 TimedPlot);
    void SetConfirmation(const FString& Heading,const FString& Message,const FString& Detail);
    void DrawConfirmation();
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    void DrawTestPanel();
    void DrawCityDebug();
    void TestPanelTap(int32 Index);
#endif
};
