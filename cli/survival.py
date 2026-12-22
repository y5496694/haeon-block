"""Local survival gateway. Only input frames cross from a player to HaeonHost."""
import argparse
import asyncio
import hashlib
import json
import math
import os
import re
import secrets
import sys
import tempfile
import time
from collections import deque
from contextlib import asynccontextmanager, contextmanager
from pathlib import Path

from aiohttp import WSMsgType, web

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "bin" / ("HaeonHost.exe" if os.name == "nt" else "HaeonHost")
FLAGS = {"use", "sprint", "jump", "push", "holdE", "holdG", "holdFire", "holdScope"}
FIELDS = FLAGS | {"move", "look", "hover", "wheel", "seq", "buttons", "aspect", "trade", "bagStamp"}
BUTTON = re.compile(r"[1-9BCVZGXFHUIMNRKT]|Tab|LMB|MMB|RMB|Close|QuestToggle|Next|Prev|Exit|Paint[0-6]")
HZ = 20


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
    if not (bounded(msg.get("wheel", 0), -8, 8, True) and bounded(msg.get("hover", -1), -1, 299, True)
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


class SaveError(RuntimeError):
    """A room cannot keep accepting changes it cannot persist."""


@contextmanager
def world_writer(path):
    """Keep one writer per save from before loading until the final flush."""
    if path is None:
        yield
        return
    # The checkpoint itself is replaced on each save. Lock a stable sidecar
    # instead. Closing it releases the OS lock even after an abnormal exit.
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        lock = path.with_name(path.name + ".lock").open("a+b")
    except OSError as exc:
        raise SaveError(f"월드 폴더에 쓸 수 없습니다. {path.parent} ({exc})") from exc
    with lock:
        try:
            if os.name == "nt":
                import msvcrt
                lock.seek(0)
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as exc:
            raise SaveError(f"다른 서버에서 이 월드를 사용 중이거나 잠글 수 없습니다. {path}") from exc
        if path.exists() and not path.is_file():
            raise SaveError(f"멀티 월드 저장 경로가 파일이 아닙니다. {path}")
        yield


def save_checkpoint(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    fp = tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", dir=path.parent, delete=False)
    try:
        with fp:
            fp.write(encode(data))
            fp.flush()
            os.fsync(fp.fileno())
        # On Windows a reader can briefly keep the old file open. Only
        # retry replacement. The old file remains intact on every failure.
        for delay in (.025, .05, .1, .2, None):
            try:
                os.replace(fp.name, path)
                return
            except PermissionError:
                if delay is None:
                    raise
                time.sleep(delay)
    except BaseException:
        Path(fp.name).unlink(missing_ok=True)
        raise


def changes(old, current, sparse=False):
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
            if before.keys() - value.keys():
                return {"view": current}
            fields = {key: v for key, v in value.items() if key not in before or before[key] != v}
            if not fields:
                continue
            # Most parts in a workshop are motionless even when a vehicle
            # crosses it. Resend full arrays on resizing or broad changes.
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


class Client:
    def __init__(self, ws, name):
        self.ws, self.name = ws, name
        self.sparse = False
        self.last_view = None
        self.seq = 0
        self.input = {}
        self.events = deque()
        self.received = 0
        self.session = None
        self.busy = False
        self.out = asyncio.Queue(1)

    def receive(self, msg):
        msg = controls(msg, self.seq)
        self.seq, self.received = msg["seq"], time.monotonic()
        self.input = {k: v for k, v in msg.items() if k not in ("buttons", "wheel", "use", "hover", "trade", "bagStamp")}
        if msg.get("buttons") or msg.get("wheel") or msg.get("use") or msg.get("trade"):
            if len(self.events) >= 6:
                raise ValueError("input backlog")
            self.events.append(msg)

    def poll(self):
        if time.monotonic()-self.received > .5:
            self.events.clear()
            return {"seq": self.seq}
        return self.events.popleft() if self.events else self.input

    def queue(self, players, view):
        if self.out.full():
            self.out.get_nowait()
        self.out.put_nowait((players, view))

    async def transmit(self):
        previous = None
        while not self.ws.closed:
            players, view = await self.out.get()
            if view is None or self.ws.closed:
                return
            message = changes(previous, view, self.sparse)
            message["players"] = players
            # Events are single-use even when two consecutive frames sound alike.
            message["view"]["sounds"] = view["sounds"]
            await asyncio.wait_for(self.ws.send_str(encode(message)), 5)
            previous = view


class Server:
    def __init__(self, folder, save, slots, client=None):
        self.folder, self.save, self.slots, self.client = folder, save, slots, client
        self.members = {}
        self.assemblies = AssemblyCache()
        self.frame = 0
        self.revision = ""
        self.stop = asyncio.Event()
        self.process = None
        self.error = None
        self.pending = None
        self.saving = None

    async def read(self):
        data = await asyncio.wait_for(self.process.stdout.readline(), 25)
        if not data:
            raise RuntimeError("simulation stopped")
        value = json.loads(data)
        if "error" in value:
            raise RuntimeError(value["error"])
        return value

    async def step(self, inputs, count, persist):
        msg = {"players": inputs, "frames": count, "persist": persist, "shareAssemblies": True}
        self.process.stdin.write((encode(msg)+"\n").encode())
        await self.process.stdin.drain()
        result = self.assemblies.unpack(await self.read())
        self.frame = result["frame"]
        if persist and self.save and self.error is None:
            # A checkpoint is a complete, detached copy from the simulation.
            # Replace only the waiting copy, never run concurrent writers.
            self.pending = result.pop("checkpoint")
            if self.saving is None or self.saving.done():
                self.saving = asyncio.create_task(self.write_saves())
        return result

    async def write_saves(self):
        try:
            while self.pending is not None:
                snapshot, self.pending = self.pending, None
                await asyncio.to_thread(save_checkpoint, self.save, snapshot)
        except Exception as exc:
            self.pending = None
            self.error = SaveError(f"멀티 월드를 저장할 수 없어 서버를 중지했습니다. {self.save} ({exc})")
            self.stop.set()

    async def run(self):
        dirty = False
        prev = {}
        due = checkpoint = time.monotonic()
        try:
            while not self.stop.is_set():
                now = time.monotonic()
                for uid, connection in list(self.members.items()):
                    if connection.session and now-connection.received > 4 and not connection.busy:
                        del self.members[uid]
                members = dict(self.members)
                # A reconnect can land between two simulation ticks. Let the
                # host retire the previous character, offers and control holds
                # before delivering input from its replacement. No time elapses.
                if any(uid in prev and prev[uid] is not c for uid, c in members.items()):
                    prev = {uid: c for uid, c in prev.items() if members.get(uid) is c}
                    await self.step({uid: {} for uid in prev}, 0, bool(self.save))
                    dirty = False
                    checkpoint = now+10
                    continue
                leaving = bool(prev.keys()-members.keys())
                prev = members
                if members or leaving:
                    persist = bool(self.save and (leaving or now >= checkpoint))
                    result = await self.step({uid: c.poll() for uid, c in members.items()},
                                             60//HZ if members else 0, persist)
                    dirty = not persist
                    if persist:
                        checkpoint = now+10
                    roster = result["players"]
                    for uid, actor in roster.items():
                        actor["name"] = members[uid].name
                    for uid, client in members.items():
                        if self.members.get(uid) is not client:
                            continue
                        visible = {k: p for k, p in roster.items() if p["planet"] == roster[uid]["planet"]}
                        client.queue(visible, result["views"][uid])
                due = max(due+1/HZ, time.monotonic()-.05)
                await asyncio.sleep(max(.001, due-time.monotonic()))
            if dirty and self.save and self.error is None:
                await self.step({}, 0, True)
        except Exception as exc:
            self.error = self.error or exc
            self.stop.set()
        finally:
            if self.saving is not None:
                await self.saving

    async def start(self, app):
        with world_writer(self.save):
            async with self.host():
                yield

    @asynccontextmanager
    async def host(self):
        cmd = [str(HOST), str(self.folder), "--survival"]
        if self.save and self.save.is_file():
            cmd.append(str(self.save))
        self.process = await asyncio.create_subprocess_exec(
            *cmd, stdin=asyncio.subprocess.PIPE, stdout=asyncio.subprocess.PIPE,
            limit=64*1024*1024, creationflags=0x08000000 if os.name == "nt" else 0)
        try:
            try:
                hello = await self.read()
            except (RuntimeError, ValueError) as exc:
                if self.save and self.save.is_file():
                    raise SaveError(f"멀티 월드를 불러오지 못했습니다. 기존 파일을 보존했습니다. {self.save} ({exc})") from exc
                raise
            if not hello.get("survival"):
                raise RuntimeError("rebuild HaeonHost before starting a survival room")
            self.revision = hello["revision"]
            task = asyncio.create_task(self.run())
            try:
                yield
            finally:
                self.stop.set()
                await task
        finally:
            self.process.stdin.close()
            await self.process.wait()

    async def join(self, request):
        if request.headers.get("Origin", "http://"+request.host) != "http://"+request.host:
            raise web.HTTPForbidden()
        if request.host.split(":")[0] not in {"127.0.0.1", "localhost"}:
            raise web.HTTPForbidden()
        ws = web.WebSocketResponse(heartbeat=15, max_msg_size=2048, compress=True)
        await ws.prepare(request)
        uid = None
        client = writer = None
        try:
            hello = await ws.receive_json(timeout=6)
            if not isinstance(hello, dict) or hello.keys()-{"join", "resume", "revision"}:
                raise ValueError("invalid greeting")
            if hello.get("revision") != self.revision:
                raise ValueError("revision mismatch")
            name = hello.get("join")
            if not isinstance(name, str) or not re.fullmatch(r"[\w가-힣 -]{1,12}", name) or not name.strip():
                raise ValueError("invalid name")
            token = hello.get("resume") or secrets.token_hex(32)
            if not isinstance(token, str) or not re.fullmatch("[0-9a-f]{64}", token):
                raise ValueError("invalid profile")
            uid = hashlib.sha256(bytes.fromhex(token)).hexdigest()[:24]
            if self.stop.is_set():
                await ws.close(code=1001, message=b"room closing")
                return ws
            if uid in self.members or len(self.members) >= self.slots:
                await ws.close(code=4001, message=b"already playing or full")
                return ws
            client = Client(ws, name.strip())
            client.sparse = request.query.get("updates") == "1"
            self.members[uid] = client
            await ws.send_json({"id": uid, "resume": token, "hz": HZ, "slots": self.slots, "revision": self.revision})
            writer = asyncio.create_task(client.transmit())
            async for frame in ws:
                if frame.type != WSMsgType.TEXT or writer.done():
                    break
                client.receive(json.loads(frame.data))
        except (TypeError, ValueError, RecursionError, asyncio.TimeoutError):
            await ws.close(code=4002, message=b"invalid input")
        finally:
            if client and self.members.get(uid) is client:
                del self.members[uid]
            if writer:
                # Cancelling an in-flight compressed frame can orphan the
                # WebSocket compressor. Wake an idle writer and let its
                # bounded send finish before releasing the connection.
                client.queue(None, None)
                await asyncio.gather(writer, return_exceptions=True)
        return ws

    async def native(self, request):
        # Windows uses an outstanding HTTP poll, sharing the browser room and
        # the exact same input validator. Browser scripts can't claim a PC slot.
        if request.headers.get("Origin") or request.host.split(":")[0] not in {"127.0.0.1", "localhost"}:
            raise web.HTTPForbidden()
        token = request.headers.get("X-Haeon-Profile", "")
        channel = request.headers.get("X-Haeon-Window", "")
        if not re.fullmatch("[0-9a-f]{64}", token) or not re.fullmatch("[0-9a-f]{24}", channel):
            raise web.HTTPForbidden()
        uid = hashlib.sha256(bytes.fromhex(token)).hexdigest()[:24]
        try:
            msg = await request.json()
            if not isinstance(msg, dict) or msg.get("revision") != self.revision:
                raise ValueError()
            # Another poll or WebSocket may have claimed the slot while
            # reading this body. Check membership and reserve without yielding.
            if self.stop.is_set():
                raise web.HTTPServiceUnavailable()
            client = self.members.get(uid)
            if client and (client.session != channel or client.busy):
                raise web.HTTPConflict()
            if not client and len(self.members) >= self.slots:
                raise web.HTTPServiceUnavailable()
            if not client:
                client = Client(None, "탐험가 " + uid[:4])
                client.session = channel
            client.receive(msg.get("input"))
        except (ValueError, TypeError, RecursionError):
            raise web.HTTPBadRequest()
        client.busy = True
        self.members[uid] = client
        try:
            async with asyncio.timeout(6):
                while True:
                    roster, view = await client.out.get()
                    if view is None:
                        raise web.HTTPServiceUnavailable()
                    if view["ack"] == client.seq:
                        base = msg.get("base")
                        old = client.last_view
                        if type(base) is int and old and old["frame"] == base:
                            packet = changes(old, view, sparse=True)
                            packet["view"]["sounds"] = view["sounds"]
                        else:
                            packet = {"view": view}
                        client.last_view = view if type(base) is int else None
                        packet.update(id=uid, revision=self.revision, players=roster)
                        return web.json_response(packet, dumps=encode)
        finally:
            client.busy = False

    async def index(self, request):
        if not self.client:
            return web.Response(text="해온 블럭 · 멀티 생존")
        return web.FileResponse(self.client, headers={"Cache-Control": "no-store"})

    async def status(self, request):
        return web.json_response({"revision": self.revision, "slots": self.slots, "hz": HZ,
                                  "frame": self.frame, "players": len(self.members)})

    async def shutdown(self, app):
        self.stop.set()
        for client in list(self.members.values()):
            if client.ws:
                await client.ws.close(code=1001, message=b"room closing")
            elif client.busy:
                client.queue(None, None)

    def app(self):
        app = web.Application(client_max_size=4096)
        app.cleanup_ctx.append(self.start)
        app.on_shutdown.append(self.shutdown)
        app.add_routes([web.get("/", self.index), web.get("/room", self.join), web.post("/survival", self.native), web.get("/status", self.status)])
        return app


async def serve(args):
    server = Server(args.game, args.store, args.slots, args.client)
    runner = web.AppRunner(server.app(), access_log=None)
    try:
        await runner.setup()
        site = web.TCPSite(runner, "127.0.0.1", args.port)
        await site.start()
        url = f"http://127.0.0.1:{runner.addresses[0][1]}/"
        print(encode({"url": url, "revision": server.revision}), flush=True)
        if args.local:
            print("해온 블럭 멀티 생존 서버가 열렸습니다. 플레이 중에는 이 창을 열어 두세요.")
            print("PC판은 시작 화면에서 3번을 누르세요. 웹은 " + url + " 에서 접속합니다.")
            print("서버를 종료하고 저장하려면 Ctrl+C를 누르세요.", flush=True)
            if args.browser:
                import webbrowser
                webbrowser.open(url+"#multiplayer")
        await server.stop.wait()
    finally:
        await runner.cleanup()
        # A final flush can fail after Ctrl+C has already started cleanup.
        if server.error:
            raise server.error


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--game", type=Path, help="Folder containing game.json")
    parser.add_argument("--local", action="store_true", help="Use the installed PC game, offline client and room save")
    parser.add_argument("--browser", action="store_true", help="Open the room after local server startup")
    parser.add_argument("--client", type=Path, help="Portable HTML client")
    parser.add_argument("--port", type=int, default=8731)
    parser.add_argument("--store", type=Path, help="Separate server save (never a single-player save)")
    parser.add_argument("--slots", type=int, choices=range(2, 13), default=8)
    args = parser.parse_args()
    if args.local:
        installed = ROOT.parent / "해온 블럭 - 차량 폭발"
        args.game = args.game or installed / "game"
        args.client = args.client or installed.with_suffix(".html")
        args.store = args.store or ROOT.parent / "멀티 월드" / "survival.json"
    if not args.game or not (args.game / "game.json").is_file() or (args.client and not args.client.is_file()):
        parser.error("게임 설치 경로를 확인하세요")
    try:
        asyncio.run(serve(args))
    except SaveError as exc:
        print(exc, file=sys.stderr)
        sys.exit(1)
    except OSError as exc:
        print("서버를 시작할 수 없습니다. 이미 열려 있는 서버나 포트를 확인하세요.", exc, file=sys.stderr)
        sys.exit(1)
    except KeyboardInterrupt:
        sys.exit(0)
