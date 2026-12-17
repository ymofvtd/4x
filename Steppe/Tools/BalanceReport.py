"""Verify the V2 economy against the active V1 revision and replay one passive city."""
from collections import Counter
from copy import deepcopy
import json
import re
import subprocess

from GenerateBalance import CATALOG, LEVELS, PROJECT, RESOURCES, SOURCE, balance, generate, require, unique

BASELINE = "d248dd0"
DOCS = PROJECT.parent / "docs"


def duration(seconds):
    days, rest = divmod(seconds, 86400)
    hours, rest = divmod(rest, 3600)
    minutes, seconds = divmod(rest, 60)
    return f"{days:,}d {hours:02}:{minutes:02}:{seconds:02}"


def totals(plans):
    result = Counter()
    for b in plans:
        n = b["maxInstances"]
        for row in b["levels"]:
            for r in RESOURCES:
                result[r] += row["cost"][r] * n
            result["seconds"] += row["seconds"] * n
        result["power"] += b["levels"][-1].get("power", 0) * n
        result["count"] += n
    result["price"] = sum(result[r] for r in RESOURCES)
    return result


def compare(data, old):
    baseline = deepcopy(old)
    require(old["version"] == 1 and data["version"] == 2, "expected V1 and V2")
    restored = {k: deepcopy(data[k]) for k in old}
    restored["version"] = old["version"]
    changes = Counter()
    for b, before in zip(restored["buildings"], baseline["buildings"], strict=True):
        b.pop("powerTarget")
        for row, original in zip(b["levels"], before["levels"], strict=True):
            row.pop("power")
            key = b["id"]
            if key not in ("stone_quarry", "iron_mine", "gold_mine"):
                continue
            for r, amount in row["cost"].items():
                previous = original["cost"][r]
                require(amount >= previous and bool(amount) == bool(previous), f"resource regression in {key}")
            require(row["seconds"] >= original["seconds"], f"timer regression in {key}")
            for field in ("cost", "seconds"):
                changes[field] += row[field] != original[field]
                row[field] = original[field]
    require(restored == baseline, "an unrelated V1 field changed")
    recalculated = deepcopy(data)
    balance(recalculated, update=True)
    require(data == recalculated, "balance update is not idempotent")
    return changes


def replay(data, catalog):
    """Match the order in EconomyChecks. Carry every 1/3600 unit and pay before construction."""
    plans = {b["id"]: b for b in data["buildings"]}
    hq, *others = re.findall(r"^BUILDING\(\w+,\s*\w+,\s*Settlement,.*?Balance::(\w+)\)", catalog, re.M)
    wallet = {r: data["starterWallet"][r]*3600 for r in RESOURCES}
    cap = data["walletMaxEach"] * 3600
    rates = Counter()
    waits = Counter()
    copies = {name: [] for name in plans}
    copies[hq] = [1]
    jobs = 0
    timers = 0
    steps = []

    def advance(seconds):
        for r in RESOURCES:
            wallet[r] = min(cap, wallet[r] + rates[r]*seconds)

    def order(name, index):
        nonlocal jobs, timers
        b = plans[name]
        current = copies[name][index]
        row = b["levels"][current]
        require(row["hqRequired"] <= copies[hq][0], f"HQ gate at {name} {current+1}")
        for need in row.get("requiredBuildings", []):
            if max(copies[need["id"]], default=0) < need["level"]:
                return False
        wait = 0
        limiting = None
        for r in RESOURCES:
            missing = row["cost"][r] - wallet[r]//3600
            if missing <= 0:
                continue
            require(rates[r], f"{name} {current+1} blocked by {r}")
            seconds = (missing*3600 + rates[r]-1)//rates[r]
            if seconds > wait:
                wait, limiting = seconds, r
        if wait:
            waits[limiting] += wait
            advance(wait)
        for r in RESOURCES:
            wallet[r] -= 3600 * row["cost"][r]
            require(wallet[r] >= 0, "negative balance")
        advance(row["seconds"])
        timers += row["seconds"]
        if b["produces"]:
            rates[b["produces"]] += row["hourly"] - (b["levels"][current-1]["hourly"] if current else 0)
        copies[name][index] += 1
        jobs += 1
        return True

    for level in range(1, LEVELS + 1):
        if level > 1:
            require(order(hq, 0), f"HQ level {level} blocked")
        slots = max(n for k, n in data["producerSlotsByHQ"].items() if int(k) <= level)
        for name in others:
            b = plans[name]
            if b["levels"][0]["hqRequired"] > level:
                continue
            while len(copies[name]) < (slots if b["produces"] else 1):
                copies[name].append(0)
                require(order(name, -1), f"placement blocked at {name}")
        while True:
            previous = jobs
            deferred = False
            for name in others:
                for index in range(len(copies[name])):
                    while copies[name][index] < level:
                        if not order(name, index):
                            deferred = True
                            break
            if not deferred:
                break
            require(previous < jobs, f"dependency cycle at HQ {level}")
        steps.append((level, jobs, timers, sum(waits.values())))
    require(jobs == 902 and timers == totals(plans.values())["seconds"], "incomplete replay")
    return steps, rates, waits


