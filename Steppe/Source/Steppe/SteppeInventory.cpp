#include "SteppeGame.h"
#include <numeric>

namespace
{
bool KnownItem(int32 Item)
{
    return Item>=0 && Item<SteppeCity::ItemCount;
}

// Items arrive in ascending denomination order. Search largest first, keeping
// the first mix for equal totals. A plain greedy split can waste hours (e.g.
// 9 hours remaining with an 8-hour item and three 3-hour items).
struct FStackPicker
{
    struct FOption
    {
        int32 Item;
        int64 Unit,Available,Step,Supply,Take=0;
    };
    TArray<FOption,TInlineAllocator<12>> Options;
    int64 BestExcess=MAX_int64;
    TSet<TPair<int32,int64>> Visited;

    void Add(int32 Item,int64 Unit,int64 Available,int64 Supply)
    {
        if (Available>0)
        {
            const int64 Step=Options.IsEmpty() ? Unit : std::gcd(Options.Last().Step,Unit);
            Options.Add({Item,Unit,Available,Step,Supply});
        }
    }

    void Cover(int32 Index,int64 Left,SteppeCity::FItemBatch& Batch)
    {
        auto& Choice=Options[Index];
        // Every possible total here is a multiple of the remaining stack GCD.
        const int64 Floor=(Choice.Step-Left%Choice.Step)%Choice.Step;
        if (Left>Choice.Supply || BestExcess<=Floor) return;
        // Larger denominations can reach the same remainder by different paths.
        // The first path always has priority, even when no exact mix exists.
        bool Seen=false;
        Visited.Add({Index,Left},&Seen);
        if (Seen) return;
        const int64 Max=FMath::Min(Choice.Available,1+(Left-1)/Choice.Unit);
        // Bound the search independently of inventory size. Beyond one common
        // multiple per smaller size, some smaller items can be exchanged for
        // the same value in larger items, a mix already visited above.
        int64 Min=Max;
        for (int32 J=0; J<Index && Min>0; ++J)
            Min-=Options[J].Unit/std::gcd(Options[J].Unit,Choice.Unit);
        Min=FMath::Max<int64>(0,Min);
        for (int64 N=Max; N>=Min && BestExcess>Floor; --N)
        {
            Choice.Take=N;
            const int64 Rest=Left-N*Choice.Unit;
            if (Rest>0)
            {
                if (Index>0) Cover(Index-1,Rest,Batch);
                continue;
            }
            if (-Rest>=BestExcess) continue;
            BestExcess=-Rest;
            for (int32 J=0; J<Options.Num(); ++J)
                Batch.Quantity[Options[J].Item]=J<Index ? 0 : Options[J].Take;
        }
    }
};
}

int64 ASteppeController::Owned(int32 Item) const
{
    return KnownItem(Item) ? Stacks.FindRef(FName(SteppeCity::Items[Item].Id)) : 0;
}

int64 ASteppeController::Pending(int32 Item) const
{
    return KnownItem(Item) ? PendingStacks.FindRef(FName(SteppeCity::Items[Item].Id)) : 0;
}

bool ASteppeController::UnlimitedSpeedups() const
{
#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    return bTestProfile && bUnlimitedSpeedups && CanTest();
#else
    return false;
#endif
}

int64 ASteppeController::MaxUse(int32 Item,FGuid JobId) const
{
    using namespace SteppeCity;
    if (!KnownItem(Item) || bReadOnlySave) return 0;
    const int64 CountOwned=Owned(Item);
    const auto& Def=Items[Item];
    if (Def.Resource!=EResource::None)
        return FMath::Min(CountOwned,(WalletMaxEach-Stock(int32(Def.Resource)))/Def.Amount);
    const int64 Left=RemainingAt(FindJob(JobId));
    if (Left<=0) return 0;
    const int64 Needed=1+(Left-1)/Def.Seconds;
    return UnlimitedSpeedups() ? Needed : FMath::Min(CountOwned,Needed);
}

