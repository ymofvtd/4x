"""Validate Steppe.json and emit the native tables for Unreal's generated include directory.

Run without arguments to validate only. The editor and game targets call this via Steppe.Build.cs.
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
            seconds = number(row["seconds"], label + ".seconds", 0 if starter else 1)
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
            rows.append(f"    {{{hq}, {seconds}, {price}, {hourly}, {protected}, {view}}},")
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
        for value in sorted(values):
            if resource:
                yield f'    {{TEXT("{resource}_{value}"), EResource::{resource.capitalize()}, {value}, 0}},'
            else:
                yield f'    {{TEXT("build_{value}"), EResource::None, 0, {value}}},'
    yield "};"


def generate(data, catalog):
    number(data["version"], "version", 1, 1)
    cap = number(data["walletMaxEach"], "walletMaxEach", 1)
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
    yield from buildings(data["buildings"], catalog, cap, thresholds[-1][1])
    yield from items(data["items"], stack_max, cap)


if __name__ == "__main__":
    try:
        config = json.loads(SOURCE.read_text(encoding="utf-8-sig"), object_pairs_hook=unique)
        content = "\n".join(generate(config, CATALOG.read_text(encoding="utf-8"))) + "\n"
        if len(sys.argv) > 1:
            destination = Path(sys.argv[1])
            if not destination.exists() or destination.read_text(encoding="utf-8") != content:
                destination.write_text(content, encoding="utf-8", newline="\n")
        print("Steppe.json validated 28 buildings, 588 target levels and 51 backpack stacks")
    except (OSError, ValueError, TypeError, KeyError) as error:
        sys.exit(f"Steppe balance validation failed: {error}")
