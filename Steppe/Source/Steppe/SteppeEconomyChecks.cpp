#include "SteppeGame.h"

#if !UE_BUILD_SHIPPING
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMeshActor.h"
#include "Misc/ScopeExit.h"

// Run inside CityTour, on the same controller, actors and save code as play.
// Never load a named player slot, including the developer's test city.
void ASteppeController::EconomyChecks()
{
    using namespace SteppeCity;
    auto Require=[](bool OK,const TCHAR* What) {
        if (OK)
        {
            UE_LOG(LogTemp,Display,TEXT("Steppe check passed: %s"),What);
        }
        else
        {
            UE_LOG(LogTemp,Error,TEXT("Steppe check failed: %s"),What);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
        return OK;
    };
    if (!Require(bChecking && CitySlot.IsEmpty(),TEXT("economy checks start without a save target"))) return;
    const FString Prefix=TEXT("SteppeChecks_")+FGuid::NewGuid().ToString();
    const FString Normal=Prefix+TEXT("_Normal"), Old=Prefix+TEXT("_V3"), Sandbox=Prefix+TEXT("_Test");
    auto OriginalClock=MoveTemp(Clock);
    int64 Time=1'800'000'000;
    Clock=[&Time]() { return Time; };
    ON_SCOPE_EXIT
    {
        CitySlot.Reset();
        Clock=MoveTemp(OriginalClock);
        ResetCity();
        for (const FString& Slot:{Normal,Old,Sandbox})
            if (UGameplayStatics::DoesSaveGameExist(Slot,0))
                Require(UGameplayStatics::DeleteGameInSlot(Slot,0),TEXT("remove isolated economy save"));
    };
    auto Elapse=[&](int64 Seconds) { Time+=Seconds; Settle(); };
    auto Item=[](const TCHAR* Id) -> int32 {
        for (int32 I=0; I<ItemCount; ++I) if (FCString::Strcmp(Id,Items[I].Id)==0) return I;
        return INDEX_NONE;
    };
    const int32 Pack=Item(TEXT("food_1000")), Large=Item(TEXT("food_5000000"));
    const int32 Minute=Item(TEXT("build_60")), Five=Item(TEXT("build_300")), Hour=Item(TEXT("build_3600"));
    constexpr int32 Pasture=int32(EBuilding::LivestockPasture), Hospital=int32(EBuilding::Hospital);
    constexpr int32 HQPlan=int32(EBuilding::Headquarters);
    constexpr int32 Warehouse=int32(EBuilding::Warehouse), Watchtower=int32(EBuilding::Watchtower);
    constexpr int32 Field=4*Columns+5, Other=4*Columns+12, MoveTarget=4*Columns+19, Tower=TowerPlot;
    constexpr int64 StarterTowerPower=Catalog[Watchtower].PowerAt(1);
    TSet<FName> UniqueItems;
    for (const auto& Def:Items) UniqueItems.Add(FName(Def.Id));
    if (!Require(ItemCount==51 && UniqueItems.Num()==51 && Pack>=0 && Large>=0 &&
        Minute>=0 && Five>=0 && Hour>=0,TEXT("51 distinct item IDs and all required reward and test items"))) return;
    auto Use=[&](int32 Index,int64 Quantity,FGuid Job={},bool Confirmed=false) {
        return UseItem(Index,Quantity,Job,Confirmed,Revision(),FGuid::NewGuid());
    };
    auto Give=[&](int32 Index,int64 Quantity) { return GrantItem(Index,Quantity,FGuid::NewGuid()); };
    auto Starter=[&]() {
        for (int32 R=0; R<ResourceCount; ++R) if (Stock(R)!=StarterWallet[R]) return false;
        return HQLevel()==1 && LevelAt(Tower)==1 && Progress.Num()==2 && !Owners.Contains(Tower);
    };

    // Replay a normal city. The only time skips here are waits for income or
    // for the actual job duration. Never open packs, edit levels or grant funds.
    ResetCity();
    if (!Require(Starter() && Stacks.IsEmpty() && PendingStacks.IsEmpty() && Power()==500+StarterTowerPower && PendingPower()==0,
        TEXT("new city has HQ 1, perimeter towers 1, starter balances and empty backpack"))) return;
    const int32 HQ=Layout.IndexOfByKey(HQPlan);
    int32 PaidJobs=0;
    TSet<int32> Visited;
    Visited.Add(HQPlan*100+1);
    Visited.Add(Watchtower*100+1);
    auto Order=[&](int32 Plan,int32 Plot,int32 Level) {
        const auto& Design=Catalog[Plan];
        const auto Cost=Design.Cost(Level);
        int64 Wait=0;
        for (int32 R=0; R<ResourceCount; ++R)
        {
            const int64 Missing=Cost[R]-Stock(R);
            if (Missing<=0) continue;
            const int64 Rate=Production(R);
            if (!Rate || Missing>MAX_int64/3600) return false;
            Wait=FMath::Max(Wait,1+(Missing*3600-1)/Rate);
        }
        Elapse(Wait);
        const auto Before=Wallet;
        const int64 PreviousPower=Power(),Gain=Design.PowerAt(Level)-Design.PowerAt(Level-1);
        if (Level==1 ? !SetPlot(Plot,Plan) : !StartUpgrade(Plot)) return false;
        if (Gain<=0 || Power()!=PreviousPower || PendingPower()!=Gain) return false;
        if (LevelAt(Plot)!=Level-1 || RemainingAt(Plot)!=Design.Duration(Level) ||
            ActivePlots().Num()!=1 || !JobAt(Plot).IsValid() || !UpgradeBlock(Plot)) return false;
        for (int32 R=0; R<ResourceCount; ++R) if (Before[R]-Stock(R)!=Cost[R]) return false;
        Elapse(Design.Duration(Level));
        if (LevelAt(Plot)!=Level || RemainingAt(Plot) || JobAt(Plot).IsValid()) return false;
        if (Power()!=PreviousPower+Gain || PendingPower()) return false;
        ++PaidJobs;
        Visited.Add(Plan*100+Level);
        return true;
    };
    TArray<int32> PlotsByPlan[SettlementCount];
    PlotsByPlan[HQPlan].Add(HQ);
    PlotsByPlan[Watchtower].Add(Tower);
    for (int32 Level=1; Level<=21; ++Level)
    {
        if (Level>1 && !Require(Order(HQPlan,HQ,Level),
            *FString::Printf(TEXT("ordinary HQ %d to %d with one payment"),Level-1,Level))) return;
        const int32 Slots=ProducerSlots(Level);
        for (int32 I=1; I<SettlementCount; ++I)
        {
            const auto& Plan=Catalog[I];
            const int32 Allowed=Plan.Output==EResource::None ? 1 : Slots;
            if (Plan.HQFor(1)>Level)
            {
                if (!BuildBlock(I)) { Require(false,TEXT("honor HQ placement requirement")); return; }
                continue;
            }
            if (InstanceLimit(I)!=Allowed) { Require(false,TEXT("HQ producer slot threshold")); return; }
            while (PlotsByPlan[I].Num()<Allowed)
            {
                int32 Id=0;
                while (Id<Capacity && !IsClear(Id,I)) ++Id;
                if (Id==Capacity || !Order(I,Id,1))
                {
                    Require(false,*FString::Printf(TEXT("place %s at HQ %d"),Plan.Name,Level));
                    return;
                }
                PlotsByPlan[I].Add(Id);
            }
            if (InstanceCount(I)!=Allowed || !BuildBlock(I)) { Require(false,TEXT("enforce slot limit")); return; }
        }

        // A prerequisite can appear later in the catalog and need this very
        // level. Revisit deferred upgrades after finishing their dependencies.
        for (;;)
        {
            const int32 JobsBefore=PaidJobs;
            int32 Deferred=INDEX_NONE;
            for (int32 I=1; I<SettlementCount; ++I)
            {
                const auto& Plan=Catalog[I];
                for (int32 Id:PlotsByPlan[I])
                {
                    for (int32 N=LevelAt(Id)+1; N<=Level; ++N)
                    {
                        bool Ready=true;
                        for (const auto& Need:Plan.At(N).RequiredBuildings)
                            if (HighestLevel(Need.Plan)<Need.Level) Ready=false;
                        if (!Ready)
                        {
                            if (!UpgradeBlock(Id)) { Require(false,TEXT("reject missing building prerequisite")); return; }
                            Deferred=I;
                            break;
                        }
                        if (!Order(I,Id,N))
                        {
                            Require(false,*FString::Printf(TEXT("upgrade %s to %d with every slot occupied"),Plan.Name,N));
                            return;
                        }
                    }
                    if (LevelAt(Id)==Level && Level<21 && Plan.HQFor(Level+1)>Level && !UpgradeBlock(Id))
                    {
                        Require(false,TEXT("upgrade cannot outrun required HQ"));
                        return;
                    }
                }
            }
            if (Deferred==INDEX_NONE) break;
            if (JobsBefore==PaidJobs)
            {
                Require(false,*FString::Printf(TEXT("resolve %s prerequisites at HQ %d"),Catalog[Deferred].Name,Level));
                return;
            }
        }
        if (Level==1 || Level==5 || Level==10 || Level==15)
            Require(InstanceCount(Pasture)==Slots,*FString::Printf(TEXT("all five producer types have %d slots at HQ %d"),Slots,Level));
    }
    const auto FinalWallet=Wallet;
    bool Maxed=Progress.Num()==43 && Visited.Num()==588 && PaidJobs==43*21-2;
    for (const auto& Plots:PlotsByPlan)
        for (int32 Id:Plots)
            Maxed&=LevelAt(Id)==21 && UpgradeBlock(Id) && !StartUpgrade(Id);
    Require(Maxed && Wallet==FinalWallet,TEXT("588 unique rows, 901 paid jobs, all 43 logical buildings at 21 reject level 22 without payment"));
    const int32 Mine=int32(EBuilding::GoldMine);
    const auto* Mines=PowerRows().FindByPredicate([=](const FPowerRow& Row){ return Row.Plan==Mine; });
    const auto* Towers=PowerRows().FindByPredicate([=](const FPowerRow& Row){ return Row.Plan==Watchtower; });
    Require(Power()==26'550'000 && PowerRows().Num()==SettlementCount && Mines && Mines->Instances==4 &&
        Mines->Total==2'000'000 && !Mines->Gain && Towers && Towers->Instances==1 && Towers->Total==1'000'000,
        TEXT("all 901 net gains after completion only, four gold mines, one tower group and 26,550,000 permanent power"));
    auto Value=[&](FName Id) {
        const auto* Attr=Attributes().FindByPredicate([&](const FAttribute& A){ return A.Id==Id; });
        return Attr && Attr->Available ? Attr->Value : int64(-1);
    };
    Require(Value(TEXT("Hourly.Food"))==176000 && Value(TEXT("Daily.Food"))==4'224'000 &&
        Value(TEXT("Protected.Food"))==FMath::Min<int64>(Stock(0),6'000'000) &&
        Value(TEXT("Vulnerable.Food"))+Value(TEXT("Protected.Food"))==Stock(0) &&
        Value(TEXT("Backpack.Food"))==20000 && Value(TEXT("Potential.Food"))==Stock(0)+20000 &&
        Value(TEXT("Development"))==100 && Value(TEXT("Completed"))==43,
        TEXT("city attributes match production, protection, spendable wallet, sealed value and development"));
    bool Rewards=Owned(Five)==40 && RewardedHQ==21;
    for (int32 I=0; I<ItemCount; ++I) if (Items[I].Amount==1000) Rewards&=Owned(I)==20;
    Require(Rewards,TEXT("exactly one set of five packs and two speedups per completed HQ upgrade"));
    UE_LOG(LogTemp,Display,TEXT("Ordinary progression over %lld simulated seconds, ending food %lld and gold %lld"),
        Time-1'800'000'000,Stock(0),Stock(4));
    const int64 EndTime=Time;
    Time=MAX_int64;
    Settle();
    bool Capped=true;
    for (int32 R=0; R<ResourceCount; ++R) Capped&=Stock(R)==WalletMaxEach && !Remainders[R];
    Require(Capped,TEXT("elapsed interval near INT64_MAX saturates every wallet without multiplication overflow"));
    Time=EndTime;

    // Simulate the previous revision mid-upgrade. Its remaining time was bought at
    // the old 40% floor. Neither elapsed settlement nor migration reprices it.
    CitySlot=Normal;
    auto* PaidV4=NewObject<USteppeCitySave>();
    PaidV4->Revision=4;
    PaidV4->Wallet={4567,5678,6789,7890,8901};
    PaidV4->Remainders.Init(0,ResourceCount);
    PaidV4->Stacks.Add(FName(Items[Pack].Id),13);
    PaidV4->LastSettled=Time;
    PaidV4->Plots.Add(HQ,FName(Catalog[HQPlan].Key));
    PaidV4->Progress.Add(HQ).Level=21;
    PaidV4->Plots.Add(Field,FName(Catalog[Mine].Key));
    auto& UpgradeV4=PaidV4->Progress.Add(Field);
    UpgradeV4.Level=20;
    UpgradeV4.JobId=FGuid::NewGuid();
    UpgradeV4.SecondsLeft=3'628'800;
    if (!Require(UGameplayStatics::SaveGameToSlot(PaidV4,Normal,0),TEXT("write paid V4 fixture"))) return;
    LoadLayout();
    const uint64 Epoch=PowerEpoch();
    const int64 PaidPower=Catalog[HQPlan].PowerAt(21)+Catalog[Mine].PowerAt(20)+StarterTowerPower;
    LoadLayout();
    Require(!bSaveFailed && PowerEpoch()!=Epoch && Power()==PaidPower && Owned(Pack)==13 &&
        Wallet==PaidV4->Wallet && JobAt(Field)==UpgradeV4.JobId && LevelAt(Field)==20 &&
        RemainingAt(Field)==3'628'800 && PendingPower()==Catalog[Mine].PowerAt(21)-Catalog[Mine].PowerAt(20),
        TEXT("V4 migration preserves two loads of power, position, inventory, wallet and paid duration"));
    Time+=3'628'800;
    LoadLayout();
    LoadLayout();
    Require(LevelAt(Field)==21 && Power()==3'500'000+StarterTowerPower && !PendingPower() &&
        SetPlot(Other,Mine,Field) && Power()==3'500'000+StarterTowerPower && !SetPlot(Other,INDEX_NONE) && Power()==3'500'000+StarterTowerPower,
        TEXT("offline finish counts once and the permanent building preserves power after moving"));
    CitySlot.Reset();

    // The 30-minute fixture overrides only the in-flight timer. The previous
    // output stays active until that boundary even across a process restart.
    ResetCity();
    if (!Require(SetPlot(Other,Warehouse),TEXT("place warehouse at HQ 1"))) return;
    Elapse(RemainingAt(Other));
    if (!Require(SetPlot(Field,Pasture),TEXT("pasture placed for time split"))) return;
    Elapse(RemainingAt(Field));
    Require(Stock(0)>Catalog[Warehouse].ProtectionAt(LevelAt(Other)),
        TEXT("warehouse protection does not clamp the starting wallet"));
    Wallet[0]=2499;
    Elapse(11);
    Require(Stock(0)==2499 && Remainders[0]==3300,TEXT("sub-unit carry is exact"));
    Elapse(13);
    Require(Stock(0)==2501 && !Remainders[0],TEXT("income crosses 2,499 to 2,501 with a level-one warehouse"));
    Time-=10;
    Settle();
    Elapse(10);
    Require(Stock(0)==2501 && !Remainders[0],TEXT("clock rollback and repeated timestamp do not pay twice"));
    const FGuid UpgradeRequest=FGuid::NewGuid();
    if (!Require(OrderUpgrade(HQ,Revision(),UpgradeRequest),TEXT("unlock pasture upgrade"))) return;
    Elapse(RemainingAt(HQ));
    const auto PaidOnce=Wallet;
    Require(!OrderUpgrade(HQ,Revision(),UpgradeRequest) && Wallet==PaidOnce && RemainingAt(HQ)==0,
        TEXT("duplicate upgrade request cannot buy the following HQ level"));
    if (!Require(StartUpgrade(Field),TEXT("paid pasture upgrade"))) return;
    Wallet[0]=Remainders[0]=0;
    Progress.FindChecked(Field).SecondsLeft=1800;
    Elapse(3600);
    Require(Stock(0)==400 && LevelAt(Field)==2 && !Remainders[0],
        TEXT("one pasture at 300 then 500 per hour pays exactly 400 food in the split hour"));
    CitySlot=Normal;
    Elapse(1);
    SaveLayout();
    Time+=3600;
    LoadLayout();
    LoadLayout();
    if (!Require(!bSaveFailed && Stock(0)==900 && Remainders[0]==500 && Owned(Five)==2,
        TEXT("offline income settles once across two reloads with carry and rewards"))) return;
    CitySlot.Reset();

    // Start an upgrade between two new builds and persist all three jobs.
    ResetCity();
    CitySlot=Normal;
    if (!Require(Give(Minute,6) && SetPlot(Other,Warehouse) && StartUpgrade(HQ) && SetPlot(Field,Pasture) &&
        ActivePlots().Num()==3 && BuildBlock(Pasture) && BuildBlock(Warehouse) && BuildBlock(Watchtower),
        TEXT("new buildings and an upgrade start in parallel without bypassing slots or HQ requirements"))) return;
    for (int32 R=0; R<ResourceCount; ++R)
        if (Stock(R)!=StarterWallet[R]-Catalog[Warehouse].Cost(1)[R]-Catalog[HQPlan].Cost(2)[R]-Catalog[Pasture].Cost(1)[R])
        {
            Require(false,TEXT("charge each concurrent job exactly once"));
            return;
        }
    const FGuid WarehouseJob=JobAt(Other), FieldJob=JobAt(Field), HQJob=JobAt(HQ);
    // Run the visual clock independently of payment and settlement. Exercise
    // an active move as well as the release paths for removal and speedups.
    auto Crew=[&](int32 Site,bool AtWork=false) {
        int32 Total=0;
        for (int32 I=0; I<Workers.Active; ++I)
        {
            const auto& Person=Workers.People[I];
            if (Person.Site==Site && (!AtWork || Person.Beat>=0)) ++Total;
        }
        return Total;
    };
    auto Walk=[&](int32 Frames) {
        bool Clear=true;
        for (int32 I=0; I<Frames; ++I)
        {
            Workers.Tick(*this,1./30);
            Clear&=Workers.Active==FCityWorkers::Population(HQLevel());
            for (int32 J=0; J<Workers.People.Num(); ++J)
            {
                const auto& P=Workers.People[J];
                const bool Hidden=!bCity || J>=Workers.Active;
                Clear&=P.Body->IsHidden()==Hidden && P.Shadow->IsHidden()==Hidden;
                if (J>=Workers.Active) continue;
                Clear&=P.Material && InCity(TileAt(P.Position)) && PlotAt(TileAt(P.Position))<0 &&
                    (P.Beat<0 || (RemainingAt(P.Site)>0 && P.Route.IsEmpty() && TileAt(P.Position)==P.Station));
            }
        }
        return Clear;
    };
    const auto BeforeWalk=Wallet;
    Require(Walk(1) && Workers.Active==4 && Crew(HQ)==1 && Crew(Other)==1 && Crew(Field)==1 && Crew(INDEX_NONE)==1,
        TEXT("HQ 1 sends one worker to each of three jobs and keeps one roaming"));
    bool Gates=Workers.ActiveDeliveries==3 && Workers.Supplies.Num()==3;
    for (const auto& Supply:Workers.Supplies)
        for (int32 R=0; R<ResourceCount; ++R)
        {
            Gates&=Supply.Routes[R].IsEmpty()==(Supply.Cost[R]==0);
            for (const auto& Route:Supply.Routes[R]) Gates&=Route.Source==INDEX_NONE;
        }
    Require(Gates,TEXT("jobs without a completed supply building dispatch only paid resources from the gates"));
    Require(Walk(480) && Crew(HQ,true)==1 && Crew(Other,true)==1 && Crew(Field,true)==1 &&
        Wallet==BeforeWalk && RemainingAt(HQ)==Catalog[HQPlan].Duration(2),
        TEXT("workers reach clear ground, use tools only at their station and leave the economy alone"));
    CitySlot.Reset();
    Require(SetPlot(MoveTarget,Warehouse,Other) && Walk(1) && !Crew(Other) && Crew(MoveTarget)==1 &&
        !SetPlot(MoveTarget,INDEX_NONE) && Walk(1) && Crew(MoveTarget)==1,TEXT("move redirects a crew and its construction stays active"));
    CitySlot=Normal;
    LoadLayout();
    if (!Require(!bSaveFailed && JobAt(Other)==WarehouseJob && JobAt(Field)==FieldJob && JobAt(HQ)==HQJob &&
        Use(Minute,1,FieldJob,true) && LevelAt(Field)==1 && ActivePlots().Num()==2 &&
        RemainingAt(Other)==Catalog[Warehouse].Duration(1) && RemainingAt(HQ)==Catalog[HQPlan].Duration(2),
        TEXT("parallel jobs survive reload and a speedup only finishes its chosen building"))) return;
    Require(Walk(1) && !Crew(Field) && Crew(HQ)>=1 && Crew(Other)>=1 && Crew(HQ)+Crew(Other)==3,
        TEXT("reload restores live assignments and a speedup releases only the finished job"));
    bool Restored=Workers.ActiveDeliveries==2 && Workers.Supplies.Num()==2;
    for (const auto& Supply:Workers.Supplies)
    {
        Restored&=Supply.Plot!=Field && Progress.FindChecked(Supply.Plot).PaidCosts.Num()==ResourceCount;
        for (const auto& Route:Supply.Routes[int32(EResource::Food)]) Restored&=Route.Source==Field;
    }
    Require(Restored,TEXT("reload reconstructs paid deliveries and speedup makes the pasture a usable food source"));
    Elapse(RemainingAt(HQ));
    Require(Walk(1) && Crew(INDEX_NONE)==5 && Workers.Active==5 && !Workers.ActiveDeliveries && Workers.Supplies.IsEmpty(),
        TEXT("all residents resume roaming when the last job completes"));
    const auto BeforeTower=Wallet;
    ShowPlan(INDEX_NONE,Tower);
    bUpgradeOpen=true;
    Require(Walk(30) && Crew(Tower)==2 && !Crew(Tower,true) && !RemainingAt(Tower) && Wallet==BeforeTower,
        TEXT("a valid blueprint draws nearby workers without starting tools or spending"));
    ShowPlan(INDEX_NONE);
    Require(Walk(1) && !Crew(Tower),TEXT("cancel releases both preview workers"));
    if (!Require(HQLevel()==2 && LevelAt(Other)==1 && !StartUpgrade(HQ) && Wallet==BeforeTower &&
        !SetPlot(MoveTarget,Watchtower) && !SetPlot(MoveTarget,Watchtower,Tower),
        TEXT("permanent towers stay off the lawn and watchtower 1 prevents HQ 3 without payment"))) return;
    if (!Require(StartUpgrade(Tower) && !StartUpgrade(Other) && !StartUpgrade(HQ),
        TEXT("watchtower 1 cannot unlock HQ 3 and another upgrade must wait"))) return;
    Require(Walk(60) && Crew(Tower,true)>0,TEXT("a worker starts swinging at the perimeter before the tower upgrade ends"));
    Elapse(RemainingAt(Tower));

    // A successful, partial speedup survives both a restart and a retry,
    // including the shortened timer and the same stable job identifier.
    const FGuid SpeedRequest=FGuid::NewGuid();
    if (!Require(StartUpgrade(HQ),TEXT("completed watchtower 2 unlocks HQ 3"))) return;
    const FGuid PaidJob=JobAt(HQ);
    const auto PaidWallet=Wallet;
    const int64 Shortened=Catalog[HQPlan].Duration(3)-Items[Minute].Seconds;
    Require(UseItem(Minute,1,PaidJob,false,Revision(),SpeedRequest) && RemainingAt(HQ)==Shortened,
        TEXT("partial speedup applies without waste"));
    LoadLayout();
    Require(JobAt(HQ)==PaidJob && !UseItem(Minute,1,PaidJob,true,Revision(),SpeedRequest) &&
        Owned(Minute)==4 && RemainingAt(HQ)==Shortened && PaidWallet==Wallet,
        TEXT("retry after restart preserves the shortened timer, charge and quantity"));
    CitySlot.Reset();

    ResetCity();
    Wallet.Init(0,ResourceCount);
    const FGuid GrantId=FGuid::NewGuid();
    const int64 Stale=Revision();
    Require(GrantItem(Large,StackMax,GrantId) && !GrantItem(Large,StackMax,GrantId) && !Pending(Large) &&
        !StartUpgrade(HQ) && !SetPlot(Field,Pasture) && !UseItem(Large,1,{},false,Stale,FGuid::NewGuid()),
        TEXT("sealed packs stay separate, duplicated grant and stale use rejected"));
    constexpr int64 Quantity=199'999'999, Total=999'999'995'000'000;
    Require(MaxUse(Large)==Quantity && !Use(Large,-1) && !Use(Large,0) &&
        !Use(Large,MAX_int64,{},true) && !Use(Large,Quantity) && Stock(0)==0 && Owned(Large)==StackMax,
        TEXT("reject invalid, overflowing and unconfirmed bulk quantities without partial effects"));
    CitySlot=Normal;
    const FGuid UseId=FGuid::NewGuid();
    Require(UseItem(Large,Quantity,{},true,Revision(),UseId) && Stock(0)==Total &&
        !MaxUse(Large) && !Use(Large,1) && Owned(Large)==StackMax-Quantity,
        TEXT("199,999,999 x 5M = 999,999,995,000,000 and one more fails without loss"));
    LoadLayout();
    Require(!bSaveFailed && Stock(0)==Total && Owned(Large)==StackMax-Quantity &&
        !GrantItem(Large,1,GrantId),TEXT("64-bit wallet, inventory and retry protection survive reload"));
    Wallet[0]=0;
    Require(!UseItem(Large,1,{},false,Revision(),UseId) && !Stock(0),
        TEXT("replayed use transaction cannot spend a second item after restart"));
    CitySlot.Reset();

    ResetCity();
    Wallet.Init(0,ResourceCount);
    const int32 Food100=Item(TEXT("food_100")),Wood100=Item(TEXT("wood_100"));
    const FItemTarget Refill{HQPlan,2,HQ,{}};
    Require(Give(Food100,5) && Give(Wood100,4) && Give(Pack,1),TEXT("prepare two resource shortages"));
    auto Batch=SuggestItems(Refill);
    Require(!Batch.Ready && !ApplyItems(Refill,Batch,Revision(),FGuid::NewGuid()) &&
        Owned(Food100)==5 && Owned(Wood100)==4 && !Stock(0) && !Stock(1),
        TEXT("one uncovered resource keeps every pack sealed"));
    Give(Wood100,1);
    Batch=SuggestItems(Refill);
    const int64 ShownRevision=Revision();
    Wallet[0]=100; // A producer can make a pack redundant without changing the revision.
    Require(!ApplyItems(Refill,Batch,ShownRevision,FGuid::NewGuid()) && Owned(Food100)==5 && Owned(Wood100)==5,
        TEXT("new production requires an updated preview before spending"));
    Batch=SuggestItems(Refill);
    const FGuid RefillId=FGuid::NewGuid();
    Require(Batch.Ready && Batch.Quantity[Food100]==4 && Batch.Quantity[Wood100]==5 &&
        ApplyItems(Refill,Batch,ShownRevision,RefillId) && !ApplyItems(Refill,Batch,Revision(),RefillId) &&
        Stock(0)==500 && Stock(1)==500 && Owned(Food100)==1 && Owned(Pack)==1 && !Owned(Wood100) &&
        !RemainingAt(HQ) && !UpgradeBlock(HQ),TEXT("one atomic refill covers both resources without buying the upgrade"));

    ResetCity();
    const int32 ThreeHours=Item(TEXT("build_10800")),HalfHour=Item(TEXT("build_1800")),Ten=Item(TEXT("build_600"));
    if (!Require(Give(ThreeHours,4) && Give(Hour,3) && Give(HalfHour,1) && Give(Ten,1) && StartUpgrade(HQ),
        TEXT("prepare mixed speedups"))) return;
    Progress.FindChecked(HQ).SecondsLeft=14*3600+40*60;
    const FItemTarget Speed{HQPlan,2,HQ,JobAt(HQ)};
    Batch=SuggestItems(Speed);
    Require(Batch.Ready && Batch.Quantity[ThreeHours]==4 && Batch.Quantity[Hour]==2 &&
        Batch.Quantity[HalfHour]==1 && Batch.Quantity[Ten]==1 && Batch.Added[ResourceCount]==RemainingAt(HQ),
        TEXT("14h 40m uses four three-hour, two hour, one half-hour and one ten-minute items"));
    const FGuid MixId=FGuid::NewGuid();
    Require(ApplyItems(Speed,Batch,Revision(),MixId) && !ApplyItems(Speed,Batch,Revision(),MixId) &&
        HQLevel()==2 && Owned(Hour)==1 && !Owned(ThreeHours) && !Owned(HalfHour) && !Owned(Ten) &&
        Owned(Pack)==1 && Owned(Five)==2,TEXT("mixed speedups finish once and award HQ rewards once"));

    ResetCity();
    const int32 Eight=Item(TEXT("build_28800"));
    Require(Give(Eight,1) && Give(ThreeHours,3) && StartUpgrade(HQ),TEXT("prepare uneven denominations"));
    Progress.FindChecked(HQ).SecondsLeft=9*3600;
    const FItemTarget NineHours{HQPlan,2,HQ,JobAt(HQ)};
    Batch=SuggestItems(NineHours);
    Require(Batch.Ready && Batch.Quantity[ThreeHours]==3 && !Batch.Quantity[Eight] &&
        Batch.Added[ResourceCount]==9*3600,TEXT("an exact mix beats a larger item that would waste two hours"));

    auto SpeedFixture=[&](int64 Seconds) {
        ResetCity();
        if (!Give(Hour,10) || !Give(Minute,10) || !StartUpgrade(HQ)) return FGuid();
        Progress.FindChecked(HQ).SecondsLeft=Seconds;
        return JobAt(HQ);
    };
    const FItemTarget Expiring{HQPlan,2,HQ,SpeedFixture(3601)};
    Batch=SuggestItems(Expiring);
    Elapse(1);
    Require(Batch.Quantity[Hour]==1 && Batch.Quantity[Minute]==1 &&
        !ApplyItems(Expiring,Batch,Revision(),FGuid::NewGuid()) && Owned(Hour)==10 && Owned(Minute)==10,
        TEXT("crossing a time boundary never consumes an extra speedup"));
    Elapse(3600);
    Require(!SuggestItems(Expiring).Ready && !ApplyItems(Expiring,Batch,Revision(),FGuid::NewGuid()),
        TEXT("expired quick speedup cannot spill into another job"));
    FGuid Job=SpeedFixture(3601);
    if (!Require(Job.IsValid() && MaxUse(Hour,Job)==2 && Use(Hour,1,Job) && RemainingAt(HQ)==1 &&
        Owned(Hour)==9 && LevelAt(HQ)==1,TEXT("one hour on 3,601 seconds leaves one second"))) return;
    Elapse(1);
    Require(HQLevel()==2 && !Use(Hour,1,Job,true) && !Use(Hour,1,{},true) && Owned(Hour)==9 && Owned(Pack)==1,
        TEXT("expired and absent jobs reject consumption"));
    Job=SpeedFixture(3601);
    const auto AfterCost=Wallet;
    Require(!Use(Hour,2,Job) && Owned(Hour)==10 && 2*Items[Hour].Seconds-RemainingAt(HQ)==3599 &&
        Use(Hour,2,Job,true) && Owned(Hour)==8 && !Use(Hour,2,Job,true) &&
        Wallet==AfterCost && HQLevel()==2 && Owned(Pack)==1 && Owned(Five)==2,
        TEXT("3,599 seconds wasted require confirmation, completion pays one reward without another charge"));
    Require(StartUpgrade(Tower) && RemainingAt(Tower)==Catalog[Watchtower].Duration(2),
        TEXT("excess does not transfer to next job"));
    Job=SpeedFixture(7*3600+56*60);
    const int32 EightHours=Item(TEXT("build_28800"));
    Require(Give(EightHours,1) && Use(EightHours,1,Job) && !Owned(EightHours) && HQLevel()==2,
        TEXT("an eight-hour speedup finishes 7h 56m without confirmation"));
    Job=SpeedFixture(2*3600-301);
    Require(!Use(Hour,2,Job) && RemainingAt(HQ)==2*3600-301 && Owned(Hour)==10,
        TEXT("Max leaving 5:01 unused still needs confirmation"));
    Job=SpeedFixture(2*3600-300);
    Require(MaxUse(Hour,Job)==2 && Use(Hour,2,Job) && Owned(Hour)==8 && HQLevel()==2,
        TEXT("Max leaving exactly 5:00 unused finishes immediately"));
    Job=SpeedFixture(30);
    Require(!Use(Hour,1,Job) && Owned(Hour)==10 && !Use(Minute,1,FGuid::NewGuid(),true) && Owned(Minute)==10 &&
        Use(Minute,1,Job) && Owned(Minute)==9 && HQLevel()==2,
        TEXT("at 30 seconds a one-hour item needs confirmation and a matching minute item finishes immediately"));
    Job=SpeedFixture(60);
    Require(Use(Minute,1,Job) && HQLevel()==2 && Owned(Minute)==9,TEXT("exact finish needs no excess confirmation"));
    Job=SpeedFixture(3601);
    Time+=1;
    Require(!Use(Hour,2,Job,true) && RemainingAt(HQ)==3600 && MaxUse(Hour,Job)==1 && Owned(Hour)==10,
        TEXT("recheck ceiling when elapsed time makes selected quantity excessive"));
    Time+=3600;
    Require(!Use(Hour,1,Job,true) && HQLevel()==2 && Owned(Hour)==10 && Owned(Pack)==1,
        TEXT("expiry while open settles before submission without consuming"));
    ResetCity();
    if (!Require(Give(Minute,2) && SetPlot(Field,Pasture),TEXT("create paid permanent construction for move"))) return;
    Job=JobAt(Field);
    Require(SetPlot(Other,Pasture,Field) && FindJob(Job)==Other && !SetPlot(Other,INDEX_NONE) &&
        Owned(Minute)==2 && Use(Minute,1,Job,true) && LevelAt(Other)==1 &&
        !Use(Minute,1,Job,true) && Owned(Minute)==1,
        TEXT("a job follows its permanent building and completion invalidates the speedup target"));

    // Preserve simultaneous paid timers from the older save format.
    CitySlot=Normal;
    Require(UGameplayStatics::DeleteGameInSlot(Normal,0),TEXT("clear isolated V4 before V3 import"));
    auto* Legacy=NewObject<USteppeCitySave>();
    Legacy->Revision=3;
    Legacy->Stockpile={2499.5,1500,800,500,400};
    Legacy->Gathered.Add(29*384+29,5);
    auto AddLegacy=[&](int32 Plot,int32 Plan,int32 Level,double Remaining=0) {
        Legacy->Plots.Add(Plot,FName(Catalog[Plan].Key));
        auto& State=Legacy->Progress.Add(Plot);
        State.Level=Level;
        State.Remaining=Remaining;
    };
    AddLegacy(HQ,HQPlan,2,12.75);
    AddLegacy(Field,Pasture,1);
    AddLegacy(Other,Pasture,0,2.5);
    AddLegacy(Field+6*Columns,Hospital,1);
    AddLegacy(Other+6*Columns,Hospital,1);
    AddLegacy(MoveTarget,Watchtower,2);
    if (!Require(UGameplayStatics::SaveGameToSlot(Legacy,Old,0),TEXT("write isolated V3 fixture"))) return;
    LoadLayout({},{},Old);
    const FGuid MigratedJob=JobAt(HQ);
    LoadLayout({},{},Old);
    if (!Require(!bSaveFailed && Progress.Num()==6 && InstanceCount(Hospital)==2 && LevelAt(Tower)==2 && PlotAt(MoveTarget)<0 &&
        Stock(0)==2499 && Remainders[0]==1800 && Gathered.FindRef(29*384+29)==5 &&
        RemainingAt(HQ)==13 && RemainingAt(Other)==3 && MigratedJob.IsValid() &&
        JobAt(HQ)==MigratedJob && !Owned(Pack) && !Owned(Five),
        TEXT("V3 import twice keeps fractional stock, gathering, excess plots and both paid jobs without retroactive rewards"))) return;
    Time+=13;
    LoadLayout();
    LoadLayout();
    Require(!bSaveFailed && Stock(1)==1500 && Stock(0)==2501 && Remainders[0]==1500 &&
        Owned(Pack)==1 && Owned(Five)==2 && HQLevel()==3 && LevelAt(Other)==1 &&
        BuildBlock(Pasture) && BuildBlock(Hospital) && StartUpgrade(Other),
        TEXT("restart splits income around concurrent completions, rewards once and permits excess producer upgrades"));
    auto* Untouched=Cast<USteppeCitySave>(UGameplayStatics::LoadGameFromSlot(Old,0));
    Require(Untouched && Untouched->Revision==3 && Untouched->Stockpile==Legacy->Stockpile &&
        Untouched->Progress.FindRef(HQ).Remaining==12.75,TEXT("V3 source remains unchanged"));
    CitySlot.Reset();

#if WITH_EDITOR || UE_BUILD_DEVELOPMENT
    ResetCity();
    Require(!TestLevel(HQ,21) && !TestDeveloped() && !TestModifier(true) && Power()==500+StarterTowerPower,
        TEXT("normal profile rejects level, city and modifier test tools"));
    Require(!UnlimitedSpeedups() && !TestAction(ESteppeTest::ToggleUnlimited),
        TEXT("normal profiles cannot enable unlimited speedups"));
    Require(!TestAction(ESteppeTest::Fill) && !TestAction(ESteppeTest::Maximum) &&
        Starter() && Stacks.IsEmpty(),TEXT("normal profile refuses developer grants"));
    CitySlot=Sandbox;
    ResetCity(true);
    Require(TestDeveloped() && Power()==26'550'000 && CheckCityStats() && TestLevel(HQ,20) &&
        Power()==26'550'000-Catalog[HQPlan].PowerAt(21)+Catalog[HQPlan].PowerAt(20),
        TEXT("test city populates every slot and level changes replace contributions"));
    ResetCity(true);
    if (!Require(SetPlot(Field,Pasture) && TestAction(ESteppeTest::Finish,INDEX_NONE,JobAt(Field)) &&
        TestModifier(true) && Production(0)==375 && Value(TEXT("EffectiveProduction.Food"))==375 &&
        Value(TEXT("BuildSpeed"))==100 && Value(TEXT("BuildReduction"))==10 && BuildSeconds(HQPlan,2)==8 &&
        BuildCost(HQPlan,2)[0]==387 && Power()==550+StarterTowerPower && CheckCityStats(),
        TEXT("temporary effects change production, price and reciprocal speed while preserving power"))) return;
    const int64 StartFood=Stock(0);
    Time+=600;
    LoadLayout();
    Require(Stock(0)==StartFood+56 && Remainders[0]==900 && Production(0)==300 &&
        BuildSeconds(HQPlan,2)==15 && TestModifier(true) && TestModifier(false) && Production(0)==300,
        TEXT("offline boost expiry splits income at 300s and removing a fresh boost restores the base rate"));
    PublishModifiers(TEXT("CheckFlat"),{{EAttribute::ResearchProduction,{TEXT("A"),TEXT("A"),20,25,0},0}});
    PublishModifiers(TEXT("CheckPercent"),{{EAttribute::CommanderProduction,{TEXT("B"),TEXT("B"),0,25,0},0}});
    Require(Production(0)==480 && Value(TEXT("ProductionBonus.Food"))==50 &&
        Value(TEXT("ResearchProduction.Food"))==25 && !Value(TEXT("ProductionBonus.Wood")) && Power()==550+StarterTowerPower,
        TEXT("flat sources stack before additive percentages and stay scoped to one resource"));
    ResetCity(true);
    Require(UnlimitedSpeedups(),TEXT("fresh sandbox enables unlimited speedups by default"));
    auto AllFull=[&]() {
        for (int32 I=0; I<ItemCount; ++I) if (Owned(I)!=StackMax) return false;
        return true;
    };
    if (!Require(Starter() && AllFull() && TestAction(ESteppeTest::Fill) && AllFull() &&
        StartUpgrade(HQ) && TestAction(ESteppeTest::Finish,INDEX_NONE,JobAt(HQ)) &&
        Owned(Pack)==StackMax && Pending(Pack)==1 && Pending(Five)==2,
        TEXT("test profile starts full, fill replaces counts and overflowing rewards queue"))) return;
    LoadLayout();
    Require(Pending(Pack)==1 && Use(Pack,2) && Owned(Pack)==StackMax-1 && !Pending(Pack),
        TEXT("queued reward survives reload and fills freed space exactly once"));
    LoadLayout();
    Require(Owned(Pack)==StackMax-1 && TestAction(ESteppeTest::Refill,Pack) && AllFull(),
        TEXT("no auto-refill on reload and selected refill works"));
    Require(TestAction(ESteppeTest::Billion) && Stock(0)==1'000'000'000 &&
        TestAction(ESteppeTest::Maximum) && Stock(0)==WalletMaxEach && !MaxUse(Pack) &&
        TestAction(ESteppeTest::Empty) && !Stock(0) && TestAction(ESteppeTest::Clear) && !Owned(Pack) &&
        TestAction(ESteppeTest::Reset) && AllFull() && Starter() && PendingStacks.IsEmpty(),
        TEXT("developer wallet presets, clear and reset operate on isolated city"));
    Require(StartUpgrade(HQ) && TestAction(ESteppeTest::Advance,INDEX_NONE,{},Catalog[HQPlan].Duration(2)) && HQLevel()==2,
        TEXT("developer clock advances the actual upgrade"));
    auto Finish=[&](int32 Plot) { return TestAction(ESteppeTest::Finish,INDEX_NONE,JobAt(Plot)); };
    if (!Require(LevelAt(Tower)==1 && StartUpgrade(Tower) && Finish(Tower),
        TEXT("complete watchtower 2 in sandbox"))) return;
    Require(UnlimitedSpeedups() && Use(Large,1) && Owned(Large)==StackMax-1 && StartUpgrade(HQ) &&
        TestAction(ESteppeTest::Advance,INDEX_NONE,{},1),
        TEXT("unlimited speedups still consume resource packs"));
    Job=JobAt(HQ);
    Require(MaxUse(Minute,Job)==2 && !Use(Minute,3,Job,true) && Use(Minute,1,Job) &&
        RemainingAt(HQ)==Shortened-1 && Owned(Minute)==StackMax,
        TEXT("unlimited partial reduction retains the stack and respects the job ceiling"));
    Require(TestAction(ESteppeTest::ToggleUnlimited) && !UnlimitedSpeedups(),
        TEXT("sandbox can switch back to finite speedups"));
    LoadLayout();
    Require(!UnlimitedSpeedups() && Use(Minute,1,Job) && Owned(Minute)==StackMax-1 && HQLevel()==3,
        TEXT("finite mode survives reload and deducts one speedup for an immediate finish"));
    if (!Require(StartUpgrade(Tower) && Finish(Tower) && !StartUpgrade(HQ) &&
        SetPlot(Other,Warehouse) && Finish(Other) && StartUpgrade(Other) && Finish(Other) &&
        !StartUpgrade(HQ) && StartUpgrade(Other) && Finish(Other),
        TEXT("HQ 4 needs warehouse 3 as well as watchtower 3"))) return;
    Require(TestAction(ESteppeTest::Clear) && StartUpgrade(HQ) && !MaxUse(Minute,JobAt(HQ)) &&
        TestAction(ESteppeTest::ToggleUnlimited),TEXT("finite mode cannot use an empty stack"));
    Job=JobAt(HQ);
    LoadLayout();
    const int64 Minutes=1+(Catalog[HQPlan].Duration(4)-1)/Items[Minute].Seconds;
    Require(UnlimitedSpeedups() && !Owned(Minute) && MaxUse(Minute,Job)==Minutes &&
        Use(Minute,1,Job) && RemainingAt(HQ)==Catalog[HQPlan].Duration(4)-Items[Minute].Seconds &&
        Use(Minute,Minutes-1,Job,true) &&
        !Owned(Minute) && HQLevel()==4 && !MaxUse(Minute,Job) && !Use(Minute,1,Job,true),
        TEXT("unlimited mode survives reload, works on empty stacks and stops at completion"));
    ResetCity();
    LoadLayout();
    Require(bReadOnlySave && !Owned(Pack),TEXT("normal loader rejects a test save even in its own slot"));
    CitySlot=Normal;
    ResetCity();
    LoadLayout();
    Require(!bSaveFailed && !UnlimitedSpeedups() && HQLevel()==3 && Owned(Pack)==1 && Stock(0)<10000,
        TEXT("developer actions did not change the normal save"));
#endif
}
#endif