// A grant and the retry of a queued grant share this path. No pending items
// are consumed until the player has actually made room in the same stack.
bool ASteppeController::Deliver(int32 Item,int64 Quantity)
{
    using namespace SteppeCity;
    if (!KnownItem(Item) || Quantity<0 || Quantity>MAX_int64-Pending(Item)) return false;
    const FName Key(Items[Item].Id);
    const int64 Requested=Pending(Item)+Quantity;
    const int64 Granted=FMath::Min(StackMax-Owned(Item),Requested);
    if (Granted) Stacks.FindOrAdd(Key)+=Granted;
    if (Requested>Granted) PendingStacks.Add(Key,Requested-Granted);
    else PendingStacks.Remove(Key);
    return true;
}

bool ASteppeController::GrantItem(int32 Item,int64 Quantity,FGuid TransactionId)
{
    // Leave space even in the overflow queue for every remaining HQ reward.
    constexpr int64 Reserve=2*SteppeCity::Catalog[int32(SteppeCity::EBuilding::Headquarters)].MaxLevel;
    if (!BeginOrder(-1,TransactionId) || Quantity<=0 || Quantity>SteppeCity::StackMax ||
        Pending(Item)>MAX_int64-Reserve-Quantity ||
        !Deliver(Item,Quantity)) return false;
    Commit(TransactionId);
    return true;
}

void ASteppeController::RewardHQ(int32 Level)
{
    using namespace SteppeCity;
    if (Level<=RewardedHQ) return;
    for (int32 I=0; I<ItemCount; ++I)
    {
        const auto& Item=Items[I];
        if (Item.Resource!=EResource::None && Item.Amount==1000) Deliver(I,1);
        if (Item.Resource==EResource::None && Item.Seconds==300) Deliver(I,2);
    }
    RewardedHQ=Level;
}

bool ASteppeController::UseItem(int32 Item,int64 Quantity,FGuid JobId,bool Confirmed,
    int64 ExpectedRevision,FGuid TransactionId)
{
    using namespace SteppeCity;
    if (ExpectedRevision<0 || !BeginOrder(ExpectedRevision,TransactionId)) return false;
    const int64 Max=MaxUse(Item,JobId);
    if (Quantity<=0 || Quantity>Max) return false;

    const auto& Def=Items[Item];
    const bool Speed=Def.Resource==EResource::None;
    const int64 Unit=Speed ? Def.Seconds : Def.Amount;
    if (Unit<=0 || Quantity>MAX_int64/Unit) return false;
    const int64 Value=Quantity*Unit;
    const int32 Plot=Speed ? FindJob(JobId) : INDEX_NONE;
    if (Speed && Plot<0) return false;
    if (!Confirmed && NeedsItemConfirmation(Quantity,Max,Speed ? Value : 0,Speed ? RemainingAt(Plot) : 0)) return false;

    if (!Speed || !UnlimitedSpeedups()) ConsumeItems(Item,Quantity);
    if (Speed) ReduceJob(Plot,Value);
    else CreditPack(int32(Def.Resource),Value);
    Commit(TransactionId);
    return true;
}

void ASteppeController::ConsumeItems(int32 Item,int64 Quantity)
{
    const FName Key(SteppeCity::Items[Item].Id);
    int64& CountOwned=Stacks.FindChecked(Key);
    CountOwned-=Quantity;
    if (!CountOwned) Stacks.Remove(Key);
    Deliver(Item,0);
}

void ASteppeController::CreditPack(int32 Resource,int64 Amount)
{
    Wallet[Resource]+=Amount;
    if (Wallet[Resource]==SteppeCity::WalletMaxEach) Remainders[Resource]=0;
}

void ASteppeController::ReduceJob(int32 Plot,int64 Seconds)
{
    auto& Build=Progress.FindChecked(Plot);
    Build.SecondsLeft-=FMath::Min(Seconds,Build.SecondsLeft);
    if (!Build.SecondsLeft) CompleteJob(Plot);
}

