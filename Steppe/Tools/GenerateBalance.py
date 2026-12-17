"""Validate Steppe.json and emit the native tables for Unreal's generated include directory.

Run without arguments to validate only. Use --update to apply floors and regenerate powers.
The editor and game targets call this via Steppe.Build.cs.
"""
import json
import re
import sys
from graphlib import TopologicalSorter
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
SOURCE = PROJECT.parent / "Steppe.json"
CATALOG = PROJECT / "Source/Steppe/Buildings.inl"
RESOURCES = ("food", "wood", "stone", "iron", "gold")
MAX_INT64 = 2**63 - 1
LEVELS = 21


def require(condition, message):
    if not condition:
        raise ValueError(message)


def number(value, label, minimum=0, maximum=MAX_INT64):
    require(type(value) is int and minimum <= value <= maximum,
            f"{label} must be an integer in [{minimum}, {maximum}], got {value!r}")
    return value


def unique(pairs):
    result = {}
    for key, value in pairs:
        require(key not in result, f"duplicate definition for {key!r}")
        result[key] = value
    return result


def cost(data, cap):
    require(set(data) == set(RESOURCES), f"expected five resource values, got {data!r}")
    values = [number(data[r], r, 0, cap) for r in RESOURCES]
    return "{{" + ", ".join(map(str, values)) + "}}"


def balance(data, update=False):
    """Use integer arithmetic for both nearest-unit power and hard minimum prices."""
    curve = data["powerCurveBasisPoints"]
    require(len(curve) == LEVELS and curve[0] == 0 and curve[-1] == 10000, "invalid power curve endpoints")
    for i, n in enumerate(curve):
        number(n, f"power curve [{i}]", curve[i-1]+1 if i else 0, 10000)
    plans = unique((b["id"], b) for b in data["buildings"])
    refs = ("main_headquarters", "academy")
    floors = data["minimumRatios"]
    require("default" in floors and not (floors.keys() - {"default"} - plans.keys()), "unknown floor id")
    levels = {name: unique((number(r["level"], name, 1, LEVELS), r) for r in b["levels"])
              for name, b in plans.items()}
    producers = {b["produces"]: levels[name][1]["hqRequired"] for name, b in plans.items() if b["produces"]}
    for name, b in plans.items():
        target = b["powerTarget"]
        start = number(target["start"], name, 1)
        maximum = number(target["maximum"], name, start + LEVELS - 1)
        ratio = floors.get(name, floors["default"])
        prices = number(ratio["costPercent"], name, 40, 100)
        times = number(ratio["timePercent"], name, 40, 100)
        previous = 0
        for i, pct in enumerate(curve, 1):
            row = levels[name][i]
            label = f"{name} {i}"
            expected = start + ((maximum - start) * pct + 5000) // 10000
            if update:
                row["power"] = expected
            require(number(row["power"], label, previous+1) == expected, f"{label} power must equal {expected}")
            previous = expected
            costs = row["cost"]
            for key, amount in costs.items():
                require(not amount or row["hqRequired"] >= producers[key],
                        f"{label} requires {key} before its producer unlocks")
            if name in refs:
                continue
            price = (max(sum(levels[n][i]["cost"].values()) for n in refs) * prices + 99) // 100
            seconds = (max(levels[n][i]["seconds"] for n in refs) * times + 99) // 100
            if update:
                total = sum(costs.values())
                if total < price:
                    require(total > 0, f"{label} has no resource distribution")
                    # Largest remainder preserves zero-price components and the exact new total.
                    shares = {r: divmod(costs[r] * price, total) for r in RESOURCES}
                    left = price - sum(q for q, _ in shares.values())
                    extra = sorted(RESOURCES, key=lambda r: -shares[r][1])[:left]
                    costs.update({r: q + (r in extra) for r, (q, _) in shares.items()})
                row["seconds"] = max(row["seconds"], seconds)
            require(sum(costs.values()) >= price and row["seconds"] >= seconds, f"{label} below minimum")
    for i in range(1, LEVELS+1):
        require(levels[refs[0]][i]["power"] > levels[refs[1]][i]["power"] >
                max(rows[i]["power"] for key, rows in levels.items() if key not in refs),
                f"HQ and Academy must lead at level {i}")
    require(sum(b["powerTarget"]["maximum"] * b["maxInstances"] for b in plans.values()) <= MAX_INT64,
            "total power overflows")


