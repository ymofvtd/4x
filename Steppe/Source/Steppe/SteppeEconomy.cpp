#include "SteppeGame.h"

int32 ASteppeController::HighestLevel(int32 Plan) const
{
    // A reservation has level zero. An upgrade keeps its completed level until it finishes.
    int32 Best=0;
    for (const auto& Plot:Progress)
        if (Layout[Plot.Key]==Plan) Best=FMath::Max(Best,Plot.Value.Level);
    return Best;
}

int32 ASteppeController::HQLevel() const
{
    return HighestLevel(int32(SteppeCity::EBuilding::Headquarters));
}

int32 ASteppeController::InstanceLimit(int32 Plan) const
{
    using namespace SteppeCity;
    if (!IsSettlement(Plan)) return 0;
    const auto& Rule=Catalog[Plan];
    return Rule.Output==EResource::None ? Rule.Limit : FMath::Min(Rule.Limit,ProducerSlots(HQLevel()));
}

int32 ASteppeController::InstanceCount(int32 Plan) const
{
    if (!SteppeCity::IsSettlement(Plan)) return 0;
    int32 Total=0;
    for (const auto& Plot:Progress) Total+=Layout[Plot.Key]==Plan;
    return Total;
}

int32 ASteppeController::LevelAt(int32 Plot) const
{
    const auto* Build=Progress.Find(Plot);
    return Build ? Build->Level : 0;
}

int64 ASteppeController::RemainingAt(int32 Plot) const
{
    const auto* Build=Progress.Find(Plot);
    return Build ? Build->SecondsLeft : 0;
}

FGuid ASteppeController::JobAt(int32 Plot) const
{
    const auto* Build=Progress.Find(Plot);
    return Build ? Build->JobId : FGuid();
}

int32 ASteppeController::FindJob(FGuid JobId) const
{
    if (JobId.IsValid())
        for (const auto& Plot:Progress)
            if (Plot.Value.JobId==JobId && Plot.Value.SecondsLeft>0) return Plot.Key;
    return INDEX_NONE;
}

TArray<int32> ASteppeController::ActivePlots() const
{
    TArray<int32> Active;
    for (const auto& Plot:Progress)
        if (Plot.Value.SecondsLeft>0) Active.Add(Plot.Key);
    Active.Sort();
    return Active;
}

int64 ASteppeController::Stock(int32 Resource) const
{
    return Wallet.IsValidIndex(Resource) ? Wallet[Resource] : 0;
}

int64 ASteppeController::BaseProduction(int32 Resource) const
{
    if (Resource<0 || Resource>=SteppeCity::ResourceCount) return 0;
    int64 Rate=0;
    for (const auto& Plot:Progress)
    {
        const auto& Plan=SteppeCity::Catalog[Layout[Plot.Key]];
        if (int32(Plan.Output)==Resource) Rate+=Plan.ProductionAt(Plot.Value.Level);
    }
    return Rate;
}

const TCHAR* ASteppeController::OrderBlock(int32 Plan,int32 TargetLevel) const
{
    using namespace SteppeCity;
    if (bReadOnlySave) return TEXT("Save unavailable");
    const auto Rules=Catalog[Plan].At(TargetLevel);
    if (HQLevel()<Rules.HQRequired) return TEXT("HQ required");
    for (const auto& Need:Rules.RequiredBuildings)
        if (HighestLevel(Need.Plan)<Need.Level) return TEXT("Building required");
    // Only upgrades share the builder. Each new placement has its own timer.
    if (TargetLevel>1)
        for (const auto& Pair:Progress)
            if (Pair.Value.Level>0 && Pair.Value.SecondsLeft>0) return TEXT("Upgrade in progress");
    const auto Price=BuildCost(Plan,TargetLevel);
    for (int32 I=0; I<ResourceCount; ++I)
        if (Stock(I)<Price[I]) return TEXT("Insufficient resources");
    return nullptr;
}

const TCHAR* ASteppeController::BuildBlock(int32 Plan) const
{
    if (!SteppeCity::IsSettlement(Plan)) return TEXT("World map only");
    if (Plan==SteppeCity::TowerPlan) return TEXT("Limit reached");
    if (InstanceCount(Plan)>=InstanceLimit(Plan)) return TEXT("Limit reached");
    return OrderBlock(Plan,1);
}

const TCHAR* ASteppeController::UpgradeBlock(int32 Plot) const
{
    const auto* Build=Progress.Find(Plot);
    if (!Build) return TEXT("No building");
    if (Build->SecondsLeft>0) return TEXT("Work in progress");
    if (Build->Level>=SteppeCity::Catalog[Layout[Plot]].MaxLevel) return TEXT("Maximum level");
    return OrderBlock(Layout[Plot],Build->Level+1);
}

// All requests are synchronous on the game thread. Time expiry can invalidate
// the screen that initiated a request, so compare revisions only after settling.
bool ASteppeController::BeginOrder(int64 ExpectedRevision,FGuid TransactionId)
{
    check(IsInGameThread());
    Settle();
    return !bReadOnlySave && (ExpectedRevision==-1 || ExpectedRevision==Serial) &&
        TransactionId.IsValid() && !Transactions.Contains(TransactionId);
}

void ASteppeController::Commit(FGuid TransactionId)
{
    Transactions.Add(TransactionId);
    ++Serial;
    SaveLayout();
}

void ASteppeController::Spend(const SteppeCity::FCost& Price)
{
    for (int32 I=0; I<SteppeCity::ResourceCount; ++I)
    {
        check(Price[I]>=0 && Wallet[I]>=Price[I]);
        Wallet[I]-=Price[I];
    }
}