SteppeCity::FItemBatch ASteppeController::SuggestItems(const SteppeCity::FItemTarget& Request) const
{
    using namespace SteppeCity;
    FItemBatch Batch;
    if (bReadOnlySave || !IsSettlement(Request.Design)) return Batch;
    const bool Speed=Request.Job.IsValid();
    if (Speed)
    {
        if (FindJob(Request.Job)!=Request.Plot || Request.Plot<0 || PlanAt(Request.Plot)!=Request.Design ||
            LevelAt(Request.Plot)+1!=Request.Level) return Batch;
        Batch.Needed[ResourceCount]=RemainingAt(Request.Plot);
    }
    else
    {
        if (Request.Plot<0)
        {
            if (Request.Level!=1 || !NeedsResources(BuildBlock(Request.Design))) return Batch;
        }
        else if (PlanAt(Request.Plot)!=Request.Design || LevelAt(Request.Plot)+1!=Request.Level ||
            !NeedsResources(UpgradeBlock(Request.Plot))) return Batch;
        const auto Price=Catalog[Request.Design].Cost(Request.Level);
        for (int32 R=0; R<ResourceCount; ++R)
            Batch.Needed[R]=FMath::Max<int64>(0,Price[R]-Stock(R));
    }

    Batch.Ready=true;
    for (int32 R=0; R<=ResourceCount; ++R)
    {
        const int64 Need=Batch.Needed[R];
        if (!Need) continue;
        const int64 Room=Speed ? MAX_int64 : WalletMaxEach-Stock(R);
        FStackPicker Picker;
        int64 Supply=0;
        for (int32 I=0; I<ItemCount; ++I)
        {
            if (int32(Items[I].Resource)!=R) continue;
            const int64 Unit=Speed ? Items[I].Seconds : Items[I].Amount;
            const int64 Available=FMath::Min(MaxUse(I,Request.Job),Room/Unit);
            Supply+=FMath::Min(Need-Supply,Available*Unit);
            Picker.Add(I,Unit,Available,Supply);
        }
        if (Supply<Need)
        {
            // Partial speedups are useful. Never open packs for an unaffordable order.
            for (const auto& Choice:Picker.Options) Batch.Quantity[Choice.Item]=Choice.Available;
            Batch.Added[R]=Supply;
            if (!Supply || !Speed) Batch.Ready=false;
            continue;
        }
        Picker.Cover(Picker.Options.Num()-1,Need,Batch);
        if (Picker.BestExcess>Room-Need) Batch.Ready=false;
        else Batch.Added[R]=Need+Picker.BestExcess;
    }
    return Batch;
}

bool ASteppeController::ApplyItems(const SteppeCity::FItemTarget& Request,const SteppeCity::FItemBatch& Shown,
    int64 ExpectedRevision,FGuid TransactionId)
{
    using namespace SteppeCity;
    if (ExpectedRevision<0 || !Shown.Ready || !BeginOrder(ExpectedRevision,TransactionId)) return false;
    // Production and timers advance without a revision change. Never substitute
    // a new mix between the preview and the release of the confirm button.
    const auto Batch=SuggestItems(Request);
    if (!Batch.Ready || !Batch.SameItems(Shown)) return false;

    if (!Request.Job.IsValid() || !UnlimitedSpeedups())
        for (int32 I=0; I<ItemCount; ++I)
            if (Batch.Quantity[I]) ConsumeItems(I,Batch.Quantity[I]);
    if (Request.Job.IsValid()) ReduceJob(Request.Plot,Batch.Added[ResourceCount]);
    else
        for (int32 R=0; R<ResourceCount; ++R)
            if (Batch.Added[R]) CreditPack(R,Batch.Added[R]);
    Commit(TransactionId);
    return true;
}
