"""Exercise the Windows poll protocol and the browser in one disposable room."""
import asyncio
from hashlib import sha256
import json
from pathlib import Path
import sys
import tempfile

from aiohttp import ClientSession, web
from survival_server import Player, Server
from survival_takeover import parked
from survival_combat import game, revision


async def test(save):
    driver=Player("운전")
    driver.token="ab"*32
    token="cd"*32
    uid=lambda key:sha256(bytes.fromhex(key)).hexdigest()[:24]
    scene=parked()
    scene["profiles"]={uid(driver.token):scene["profiles"]["a"],uid(token):scene["profiles"]["b"]}
    save.write_text(json.dumps(scene),encoding="utf8")
    server=Server(game,save,4)
    runner=web.AppRunner(server.app(),access_log=None)
    await runner.setup()
    try:
        await web.TCPSite(runner,"127.0.0.1",0).start()
        url=f"http://127.0.0.1:{runner.addresses[0][1]}"
        async with ClientSession() as session:
            await driver.join(session,url,revision)
            assert driver.players[driver.uid]["ride"]=="vseat"
            heads={"X-Haeon-Profile":token,"X-Haeon-Window":"ef"*12}
            async def poll(seq,**keys):
                msg={"revision":revision,"input":dict(seq=seq,**keys)}
                async with session.post(url+"/survival",json=msg,headers=heads) as r:
                    r.raise_for_status()
                    frame=await r.json()
                assert frame["view"]["ack"]==seq
                return frame
            ready=await poll(1)
            assert ready["view"]["state"]["canHijack"]
            seen=False
            for seq in range(2,32):
                msg=await poll(seq,use=seq==2,holdE=True)
                status=msg["view"]["state"]
                if status["takeProgress"]>10 and not seen:
                    await driver.next(lambda:driver.view["state"]["takeWarning"]>0)
                    seen=True
                if status["driver"]:
                    break
            assert seen and status["driver"]=="vseat" and status["bounty"]==50
            await driver.next(lambda:driver.view["state"]["passenger"])
            assert driver.players[uid(token)]["ride"]=="vseat"
            assert driver.players[driver.uid]["ride"]=="vguest"
            assert not driver.view["state"]["bounty"]
            await driver.ws.close()
        print("PC poll input, browser warning, authoritative switch, passenger and fine OK")
    finally:
        await runner.cleanup()
        if server.error:raise server.error


if __name__=="__main__":
    with tempfile.TemporaryDirectory(dir=sys.argv[2]) as folder:
        asyncio.run(test(Path(folder)/"drive.json"))
