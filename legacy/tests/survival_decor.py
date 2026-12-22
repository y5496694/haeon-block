"""Shared furnishing controls and their persistence between two explorers."""
from survival_vehicles import room, person, part, hud, step, simulate, use


def showroom():
    data = room({"a": person(5, 10, angle=-8), "b": person(5, -2, angle=-8)})
    data["profiles"]["b"]["look"][1] = 180
    scene = data["surfaces"]["0"]["blocks"]
    scene["parts"] = [
        dict(id="display", kind="aquarium", at=[5, 6, 4]),
        dict(id="clock", kind="hallClock", at=[1, 6, 4]),
        dict(id="lamp", kind="streetLight", at=[2.6, 6, 4], motif=1),
        dict(id="world", kind="orrery", at=[8.5, 6, 4], motif=1),
        dict(id="sign", kind="wayFlag", at=[11, 6, 4]),
    ]
    return data


def trial():
    start = showroom()
    idle, changed, shared = simulate(start, step(a={}, b={}), step(a=use, b={}), step(a={}, b={}))
    for key in "ab":
        assert hud(idle, key)["decorAction"] == "환경 변경", hud(idle, key).get("worldAction")
        assert hud(shared, key)["decorMode"] == 1 and "심해" in hud(shared, key)["worldAction"]
    assert part(changed, "display")["motif"] == 1
    assert part(shared, "lamp")["motif"] == part(shared, "world")["motif"] == 1
    again, _, other, _, reset = simulate(shared["checkpoint"], step(a={}, b={}), step(a={}, b=use), step(a={}, b={}), step(a=use, b={}), step(a={}, b={}))
    assert part(again, "display")["motif"] == 1
    assert all("해초 숲" in hud(other, k)["worldAction"] for k in "ab")
    assert all("산호초" in hud(reset, k)["worldAction"] for k in "ab")
    print("Shared aquarium controls from both sides and independent light, model and room restore OK")


if __name__ == "__main__":
    trial()
