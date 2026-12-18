#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SaveGame.h"
#include "SteppeCity.h"
#include "SteppeAttributes.h"
#include "SteppeGrid.h"
#include "SteppeWorkers.h"
#include "SteppeGame.generated.h"

UCLASS()
class ASteppeGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASteppeGameMode();
};

// A zero level reserves the footprint during initial construction. Upgrades keep
// the current level and production until the timer expires.
USTRUCT()
struct FSteppeBuild
{
    GENERATED_BODY()
    UPROPERTY() int32 Level=0;
    UPROPERTY() double Remaining=0; // Read-only V3 compatibility, in seconds.
    UPROPERTY() int64 SecondsLeft=0;
    UPROPERTY() int64 Duration=0; // Paid duration at order time, independent of later balance changes.
    UPROPERTY() FGuid JobId;
    // Keep the visible cargo stable when a cost reduction expires. Old saves
    // have no receipt and can still render from their target level definition.
    UPROPERTY() TArray<int64> PaidCosts;
    SteppeCity::FCost DeliveryCost(int32 Plan) const
    {
        if (PaidCosts.Num()!=SteppeCity::ResourceCount)
            return SteppeCity::Catalog[Plan].Cost(Level+1);
        SteppeCity::FCost Cost;
        for (int32 I=0; I<SteppeCity::ResourceCount; ++I) Cost.Units[I]=PaidCosts[I];
        return Cost;
    }
};

UCLASS()
class USteppeCitySave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() TMap<int32,FName> Plots;
    UPROPERTY() int32 Revision=0;
    UPROPERTY() TMap<int32,FSteppeBuild> Progress;
    // These two names and types must remain readable for V3 imports.
    UPROPERTY() TArray<double> Stockpile;
    UPROPERTY() TMap<int32,int32> Gathered;
    UPROPERTY() TArray<int64> Wallet;
    UPROPERTY() TArray<int64> Remainders;
    UPROPERTY() TMap<int32,int64> Harvested;
    UPROPERTY() TMap<FName,int64> Stacks;
    UPROPERTY() TMap<FName,int64> PendingStacks;
    UPROPERTY() int32 RewardedHQ=1;
    UPROPERTY() int64 LastSettled=0;
    UPROPERTY() int64 Serial=0;
    UPROPERTY() TSet<FGuid> Transactions;
    // The profile discriminator is checked even by shipping builds.
    UPROPERTY() bool Sandbox=false;
    UPROPERTY() bool FiniteTestSpeedups=false;
    UPROPERTY() int64 ClockOffset=0;
    UPROPERTY() int64 BoostUntil=0;
};

#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
enum class ESteppeTest : uint8 { Fill, Refill, Billion, Maximum, Empty, Clear, Advance, Finish, Reset, ToggleUnlimited };
#endif
enum class EMapAction : uint8 { Toggle, Region, Zone, Start, Site, CycleSite, Gate, Find, Tier, Node,
    City, Catalog, Category, Preview, InspectPlan, Cancel, BuildingInfo, ViewUpgrade, GoToBuilding, Upgrade, Gather, Ignore,
    Backpack, Packs, Timer, Speed, Power, Attributes, Ledger };