def settings(data):
    workers = data["deliveryWorkers"]
    yield f'inline constexpr int32 WorkerBudget={number(workers["budget"], "budget", 0, 1000)};'
    yield "inline constexpr FWorkerThreshold WorkerThresholds[]={"
    previous = 0
    for row in workers["thresholds"]:
        previous = number(row["minimum"], "worker minimum", previous+1)
        count = number(row["workers"], "worker count", 1, 1000)
        yield f"    {{{previous}, {count}}},"
    require(previous and workers["thresholds"][0]["minimum"] == 1, "worker thresholds must start at 1")
    yield "};"
    actions = ("Build", "Obtain", "Speed", "Research", "Collect", "Info", "Cancel", "Disabled")
    require(set(actions) == data["actionColors"].keys(), "incomplete action palette")
    yield "enum class EActionColor : uint8 {" + ", ".join(actions) + "};"
    yield "inline constexpr uint32 ActionColors[]={"
    for key in actions:
        color = data["actionColors"][key]
        require(re.fullmatch("#[0-9A-Fa-f]{6}", color), f"expected #RRGGBB for {key}")
        yield f"    0x{color[1:]},"
    yield "};"
    def quoted(s):
        require(s and not any(c in s for c in '\\"\n\r'), f"invalid label {s!r}")
        return f'TEXT("{s}")'

    def names(row):
        return ", ".join(quoted(row[k]) for k in ("id", "name", "mongolian"))

    categories = unique((row["id"], row) for row in data["powerCategories"])
    require(list(categories) == ["Building", "Technology", "Troop", "Commander", "Equipment"],
            "invalid power categories")
    yield "enum class EPower : uint8 {" + ", ".join(categories) + ", Count};"
    yield "inline constexpr FPowerCategory PowerCategories[]={"
    for row in categories.values():
        yield "    {" + names(row) + "},"
    yield "};"
    attrs = unique((row["id"], (group, row)) for group, rows in data["attributes"].items() for row in rows)
    for troop in data["troopTypes"]:
        for stat in data["troopAttributes"]:
            row = {k: troop[k] + ("_" if k == "id" else " · ") + stat[k]
                   for k in ("id", "name", "mongolian")}
            row["format"] = stat["format"]
            require(row["id"] not in attrs, "duplicate troop attribute")
            attrs[row["id"]] = ("Military", row)
    require(all(re.fullmatch("[A-Za-z][A-Za-z0-9_]*", key) for key in attrs) and len(attrs) < 255,
            "invalid attribute IDs")
    yield "enum class EAttribute : uint8 {" + ", ".join(attrs) + "};"
    yield "inline constexpr FAttributeDefinition AttributeDefinitions[]={"
    for key, (group, row) in attrs.items():
        require(group in ("General", "Economic", "Development", "Military", "Other") and
                row["format"] in ("Number", "Percent", "Hour", "Day"), f"invalid format for {key}")
        yield (f'    {{{names(row)}, EAttributeGroup::{group}, EAttributeFormat::{row["format"]}, '
               f'EAttribute::{key}}},')
    yield "};"


