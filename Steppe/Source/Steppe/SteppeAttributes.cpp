#include "SteppeAttributes.h"
#include "SteppeGame.h"

namespace
{
// Divide before multiplying so large integer balances keep every digit.
int64 ApplyPercent(int64 Units,int64 Percent)
{
    return Units/100*Percent+(Units%100*Percent+50)/100;
}
}

void ASteppeController::RefreshPower() const
{
    using namespace SteppeCity;
    if (Stats.PowerSerial==Serial) return;
    Stats.PowerSerial=Serial;
    Stats.Pending=0;
    Stats.Rows.Reset();
    int64 Built=0;
    // Exactly one iteration per logical plot. Actor/mesh counts and historical
    // upgrades have no bearing on permanent power.
    for (const auto& Pair:Progress)
    {
        const int32 Plan=Layout[Pair.Key],Level=Pair.Value.Level;
        const auto& Rule=Catalog[Plan];
        const int64 Current=Rule.PowerAt(Level);
        const int64 Gain=Level<Rule.MaxLevel ? Rule.PowerAt(Level+1)-Current : 0;
        Built+=Current;
        if (Pair.Value.SecondsLeft) Stats.Pending+=Gain;
        auto* Row=Stats.Rows.FindByPredicate([=](const FPowerRow& R){ return R.Plan==Plan && R.Level==Level; });
        if (!Row) Stats.Rows.Add({Plan,Level,1,Current,Gain});
        else
        {
            ++Row->Instances;
            Row->Total+=Current;
        }
    }
    Stats.Rows.Sort([](const FPowerRow& A,const FPowerRow& B) {
        return A.Plan!=B.Plan ? A.Plan<B.Plan : A.Level>B.Level;
    });
    Stats.Categories[int32(EPower::Building)]=Built;
    Stats.Total=0;
    for (int64 Category:Stats.Categories) Stats.Total+=Category;
}

void ASteppeController::PublishPower(SteppeCity::EPower Category,int64 Total)
{
    using namespace SteppeCity;
    if (Category<=EPower::Building || Category>=EPower::Count || Total<0 ||
        Total>MAX_int64/int32(EPower::Count)) return;
    Stats.Categories[int32(Category)]=Total;
    Stats.PowerSerial=Stats.AttributeSerial=-1;
}

int64 ASteppeController::Power() const
{
    RefreshPower();
    return Stats.Total;
}

int64 ASteppeController::Power(SteppeCity::EPower Category) const
{
    RefreshPower();
    return Category<SteppeCity::EPower::Count ? Stats.Categories[int32(Category)] : 0;
}

int64 ASteppeController::PendingPower() const
{
    RefreshPower();
    return Stats.Pending;
}

const TArray<SteppeCity::FPowerRow>& ASteppeController::PowerRows() const
{
    RefreshPower();
    return Stats.Rows;
}

void ASteppeController::PublishModifiers(FName Source,TArray<SteppeCity::FAttributeEffect> Effects)
{
    Settle(); // Credit at the old rate up to this event.
    if (Effects.IsEmpty()) ModifierSources.Remove(Source);
    else ModifierSources.Add(Source,MoveTemp(Effects));
    ++Serial;
    bEconomyDirty=true;
}

int64 ASteppeController::Modified(SteppeCity::EAttribute Key,int64 Base,int32 Resource,
    TArray<SteppeCity::FModifier>* Breakdown) const
{
    using namespace SteppeCity;
    int64 Flat=0,Percent=0;
    if (Key==EAttribute::TotalPower) return Base;
    const bool Output=Key==EAttribute::EffectiveProduction;
    for (const auto& Source:ModifierSources)
    {
        for (const auto& Effect:Source.Value)
        {
            if (Effect.Resource!=INDEX_NONE && Effect.Resource!=Resource) continue;
            const auto& Mod=Effect.Modifier;
            if (Mod.Expires && LastSettled>=Mod.Expires) continue;
            const bool ProductionEffect=Effect.Key==EAttribute::ResourceBonus ||
                Effect.Key==EAttribute::ResearchProduction || Effect.Key==EAttribute::CommanderProduction ||
                Effect.Key==EAttribute::TerritoryProduction || Effect.Key==EAttribute::TemporaryProduction;
            const bool ProductionSummary=Key==EAttribute::ProductionBonus || Key==EAttribute::ResourceBonus;
            if (Effect.Key!=Key && !(ProductionEffect && (Output || ProductionSummary))) continue;
            if (Output || !ProductionEffect) Flat+=Mod.Flat;
            Percent+=Mod.Percent;
            if (Breakdown) Breakdown->Add(Mod);
        }
    }
    // Percentage attributes store percentage points. Quantities apply flat
    // sources first and the sum of all percentage sources once.
    const auto Format=AttributeDefinitions[int32(Key)].Format;
    if (Format==EAttributeFormat::Percent) return Base+Flat+Percent;
    return ApplyPercent(FMath::Max<int64>(0,Base+Flat),FMath::Max<int64>(0,100+Percent));
}

int64 ASteppeController::Production(int32 Resource) const
{
    return Modified(SteppeCity::EAttribute::EffectiveProduction,BaseProduction(Resource),Resource);
}

int64 ASteppeController::DurationAt(int32 Plot) const
{
    const auto* Build=Progress.Find(Plot);
    return Build ? FMath::Max(Build->Duration,Build->SecondsLeft) : 0;
}

int64 ASteppeController::BuildSeconds(int32 Plan,int32 Level) const
{
    using namespace SteppeCity;
    if (!IsSettlement(Plan)) return 0;
    const int64 Base=Catalog[Plan].Duration(Level);
    const int64 Speed=FMath::Max<int64>(1,100+Modified(EAttribute::BuildSpeed,0));
    return Base ? 1+(Base*100-1)/Speed : 0;
}

