# Packet deltas and control validation adapted from haeon-block-server/cli/survival.py
import math, re, json
FLAGS = {"use", "sprint", "jump", "push", "holdE", "holdG", "holdFire", "holdScope"}
FIELDS = FLAGS | {"move", "look", "hover", "wheel", "seq", "buttons", "aspect", "trade", "bagStamp"}
BUTTON = re.compile(r"[1-9BCVZGXFHYUIMNRKT]|Tab|LMB|MMB|RMB|Close|QuestToggle|Next|Prev|Exit|Paint[0-6]|Demo[A-R]|Gear[0-7]|BrowseTool|TravelNext|Travel|Delete")


def encode(value):
    return json.dumps(value, ensure_ascii=False, separators=(",", ":"), allow_nan=False)


def bounded(n, low, high, integer=False):
    return type(n) in ((int,) if integer else (float, int)) and low <= n <= high and math.isfinite(n)


def controls(msg, seq):
    if not isinstance(msg, dict) or msg.keys() - FIELDS or not bounded(msg.get("seq"), seq+1, 2**31-1, True):
        raise ValueError("invalid frame")
    if any(type(msg.get(key, False)) is not bool for key in FLAGS):
        raise ValueError("invalid key")
    for key, limit in (("look", 100000), ("move", 1)):
        if key in msg:
            pair = msg[key]
            if not isinstance(pair, list) or len(pair) != 2 or not all(bounded(x, -limit, limit) for x in pair):
                raise ValueError("invalid axis")
    if not (bounded(msg.get("wheel", 0), -8, 8, True) and bounded(msg.get("hover", -1), -1, 799, True)
            and bounded(msg.get("bagStamp", 0), 0, 2**31-1, True)
            and bounded(msg.get("aspect", 1.6), .4, 3)):
        raise ValueError("invalid cursor")
    buttons = msg.get("buttons", [])
    if not isinstance(buttons, list) or len(buttons) > 16 or not all(
            isinstance(key, str) and BUTTON.fullmatch(key) for key in buttons):
        raise ValueError("invalid command")
    if "trade" in msg:
        trade = msg["trade"]
        if not isinstance(trade, dict):
            raise ValueError("invalid trade")
        if "ticket" in trade:
            if (set(trade) not in ({"ticket", "accept"}, {"ticket", "cancel"}) or
                    (trade.get("accept") is not True and trade.get("cancel") is not True) or
                    not bounded(trade["ticket"], 1, 2**31-1, True)):
                raise ValueError("invalid decision")
        elif (trade.keys() - {"to", "kind", "qty", "want", "price"} or
              not isinstance(trade.get("to"), str) or not re.fullmatch("[0-9a-f]{24}", trade["to"]) or
              not bounded(trade.get("kind"), -2, 8192, True) or
              not bounded(trade.get("want", -2), -2, 8192, True) or
              not bounded(trade.get("qty"), 1, 100000000, True) or
              not bounded(trade.get("price", 0), 0, 100000000, True)):
            raise ValueError("invalid proposal")
    return msg


def changes(old, current, sparse=False, compact=False):
    """Diff against the last delivered view, including skipped simulation ticks."""
    if old is None or (not sparse and old["frame"]//120 != current["frame"]//120):
        return {"view": current}
    if sparse and (not 0 < current["frame"]-old["frame"] <= 120 or
                   old["state"].get("worldZone") != current["state"].get("worldZone")):
        return {"view": current}
    delta = {}
    message = {"base": old["frame"], "view": delta}
    for k, value in current.items():
        before = old.get(k)
        if k in ("state", "blocks"):
            removed=before.keys()-value.keys()
            if removed:
                if not compact:return {"view":current}
                message.setdefault("removed",{})[k]=list(removed)
            fields = {key: v for key, v in value.items() if key not in before or before[key] != v}
            if not fields:
                continue
            # Most parts in a workshop are motionless even when a vehicle
            # crosses it. Resend full arrays on resizing or broad changes.
            if compact and k=="blocks":
                # Transmit changes within stable records. If an actor is added,
                # removed or sorted differently, replace the relevant list.
                for key in ("parts","townsfolk","wildlife","vendors"):
                    rows,prior=fields.get(key),before.get(key)
                    if not isinstance(rows,list) or not isinstance(prior,list) or len(rows)!=len(prior):continue
                    patch=[]
                    if key=="wildlife" and all(isinstance(x,list) for x in rows):
                        # Compact array records have positional fields, not ids.
                        changed=[[i,row] for i,row in enumerate(rows) if row!=prior[i]]
                        if len(changed)*3<len(rows)*2:
                            message["fauna"]=changed
                            del fields[key]
                        continue
                    for i,(a,b) in enumerate(zip(prior,rows)):
                        if a==b:continue
                        if not isinstance(a,dict) or not isinstance(b,dict) or a.get("id")!=b.get("id"):break
                        row=[i,{field:x for field,x in b.items() if a.get(field)!=x or field not in a}]
                        gone=a.keys()-b.keys()
                        if gone:row.append(list(gone))
                        patch.append(row)
                    else:
                        message.setdefault("rows",{})[key]=patch
                        del fields[key]
            if sparse and k == "blocks" and "parts" in fields:
                parts, prior = fields["parts"], before.get("parts", ())
                if len(parts) == len(prior):
                    changed = [[i, part] for i, part in enumerate(parts) if part != prior[i]]
                    if len(changed)*2 < len(parts):
                        message["partUpdates"] = changed
                        del fields["parts"]
            if fields:
                delta[k] = fields
        elif value != before:
            delta[k] = value
    return message


class AssemblyCache:
    """Rebuild normal per-player views before WebSocket or PC delivery."""

    def __init__(self):
        self.zones = {}

    def unpack(self, result):
        # Only the local C++ process speaks this extension. Older hosts and
        # direct console jobs still provide complete arrays with every view.
        chunks = result.pop("assemblies", None)
        if chunks is None:
            self.zones.clear()
            return result
        current = {}
        for zone, chunk in chunks.items():
            if "parts" in chunk:
                current[zone] = {key: chunk[key] for key in ("parts", "links", "wires")}
                continue
            # Outstanding sends, skipped frames and delta bases can all retain
            # the previous list. Never mutate a snapshot after it was queued.
            scene = self.zones[zone].copy()
            if "updates" in chunk:
                parts = scene["parts"].copy()
                for index, record in chunk["updates"]:
                    parts[index] = record
                scene["parts"] = parts
            for key in ("links", "wires"):
                if key in chunk:
                    scene[key] = chunk[key]
            current[zone] = scene
        for uid, view in result["views"].items():
            zone = str(result["players"][uid]["planet"])
            view["blocks"].update(current[zone])
        self.zones = current
        return result