def power_table(plans, total):
    yield "# Building power by completed level"
    yield ""
    yield (f"At level 21 the {total['count']} permitted buildings contribute **{total['power']:,} power**. "
           "Each row shows one building. Four Gold Mines contribute 2,000,000 together. "
           "The four Watchtower meshes share one 1,000,000 contribution.")
    yield ""
    yield ("The [balance file](../Steppe.json) stores each total explicitly. The generator adds the starting value "
           "to the difference between the target and the starting value multiplied by the curve. "
           "It rounds to the nearest integer, rounding exact halves up. "
           "Subtract the current cell from the next one to get the upgrade gain.")
    for first in (1, 8, 15):
        levels = range(first, first+7)
        yield ""
        yield f"## Levels {first}–{first+6}"
        yield ""
        yield "| Building | " + " | ".join(f"L{i}" for i in levels) + " |"
        yield "| --- |" + " ---: |" * 7
        for b in plans:
            yield "| " + b["name"] + " | " + " | ".join(f"{b['levels'][i-1]['power']:,}" for i in levels) + " |"


def economy(data, old, changes, catalog):
    plans = data["buildings"]
    total, prior = totals(plans), totals(old["buildings"])
    steps, rates, waits = replay(data, catalog)
    before, _, _ = replay(old, catalog)
    wait = sum(waits.values())
    delta = total["price"]-prior["price"]
    yield "# City economy impact"
    yield ""
    yield (f"Maximizing all **{total['count']} buildings** costs **{total['price']:,} resources** "
           f"and takes **{duration(total['seconds'])}** of sequential construction. "
           f"The resulting [building power](BuildingPower.md) is **{total['power']:,}**.")
    yield ""
    yield (f"Compared with the V1 data at Git revision `{BASELINE}`, "
           f"[V2](../Steppe.json) adds {delta:,} resources ({delta/prior['price']:.2%}) and "
           f"{duration(total['seconds']-prior['seconds'])} of building time. "
           f"The comparison found {changes['cost']} changed prices and {changes['seconds']} changed durations, "
           "all on Stone Quarry, Iron Mine and Gold Mine. Every other original field except the version is unchanged.")
    yield ""
    yield "## Production buildings"
    yield ""
    yield ("For each level, the reference is the higher of HQ and Academy for each measure independently. "
           "Prices and times round up to whole units at the floor. The largest fractional remainders receive any "
           "units left after proportional scaling. Previously zero components stay zero and higher prices or times survive.")
    yield ""
    yield "| Building | Cost floor | Time floor | L21 resources | L21 time | L21 production per hour |"
    yield "| --- | ---: | ---: | ---: | ---: | ---: |"
    for b in plans:
        if b["produces"]:
            rule = data["minimumRatios"][b["id"]]
            row = b["levels"][-1]
            yield (f"| {b['name']} | {rule['costPercent']}% | {rule['timePercent']}% | "
                   f"{sum(row['cost'].values()):,} | {duration(row['seconds'])} | {row['hourly']:,} |")
    yield ""
    yield "## Passive income and bottlenecks"
    yield ""
    yield ("The fixed-rate estimate divides each full cost by four completed level 21 producers. "
           "Resources accumulate together. The slowest resource sets the lower bound with these rates and no opening stock.")
    yield ""
    yield "| Resource | V1 units | V2 units | Increase | Maximum per hour | Days at maximum | Replay waiting time |"
    yield "| --- | ---: | ---: | ---: | ---: | ---: | ---: |"
    for r in RESOURCES:
        yield (f"| {r.title()} | {prior[r]:,} | {total[r]:,} | {total[r]-prior[r]:,} | {rates[r]:,} | "
               f"{total[r]/rates[r]/24:,.1f} | {duration(waits[r])} |")
    slow = max(RESOURCES, key=lambda r: total[r]/rates[r])
    yield ""
    yield (f"**{slow.title()}** takes longest at full output. A separate replay starts with the free HQ, "
           "10,000 of each resource and no producers. It fills each unlocked slot, then advances all available "
           "buildings to that HQ level in catalog order, deferring unmet prerequisites. Each producer keeps "
           "its previous rate during construction. Jobs run one at a time, without gathering, packs, speedups or buffs.")
    yield ""
    yield (f"All 902 paid jobs were affordable after waiting **{duration(wait)}** for passive income. "
           f"Construction plus waiting took **{duration(total['seconds']+wait)}** "
           f"({total['seconds']+wait:,} seconds), up from {duration(sum(before[-1][2:]))}. "
           f"The final two tiers account for {(total['seconds']-steps[-3][2])/total['seconds']:.1%} of construction. "
           "The long build timers remain in force. Parallel new placements and player choices can change elapsed time.")
    yield ""
    yield "| HQ tier completed | Paid jobs | Cumulative construction | Cumulative waiting |"
    yield "| ---: | ---: | ---: | ---: |"
    for level, jobs, seconds, waited in steps:
        if level in (1, 5, 10, 15, 19, 20, 21):
            yield f"| {level} | {jobs} | {duration(seconds)} | {duration(waited)} |"
    yield ""
    yield "## Cost through level 21"
    yield ""
    yield ("Resource columns, time and power apply to **one instance**. The last column includes every permitted "
           "copy. The free starting HQ is included. Times use days and hours, minutes and seconds.")
    yield ""
    yield "| Building | Copies | Food | Wood | Stone | Iron | Gold | One total | Time | Power | All copies |"
    yield "| --- |" + " ---: |"*10
    for b in plans:
        t = totals([dict(b, maxInstances=1)])
        values = " | ".join(f"{t[k]:,}" for k in (*RESOURCES, "price"))
        yield (f"| {b['name']} | {b['maxInstances']} | {values} | {duration(t['seconds'])} | "
               f"{t['power']:,} | {t['price']*b['maxInstances']:,} |")
    yield ""
    yield "## Runtime rules and migration"
    yield ""
    yield ("[SteppeAttributes.cpp](../Steppe/Source/Steppe/SteppeAttributes.cpp) reads completed levels from "
           "logical plots. An unfinished placement has level zero. An upgrade keeps its prior output and power. "
           "Pending power is the sum of target minus current power across active jobs. Each row in the HUD groups "
           "one design and one completed level, with a per-instance next gain. Additional systems can publish "
           "replacement category totals through `PublishPower`. They must restore their own state on load.")
    yield ""
    yield ("The overview counts buildings allowed at the current HQ, including producer slots. Development is "
           "the fraction of all 903 possible levels completed, expressed as a whole percent. New placements "
           "each have their own timer. Only upgrades share a single queue. Warehouse protection is the smaller "
           "of available stock and the configured per-resource protection. It does not cap production. "
           "Potential resources include owned packs and exclude pending overflow rewards.")
    yield ""
    yield ("Each modifier source replaces its contribution through `PublishModifiers`. Flat changes apply first, "
           "then additive percentages, with one rounding step for hourly income. Construction divides duration "
           "by one plus the total speed bonus and rounds up to whole seconds. Prices round per resource. "
           "Active effects expire at a UTC boundary, including during offline settlement. The sandbox boost "
           "lasts five minutes and grants +25% production, +100% build speed and a 10% construction discount. "
           "No live research, commander or territory bonus is assumed. Unimplemented metrics remain unavailable.")
    yield ""
    yield ("[SteppeCitySave.cpp](../Steppe/Source/Steppe/SteppeCitySave.cpp) upgrades the snapshot revision to 5 "
           "inside the existing V4 slot names. Active jobs keep their ID, remaining time and last settlement time. "
           "New jobs record their paid resource amounts and duration. Older jobs lack receipts, so deliveries "
           "use the target row and the progress bar uses the larger of the current duration and remaining time. "
           "These fallbacks affect presentation only. Power is recomputed after load, without a grant or notification.")
    yield ""
    yield "## Reproducing the report"
    yield ""
    yield ("Run `python Steppe/Tools/BalanceReport.py` in a Git checkout containing the V1 revision to validate "
           "the comparison and regenerate both tables. Use `python Steppe/Tools/GenerateBalance.py` to validate "
           "the current data without reading history. The optional `--update` flag applies the configured floors "
           "and regenerates all power entries in place.")


if __name__ == "__main__":
    data = json.loads(SOURCE.read_text(encoding="utf-8-sig"), object_pairs_hook=unique)
    catalog = CATALOG.read_text(encoding="utf-8")
    list(generate(data, catalog))
    old = json.loads(subprocess.check_output(["git", "show", BASELINE + ":Steppe.json"], cwd=PROJECT.parent))
    changes = compare(data, old)
    tables = {"BuildingPower.md": power_table(data["buildings"], totals(data["buildings"])),
              "EconomyImpact.md": economy(data, old, changes, catalog)}
    for name, table in tables.items():
        (DOCS / name).write_text("\n".join(table)+"\n", encoding="utf-8", newline="\n")
    print("Compared all V1 fields and replayed each of the 902 paid jobs in both versions.")