UCLASS()
class ASteppeController : public APlayerController
{
    GENERATED_BODY()
public:
    ASteppeController();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float Dt) override;
    virtual void FlushPressedKeys() override;
    virtual void CalcCamera(float Dt, FMinimalViewInfo& View) override;

    void Action(EMapAction What, int32 Index=0);
    bool GroundPoint(FVector2D Pixel, FVector2D& P) const;
    void Travel(FVector2D Point, double Range, bool Snap=false);
    void Zoom(double Steps, FVector2D Pixel);
    void Select(int32 Id=INDEX_NONE, int32 Holy=INDEX_NONE);

    FSteppeGrid Grid;
    inline static const FVector2D Starts[4]={{-146,2210},{2194,2210},{-10,4},{2220,-172}};
    FVector2D Focus{-10,4}, Previous{-10,4};
    double Distance=119, Limit=4050;
    int32 Selected=INDEX_NONE, Shrine=INDEX_NONE;
    bool bSurvey=false, bLines=false, bReady=false;
    int32 Layer=0, Inspected=INDEX_NONE;
    void Inspect(int32 Id);
    bool Overhead() const { return Distance>Limit*.86; }
    bool bCity=false, bCatalog=false;
    bool bUpgradeOpen=false, bBuildingInfo=false;
    int32 CityGroup=0, Preview=INDEX_NONE, InspectedPlan=INDEX_NONE;
    // Hold a selected building before dragging to relocate it.
    int32 TowerCorner=INDEX_NONE;
    int32 SelectedPlot=INDEX_NONE, HoverTile=INDEX_NONE;
    bool MovingPlot() const { return SelectedPlot>=0 && Preview>=0; }
    bool bSaveFailed=false;
    bool SaveReadOnly() const { return bReadOnlySave; }
    bool CityTraveling() const { return CityTrip>0 && CityTrip<1; }
    int32 PlotAt(int32 Tile) const
    {
        if (Tile==SteppeCity::TowerPlot && Progress.Contains(Tile)) return Tile;
        return Owners.IsValidIndex(Tile) ? Owners[Tile] : INDEX_NONE;
    }
    int32 PlanAt(int32 Tile) const
    {
        const int32 Plot=PlotAt(Tile);
        return Plot>=0 ? Layout[Plot] : INDEX_NONE;
    }
    int32 InstanceCount(int32 Plan) const;
    int32 InstanceLimit(int32 Plan) const;
    int32 HighestLevel(int32 Plan) const;
    int32 HQLevel() const;
    const TCHAR* BuildBlock(int32 Plan) const;
    const TCHAR* UpgradeBlock(int32 Plot) const;
    int32 LevelAt(int32 Plot) const;
    int64 RemainingAt(int32 Plot) const;
    FGuid JobAt(int32 Plot) const;
    int32 FindJob(FGuid JobId) const;
    TArray<int32> ActivePlots() const;
    FVector RoofAt(int32 Plot) const;
    int64 Production(int32 Resource) const;
    int64 DurationAt(int32 Plot) const;
    int64 BuildSeconds(int32 Plan,int32 Level) const;
    SteppeCity::FCost BuildCost(int32 Plan,int32 Level) const;
    uint64 PowerEpoch() const { return LoadEpoch; }
    int64 Power() const;
    int64 Power(SteppeCity::EPower Category) const;
    // Permanent progression systems publish replacement totals on change, never additive grants.
    void PublishPower(SteppeCity::EPower Category,int64 Total);
    void PublishModifiers(FName Source,TArray<SteppeCity::FAttributeEffect> Effects);
    int64 PendingPower() const;
    const TArray<SteppeCity::FPowerRow>& PowerRows() const;
    const TArray<SteppeCity::FAttribute>& Attributes() const;
    int64 Stock(int32 Resource) const;
    int64 Reserves(int32 Id) const;
    int64 GatherAmount(int32 Id) const;
    int64 Now() const;
    int64 Revision() const { return Serial; }
    int64 Owned(int32 Item) const;
    int64 Pending(int32 Item) const;
    bool UnlimitedSpeedups() const;
    int64 MaxUse(int32 Item,FGuid JobId={}) const;
    SteppeCity::FItemBatch SuggestItems(const SteppeCity::FItemTarget& Request) const;
    bool ApplyItems(const SteppeCity::FItemTarget& Request,const SteppeCity::FItemBatch& Shown,
        int64 ExpectedRevision,FGuid TransactionId);
    bool UseItem(int32 Item,int64 Quantity,FGuid JobId,bool Confirmed,int64 ExpectedRevision,FGuid TransactionId);
    bool GrantItem(int32 Item,int64 Quantity,FGuid TransactionId);
    bool OrderUpgrade(int32 Plot,int64 ExpectedRevision,FGuid TransactionId);
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    bool CanTest() const;
    bool DebugCity(const TArray<FString>& Args);
    bool WorkerChecks();
    bool TestLevel(int32 Plot,int32 Level);
    bool TestDeveloped();
    bool TestModifier(bool Enable);
    bool CheckCityStats() const;
    bool IsTestProfile() const { return bTestProfile; }
    bool SwitchProfile(bool Test);
    bool TestAction(ESteppeTest Action,int32 Item=INDEX_NONE,FGuid JobId={},int64 Seconds=0);