SteppeCity::FCost ASteppeController::BuildCost(int32 Plan,int32 Level) const
{
    using namespace SteppeCity;
    if (!IsSettlement(Plan)) return {};
    FCost Price=Catalog[Plan].Cost(Level);
    const int64 Discount=FMath::Clamp<int64>(Modified(EAttribute::BuildReduction,0),0,100);
    for (auto& Unit:Price.Units) Unit=ApplyPercent(Unit,100-Discount);
    return Price;
}

const TArray<SteppeCity::FAttribute>& ASteppeController::Attributes() const
{
    using namespace SteppeCity;
    if (Stats.AttributeSerial==Serial && Stats.AttributeTime==LastSettled) return Stats.Attributes;
    RefreshPower();
    Stats.AttributeSerial=Serial;
    Stats.AttributeTime=LastSettled;
    auto& Result=Stats.Attributes;
    Result.Reset();
    int32 Completed=0,Levels=0,Permitted=0,PotentialLevels=0;
    for (const auto& Pair:Progress)
    {
        Completed+=Pair.Value.Level>0;
        Levels+=Pair.Value.Level;
    }
    const int32 HQ=HQLevel();
    for (int32 Plan=0; Plan<Count; ++Plan)
    {
        if (!IsSettlement(Plan)) continue;
        const auto& Rule=Catalog[Plan];
        if (Rule.HQFor(1)<=HQ) Permitted+=InstanceLimit(Plan);
        PotentialLevels+=Rule.Limit*Rule.MaxLevel;
    }
    const int32 Warehouse=int32(EBuilding::Warehouse);
    const int64 Protection=Catalog[Warehouse].ProtectionAt(HighestLevel(Warehouse));
    int64 Packs[ResourceCount]{};
    for (int32 Item=0; Item<ItemCount; ++Item)
    {
        const auto& Def=Items[Item];
        if (Def.Resource!=EResource::None) Packs[int32(Def.Resource)]+=Owned(Item)*Def.Amount;
    }
    for (const auto& Def:AttributeDefinitions)
    {
        const bool Economic=Def.Group==EAttributeGroup::Economic;
        for (int32 R=Economic ? 0 : INDEX_NONE; R<(Economic ? ResourceCount : 0); ++R)
        {
            const FName Id=Economic ? FName(*FString::Printf(TEXT("%s.%s"),Def.Id,Resources[R].Name)) : FName(Def.Id);
            auto& Attr=Result.AddDefaulted_GetRef();
            Attr.Id=Id;
            Attr.Name=Def.Name;
            Attr.Mongolian=Def.Mongolian;
            Attr.Group=Def.Group;
            Attr.Format=Def.Format;
            Attr.Resource=R;
            Attr.Available=true;
            switch (Def.Key)
            {
            case EAttribute::HQLevel: Attr.Base=HQ; break;
            case EAttribute::TotalPower: Attr.Base=Stats.Total; break;
            case EAttribute::Completed: Attr.Base=Completed; break;
            case EAttribute::Permitted: Attr.Base=Permitted; break;
            case EAttribute::UpgradeQueues:
            case EAttribute::MaxUpgradeQueues: Attr.Base=1; break; // New placements have independent timers.
            case EAttribute::ActiveJobs: Attr.Base=ActivePlots().Num(); break;
            case EAttribute::Development: Attr.Base=FMath::Min(100,Levels*100/PotentialLevels); break;
            case EAttribute::Available: Attr.Base=Stock(R); break;
            case EAttribute::Hourly:
            case EAttribute::BaseProduction:
            case EAttribute::EffectiveProduction: Attr.Base=BaseProduction(R); break;
            case EAttribute::Daily: Attr.Base=BaseProduction(R)*24; break;
            case EAttribute::Protected: Attr.Base=FMath::Min(Stock(R),Protection); break;
            case EAttribute::Vulnerable: Attr.Base=FMath::Max<int64>(0,Stock(R)-Protection); break;
            case EAttribute::Backpack: Attr.Base=Packs[R]; break;
            case EAttribute::Potential: Attr.Base=Stock(R)+Packs[R]; break;
            case EAttribute::BuildSpeed:
            case EAttribute::BuildReduction:
            case EAttribute::ResourceBonus:
            case EAttribute::ProductionBonus:
            case EAttribute::TemporaryProduction: break;
            default: Attr.Available=false; break;
            }
            if (Def.Key==EAttribute::Daily || Def.Key==EAttribute::Hourly)
            {
                const int64 Period=Def.Key==EAttribute::Daily ? 24 : 1;
                // Round only once, to the actual hourly rate credited by the economy.
                Attr.Value=Modified(EAttribute::EffectiveProduction,Attr.Base/Period,R,&Attr.Modifiers)*Period;
                for (auto& Mod:Attr.Modifiers) Mod.Flat*=Period;
            }
            else Attr.Value=Modified(Def.Key,Attr.Base,R,&Attr.Modifiers);
            if (!Attr.Modifiers.IsEmpty()) Attr.Available=true;
            if (Def.Key==EAttribute::TotalPower)
            {
                for (int32 I=0; I<int32(EPower::Count); ++I)
                {
                    const auto& Cat=PowerCategories[I];
                    const int64 Total=Stats.Categories[I];
                    Result.Add({FName(*FString::Printf(TEXT("Power.%s"),Cat.Id)),Cat.Name,Cat.Mongolian,
                        EAttributeGroup::General,EAttributeFormat::Number,INDEX_NONE,
                        I==int32(EPower::Building) || Total>0,Total,Total,{}});
                }
            }
        }
    }
    return Result;
}