def buildings(data, catalog, cap, slots):
    # Bind by explicit id, never by array position, translated name or icon index.
    links = re.findall(r"^BUILDING\((\w+),\s*\w+,\s*Settlement,.*?Balance::(\w+)\)", catalog, re.M)
    mapping = unique(links)
    plans = unique((b["id"], b) for b in data)
    require(len(mapping) == len(plans) == 28 and set(mapping.values()) == set(plans),
            "expected a one-to-one mapping of 28 buildings in Buildings.inl and Steppe.json, "
            f"unmatched ids {set(mapping.values()) ^ set(plans)}")
    require(mapping["Headquarters"] == "main_headquarters" and mapping["Warehouse"] == "warehouse",
            "wrong headquarters or warehouse mapping")
    outputs = [b["produces"] for b in data if b["produces"] is not None]
    require(len(outputs) == len(RESOURCES) and set(outputs) == set(RESOURCES),
            "expected one producer type per resource")

    keys = {name: key for key, name in mapping.items()}
    progression = TopologicalSorter()
    yield "namespace Balance {"
    for name in mapping.values():
        plan = plans[name]
        output = plan["produces"]
        limit = number(plan["maxInstances"], name + ".maxInstances", 1)
        require(limit == (slots if output else 1), f"invalid instance limit for {name}")
        levels = unique((number(row["level"], name + ".level", 1, LEVELS), row)
                        for row in plan["levels"])
        require(len(levels) == LEVELS, f"missing levels for {name}")
        rows = []
        for level in range(1, LEVELS + 1):
            row = levels[level]
            label = f"{name} level {level}"
            starter = name == "main_headquarters" and level == 1
            hq = number(row["hqRequired"], label + ".hqRequired", 0 if starter else 1, LEVELS)
            seconds = number(row["seconds"], label + ".seconds", 0 if starter else 1, MAX_INT64 // 100)
            price = cost(row["cost"], cap)
            if starter:
                require(not (hq or seconds or any(row["cost"].values())), "HQ 1 must be free")
            elif name == "main_headquarters":
                require(hq < level, f"{label} would be impossible to reach")
            require(("hourly" in row) == bool(output) and ("protectedEach" in row) == (name == "warehouse"),
                    f"missing or unexpected effect at {label}")
            hourly = number(row["hourly"], label + ".hourly", 1) if output else 0
            protected = number(row.get("protectedEach", 0), label + ".protectedEach")
            needs = row.get("requiredBuildings", [])
            require(isinstance(needs, list) and not (starter and needs),
                    f"invalid requiredBuildings at {label}")
            required = unique((need["id"], number(need["level"], label + " prerequisite", 1, LEVELS))
                              for need in needs)
            unknown = required.keys() - keys.keys()
            require(not unknown, f"unknown prerequisite at {label}: {unknown}")
            target = (name, level)
            progression.add(target, *required.items())
            if level > 1:
                progression.add(target, (name, level - 1))
            if hq:
                progression.add(target, ("main_headquarters", hq))

            view = "{}"
            if required:
                view = f"{name}_required_{level}"
                entries = ", ".join(f"{{int32(EBuilding::{keys[building]}), {minimum}}}"
                                    for building, minimum in required.items())
                yield f"inline constexpr FBuildingRequirement {view}[]={{{entries}}};"
            rows.append(f'    {{{hq}, {seconds}, {price}, {hourly}, {protected}, {view}, {row["power"]}}},')
        yield f"inline constexpr FLevel {name}_levels[]={{"
        yield from rows
        yield "};"
        resource = output.capitalize() if output else "None"
        yield (f'inline constexpr FRules {name}{{TEXT("{name}"), {limit}, '
               f'UE_ARRAY_COUNT({name}_levels), EResource::{resource}, {name}_levels}};')
    # Reject cycles, including ones involving implicit prior levels and HQ unlocks.
    progression.prepare()
    yield "}"


def items(data, stack_max, cap):
    stacks = unique((i["id"], i) for i in data)
    groups = {r: [] for r in (*RESOURCES, None)}
    for key, item in stacks.items():
        if item["tab"] == "Resources":
            resource = item["resource"]
            require(resource in RESOURCES, f"unknown resource for {key}")
            amount = number(item["amount"], key, 1, min(cap, MAX_INT64 // stack_max))
            require(key == f"{resource}_{amount}", f"incorrect stack id {key}")
            groups[resource].append(amount)
        else:
            require(item["tab"] == "Speedups" and item["target"] == "construction",
                    f"unsupported item {key}")
            seconds = number(item["seconds"], key, 1, MAX_INT64 // stack_max)
            require(key == f"build_{seconds}", f"incorrect stack id {key}")
            groups[None].append(seconds)

    yield "inline constexpr FItem Items[]={"
    for resource, values in groups.items():
        expected, reward = (8, 1000) if resource else (11, 300)
        require(len(values) == expected and reward in values,
                f"expected {expected} items including HQ reward for {resource or 'speedups'}")
        if resource:
            require(sum(values) * stack_max + cap <= MAX_INT64,
                    f"{resource} wallet plus sealed packs would overflow")
        for value in sorted(values):
            if resource:
                yield f'    {{TEXT("{resource}_{value}"), EResource::{resource.capitalize()}, {value}, 0}},'
            else:
                yield f'    {{TEXT("build_{value}"), EResource::None, 0, {value}}},'
    yield "};"


def generate(data, catalog):
    number(data["version"], "version", 2, 2)
    balance(data)
    cap = number(data["walletMaxEach"], "walletMaxEach", 1, MAX_INT64 // 3600)
    stack_max = number(data["stackMax"], "stackMax", 1)
    thresholds = sorted((number(int(hq), "slot HQ", 1, LEVELS), number(slots, "slots", 1))
                        for hq, slots in data["producerSlotsByHQ"].items())
    require(thresholds and thresholds[0][0] == 1 and len({h for h, _ in thresholds}) == 4
            and [n for _, n in thresholds] == [1, 2, 3, 4], "invalid producer slots by HQ")
    yield "// Generated from Steppe.json by Tools/GenerateBalance.py. Do not edit."
    yield f"inline constexpr int64 WalletMaxEach={cap}, StackMax={stack_max};"
    yield f"inline constexpr FCost StarterWallet{cost(data['starterWallet'], cap)};"
    yield "inline constexpr FSlotThreshold SlotThresholds[]={"
    for hq, slots in thresholds:
        yield f"    {{{hq}, {slots}}},"
    yield "};"
    yield from settings(data)
    yield from buildings(data["buildings"], catalog, cap, thresholds[-1][1])
    yield from items(data["items"], stack_max, cap)


if __name__ == "__main__":
    try:
        config = json.loads(SOURCE.read_text(encoding="utf-8-sig"), object_pairs_hook=unique)
        update = sys.argv[1:] == ["--update"]
        if update:
            balance(config, update=True)
        content = "\n".join(generate(config, CATALOG.read_text(encoding="utf-8"))) + "\n"
        if update:
            SOURCE.write_text(json.dumps(config, indent=2, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n")
        elif len(sys.argv) > 1:
            destination = Path(sys.argv[1])
            if not destination.exists() or destination.read_text(encoding="utf-8") != content:
                destination.write_text(content, encoding="utf-8", newline="\n")
        print("Steppe.json v2 validated 28 buildings, 588 prices, timers and powers, and 51 backpack stacks")
    except (OSError, ValueError, TypeError, KeyError) as error:
        sys.exit(f"Steppe balance validation failed: {error}")