#endif
    bool CanPlace(int32 Tile) const;
    void CityTap(FVector2D Pixel);

private:
    FVector2D Goal{-10,4}, Press, Last, Anchor;
    double Target=119, PrevRange=119, Pitch=54, Aspect=1.6;
    bool bDrag=false, bMoved=false, bZoomToPoint=false;
    friend class ASteppeHUD;
    struct FPointerSample
    {
        FVector2D Pixel=FVector2D::ZeroVector;
        bool Valid=false,Down=false,Pressed=false,Released=false,Touch=false;
    } PointerInput;
    double MouseSlop=8,TouchSlop=12,HoldSeconds=.36,PressedTime=0;
    double PinchSpan=0,PointerDistance=0;
    int32 Finger=INDEX_NONE,PressedCorner=INDEX_NONE;
    bool bSuppressTouch=false,bPinchZoom=false;
    EMapAction PressAction=EMapAction::Ignore;
    int32 PressIndex=INDEX_NONE;
    bool bHitControl=false;
    void SamplePointer();
    void CancelPointer();
    void CityZoom(double Wheel,FVector2D P);
    double DragThreshold() const;
    void StartPointer(class ASteppeHUD& HUD,FVector2D P);
    void ReleasePointer(class ASteppeHUD& HUD,FVector2D P);
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Ground;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> Overlay;
    int32 PaintedLayer=0;
    void Navigate(double Dt);
    void Controls(double Dt);
    void WorldPointer(FVector2D Pixel,bool bPressed,bool bReleased);
    void UpdateMaterial();
    // Keep map focus, zoom and atlas return point independent of the city camera.
    UPROPERTY(Transient) TArray<TObjectPtr<class AStaticMeshActor>> CityActors;
    FCityWorkers Workers;
    UPROPERTY(Transient) TObjectPtr<class AStaticMeshActor> Display;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> CityGround;
    UPROPERTY(Transient) TMap<int32,TObjectPtr<UMaterialInstanceDynamic>> BuildingMaterials;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> GhostMaterial;
    friend struct FCityWorkers;
    UPROPERTY(Transient) TMap<int32,TObjectPtr<UStaticMesh>> WorkProps;
    UStaticMesh* WorkProp(int32 Kind);
    void UpdateWorksite(int32 Plot,UMaterialInstanceDynamic* Palette);
    void UpdateWorkStage(int32 Plot,int32 Stage);
    void GrowDeliveryPool(int32 Count);
    UPROPERTY(Transient) TArray<TObjectPtr<class AStaticMeshActor>> Buildings;
    TArray<int32> Layout; // One plan per plot centre and the permanent perimeter towers.
    TArray<int32> Owners; // Owning plot centre for every covered tile.
    TMap<int32,FSteppeBuild> Progress; // Only occupied plots.
    TArray<int64> Wallet, Remainders;
    TMap<int32,int64> Gathered;
    TMap<FName,int64> Stacks, PendingStacks;
    TSet<FGuid> Transactions;
    int32 RewardedHQ=1;
    int64 Serial=0, LastSettled=0, LastSaved=0;
    uint64 LoadEpoch=0;
    mutable SteppeCity::FCityStats Stats;
    int64 BoostUntil=0;
    TMap<FName,TArray<SteppeCity::FAttributeEffect>> ModifierSources;
    void RefreshPower() const;
    int64 BaseProduction(int32 Resource) const;
    int64 Modified(SteppeCity::EAttribute Key,int64 Base,int32 Resource=INDEX_NONE,
        TArray<SteppeCity::FModifier>* Breakdown=nullptr) const;
    TFunction<int64()> Clock;
    FString CitySlot=TEXT("CityLayoutV4");
    bool bReadOnlySave=false, bEconomyDirty=false;
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    bool bTestProfile=false;
    bool bUnlimitedLaunch=false, bUnlimitedSpeedups=true;
    FString TestSlot() const;
    bool StartUnlimitedCity();
    int64 ClockOffset=0;
    void FillStacks();
    void RestoreTestBoost();
    void CityDebugInput(class ASteppeHUD& HUD);
    bool bDebugInput=false;
    FString DebugMessage;
    double DebugUntil=0;
    void MilestoneTour(float Dt);