bool ASteppeController::StartUpgrade(int32 Plot)
{
    return OrderUpgrade(Plot,Serial,FGuid::NewGuid());
}

bool ASteppeController::OrderUpgrade(int32 Plot,int64 ExpectedRevision,FGuid TransactionId)
{
    if (ExpectedRevision<0 || !BeginOrder(ExpectedRevision,TransactionId) || UpgradeBlock(Plot)) return false;
    const int32 Plan=Layout[Plot];
    auto& Build=Progress.FindChecked(Plot);
    const auto Price=BuildCost(Plan,Build.Level+1);
    Build.PaidCosts.Reset();
    Build.PaidCosts.Append(Price.Units,SteppeCity::ResourceCount);
    Spend(Price);
    Build.SecondsLeft=Build.Duration=BuildSeconds(Plan,Build.Level+1);
    Build.JobId=FGuid::NewGuid();
    UpdateBuildingMaterial(Plot);
    Commit(TransactionId);
    return true;
}

int64 ASteppeController::Now() const
{
    const int64 Base=Clock ? Clock() : FDateTime::UtcNow().ToUnixTimestamp();
    int64 Time=FMath::Max<int64>(0,Base);
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    if (bTestProfile) Time+=FMath::Min(ClockOffset,MAX_int64-Time);
#endif
    return FMath::Max(LastSettled,Time);
}

void ASteppeController::CreditProduction(int64 Seconds)
{
    using namespace SteppeCity;
    static_assert(WalletMaxEach<=MAX_int64/3600);
    for (int32 I=0; I<ResourceCount; ++I)
    {
        const int64 Rate=Production(I);
        if (!Rate || Wallet[I]==WalletMaxEach) continue;
        // Count in 1/3600 units. Test room by division before multiplying,
        // including after a very long absence or a clock jump.
        const int64 Room=(WalletMaxEach-Wallet[I])*3600-Remainders[I];
        if (Seconds>(Room-1)/Rate)
        {
            Wallet[I]=WalletMaxEach;
            Remainders[I]=0;
        }
        else
        {
            const int64 Income=Seconds*Rate+Remainders[I];
            Wallet[I]+=Income/3600;
            Remainders[I]=Income%3600;
        }
        bEconomyDirty=true;
    }
}

void ASteppeController::CompleteJob(int32 Plot)
{
    auto& Build=Progress.FindChecked(Plot);
    if (Build.SecondsLeft!=0 || !Build.JobId.IsValid()) return;
    Build.JobId.Invalidate();
    Build.Duration=0;
    Build.PaidCosts.Reset();
    ++Build.Level;
    ++Serial;
    if (Layout[Plot]==int32(SteppeCity::EBuilding::Headquarters)) RewardHQ(Build.Level);
    UpdateBuildingMaterial(Plot);
}

void ASteppeController::Settle()
{
    if (bReadOnlySave || Wallet.IsEmpty()) return;
    const int64 Until=Now();
    bool Finished=false;
    while (Until>LastSettled)
    {
        int64 Step=Until-LastSettled;
        int64 NextExpiry=MAX_int64;
        for (const auto& Source:ModifierSources)
            for (const auto& Effect:Source.Value)
                if (Effect.Modifier.Expires>LastSettled)
                    NextExpiry=FMath::Min(NextExpiry,Effect.Modifier.Expires);
        Step=FMath::Min(Step,NextExpiry-LastSettled);
        for (const auto& Plot:Progress)
            if (Plot.Value.SecondsLeft>0) Step=FMath::Min(Step,Plot.Value.SecondsLeft);
        CreditProduction(Step);
        LastSettled+=Step;
        if (LastSettled==NextExpiry && NextExpiry!=MAX_int64)
        {
            if (LastSettled>=BoostUntil) BoostUntil=0;
            for (auto& Source:ModifierSources)
                Source.Value.RemoveAll([this](const auto& Effect) {
                    return Effect.Modifier.Expires && LastSettled>=Effect.Modifier.Expires;
                });
            ++Serial;
            bEconomyDirty=true;
        }
        for (auto& Plot:Progress)
        {
            if (!Plot.Value.SecondsLeft) continue;
            Plot.Value.SecondsLeft-=Step;
            bEconomyDirty=true;
            if (!Plot.Value.SecondsLeft)
            {
                CompleteJob(Plot.Key);
                Finished=true;
            }
        }
    }
    if (Finished || (bEconomyDirty && LastSettled-LastSaved>=10)) SaveLayout();
}

int64 ASteppeController::Reserves(int32 Id) const
{
    if (!Grid.Cells.IsValidIndex(Id) || !Grid.Cells[Id].Level) return 0;
    return FMath::Max<int64>(0,Grid.Cells[Id].Capacity-Gathered.FindRef(Id));
}

int64 ASteppeController::GatherAmount(int32 Id) const
{
    if (bReadOnlySave || !Grid.Cells.IsValidIndex(Id)) return 0;
    const auto& Cell=Grid.Cells[Id];
    if (!Cell.Level || Cell.Resource>=SteppeCity::ResourceCount) return 0;
    return FMath::Min3(10*int64(Cell.Level),SteppeCity::WalletMaxEach-Stock(Cell.Resource),Reserves(Id));
}

int64 ASteppeController::Gather(int32 Id)
{
    Settle();
    const int64 Amount=GatherAmount(Id);
    if (!Amount) return 0;
    const int32 Resource=Grid.Cells[Id].Resource;
    Wallet[Resource]+=Amount;
    if (Wallet[Resource]==SteppeCity::WalletMaxEach) Remainders[Resource]=0;
    Gathered.FindOrAdd(Id)+=Amount;
    Commit(FGuid::NewGuid());
    return Amount;
}
