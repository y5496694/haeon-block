"""Exact parity of the local host's shared transport and per-player packets."""
import json
from pathlib import Path
import sys

from survival_combat import actor
from survival_decor import showroom
from survival_rail import railway
from survival_vehicles import step, person, room, part, simulate, use, go, kit

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "cli"))
from survival import AssemblyCache, changes


def merge(previous, message):
    if "base" not in message:
        return message["view"]
    assert message["base"] == previous["frame"]
    view = previous.copy()
    for key, data in message["view"].items():
        if key in ("blocks", "state"):
            view[key] = {**view[key], **data}
        else:
            view[key] = data
    if "partUpdates" in message:
        view["blocks"] = view["blocks"].copy()
        view["blocks"]["parts"] = view["blocks"]["parts"].copy()
        for index, row in message["partUpdates"]:
            view["blocks"]["parts"][index] = row
    return view


def compare(initial, *actions, legacy=()):
    expected = simulate(initial, *actions)
    streamed = simulate(initial, *(dict(action, shareAssemblies=i not in legacy)
                                   for i, action in enumerate(actions)))
    cache = AssemblyCache()
    chunks = []
    for i, pkt in enumerate(streamed):
        chunks.append(pkt.get("assemblies"))
        if i not in legacy:
            assert "assemblies" in pkt
            for view in pkt["views"].values():
                assert not {"parts", "links", "wires"}.intersection(view["blocks"])
        cache.unpack(pkt)
        assert expected[i] == pkt, f"expanded view differs on tick {i}"
        for uid, view in pkt["views"].items():
            # Emulate a slow client skipping one queued frame.
            prev = streamed[i-2]["views"].get(uid) if i >= 2 else None
            old = expected[i-2]["views"].get(uid) if i >= 2 else None
            assert changes(prev, view) == changes(old, expected[i]["views"][uid])
            for sparse in (True, False):
                msg = changes(prev, view, sparse)
                msg["view"]["sounds"] = view["sounds"]
                assert merge(prev, msg) == view
    # No queued frame is allowed to change when a later update arrives.
    assert expected == streamed
    return streamed, chunks


def trial():
    wait = step(a={}, b={})
    idle = dict(wait, persist=False)
    data = showroom()
    kit(data["profiles"]["b"])["stock"] = {"ironBar": 33}
    frames, chunks = compare(data, wait, idle, step(a=use, b={}), idle, step(a={}, b=use),
                              idle, wait, idle, legacy=(6,))
    assert len(chunks[0]["0"]["parts"]) == 5 and chunks[1]["0"] == {}
    assert "updates" in chunks[2]["0"] and "parts" not in chunks[2]["0"]
    before, after = frames[0]["views"]["b"], frames[2]["views"]["b"]
    assert "parts" in changes(before, after)["view"]["blocks"]
    assert len(changes(before, after, True)["partUpdates"]) == 1
    old = dict(before, frame=after["frame"] - 123)
    assert "base" not in changes(old, after, True)
    assert part(frames[2], "display")["motif"] == 1
    assert part(frames[4], "display")["motif"] == 2
    assert frames[0]["views"]["a"]["blocks"]["parts"] is frames[0]["views"]["b"]["blocks"]["parts"]
    assert kit(frames[0]["views"]["a"])["stock"] != kit(frames[0]["views"]["b"])["stock"]
    assert chunks[6] is None and len(chunks[7]["0"]["parts"]) == 5
    print("Full, unchanged, sparse, legacy, held-back delivery and personal inventory parity OK")

    scene = railway()
    motion = step(a=go, b={})
    moved, chunks = compare(scene, wait, motion, dict(motion, persist=False), motion, wait, step(a={}, b=use))
    assert "updates" in chunks[1]["0"] and "links" in chunks[1]["0"] and "wires" in chunks[1]["0"]
    assert part(moved[1], "engine")["at"] != part(moved[2], "engine")["at"]
    assert moved[-1]["players"]["a"]["ride"] == "seat" and not moved[-1]["players"]["b"]["ride"]
    _, restart = compare(moved[-1]["checkpoint"], wait, idle)
    assert "parts" in restart[0]["0"]
    print("Moving train, links, cables, seat exit, checkpoint and process restart OK")

    # Two surfaces have identically named objects and can be inactive independently.
    data = room({"a": person(5, 10), "b": actor(10, planet=1)})
    data["surfaces"]["1"] = actor(5, planet=1)
    for key, style in (("0", 0), ("1", 2)):
        data["surfaces"][key]["blocks"].update(parts=[
            dict(id="decoration", kind="wayFlag", at=[5, 6, 4], motif=style)], links=[], wires=[])
    split, chunks = compare(data, wait, step(a=use, b={}), step(a={}), wait, step(0), wait)
    assert set(chunks[0]) == {"0", "1"} and set(chunks[2]) == {"0"}
    assert "parts" in chunks[3]["1"] and set(chunks[3]) == {"0", "1"}
    assert not chunks[4] and all("parts" in x for x in chunks[5].values())
    assert [v["blocks"]["parts"][0]["motif"] for v in split[0]["views"].values()] == [0, 2]
    print("Same IDs on different planets, departures, re-entry and empty room OK")

    data = room({"a": person(5, 10, angle=-22), "b": person(1, 10)})
    kit(data["profiles"]["a"]).update(stock={"wayFlag":1}, bar=["wayFlag"]+["@hand"]*8, equipped="wayFlag")
    actions = [wait, step(a={"buttons":["RMB"]}, b={}), idle, step(a={"buttons":["G"]}, b={}), idle,
               step(a={"buttons":["RMB"], "look":[-22, 35]}, b={}), wait]
    built, chunks = compare(data, *actions)
    assert chunks[0]["0"]["parts"] == [] and chunks[1]["0"]["parts"][0]["kind"] == "wayFlag"
    assert built[3]["views"]["a"]["blocks"]["held"] and not built[3]["views"]["b"]["blocks"]["held"]
    assert not built[-1]["views"]["a"]["blocks"]["held"]
    print("Placement, held object, private preview and drop parity OK")

    start = showroom()
    # Break one decoration, leaving a dead slot before other objects.
    start["surfaces"]["0"]["blocks"]["parts"][0]["hp"] = .01
    broken, chunks = compare(start, wait, step(a={"buttons":["LMB"]}, b={}), wait, wait)
    assert len(chunks[1]["0"]["parts"]) == 4
    assert not any(b["id"] == "display" for b in broken[-1]["views"]["a"]["blocks"]["parts"])
    print("Destruction, live part reindex and drops OK")

    large = room({str(i):person(4*(i%4)-3,10+i//4*4) for i in range(8)})
    large["surfaces"]["0"]["blocks"]["parts"] = [
        dict(id="lamp"+str(i), kind="tableLamp", at=[-5+i%16, 6, 4-i//16]) for i in range(240)]
    inputs = dict(frames=3, players={uid:go for uid in large["profiles"]})
    views, chunks = compare(large, inputs, inputs, inputs)
    assert all(len(x["views"]) == 8 for x in views)
    assert len(json.dumps(chunks[-1])) < 100
    print("Eight explorers sharing 240 static parts, no redundant part reads OK")


if __name__ == "__main__":
    trial()