#endif
    void ClearCity();
    void ResetCity(bool Test=false);
    void Settle();
    void CreditProduction(int64 Seconds);
    void CompleteJob(int32 Plot);
    void ConsumeItems(int32 Item,int64 Quantity);
    void CreditPack(int32 Resource,int64 Amount);
    void ReduceJob(int32 Plot,int64 Seconds);
    bool Deliver(int32 Item,int64 Quantity);
    void RewardHQ(int32 Level);
    bool BeginOrder(int64 ExpectedRevision,FGuid TransactionId);
    void Commit(FGuid TransactionId);
    const TCHAR* OrderBlock(int32 Plan,int32 TargetLevel) const;
    void Spend(const SteppeCity::FCost& Price);
    bool StartUpgrade(int32 Plot);
    int64 Gather(int32 Id);
    FVector2D CityFocus=SteppeCity::Centre, CityGoal=SteppeCity::Centre;
    double CitySpan=SteppeCity::DefaultSpan, CityTarget=SteppeCity::DefaultSpan, PanelShift=0;
    double CityTrip=0;
    bool bTowardCity=false;
    void RequestCity();
    void AdvanceCityTrip(double Dt);
    void TravelCamera(FMinimalViewInfo& View) const;
    void CreateCity();
    void ToggleCity();
    void ShowPlan(int32 Index,int32 Source=INDEX_NONE);
    void GoToBuilding(int32 Plan);
    bool IsClear(int32 Plot,int32 Plan,int32 Ignore=INDEX_NONE) const;
    bool InstallPlot(int32 Plot,int32 Plan,const FSteppeBuild& State);
    bool SetPlot(int32 Plot,int32 Plan,int32 From=INDEX_NONE,int64 ExpectedRevision=-1,FGuid TransactionId=FGuid::NewGuid());
    void UpdateBuildingMaterial(int32 Plot);
    void UpdatePlots();
    void UpdateGhost(int32 Tile);
    int32 CityPick(FVector2D Pixel,bool bRoof,FVector2D* Hit=nullptr,int32* Corner=nullptr) const;
    void SaveLayout();
    void LoadLayout(const FString& LegacySlot=FString(),const FString& V2Slot=FString(),const FString& V3Slot=FString());
    FGuid PlacementRequest;
    int64 PlacementRevision=-1;
    int32 PressedPlot=INDEX_NONE;
    FVector2D GrabOffset=FVector2D::ZeroVector;
    bool bPressOnUI=false;
    void CityPointer(class ASteppeHUD& HUD,FVector2D P,int32 Height,bool bPressed,bool bReleased);
    void CityInput(double Dt);
    void CityCamera(FMinimalViewInfo& View) const;
#if !UE_BUILD_SHIPPING
    void SmokeTest(float Dt);
    void EconomyChecks();
    void BagTour(float Dt);
    FString CheckSlotPrefix;
    int32 TestStage=0;
    double TestClock=0;
    bool bChecking=false;
#endif
};
