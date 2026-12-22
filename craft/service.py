"""Loopback origin for the Haeon Craft Narae Domain tunnel."""
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlsplit
import gzip, re, json, secrets, os, sys, threading, ipaddress
sys.path.insert(0,str(Path(__file__).resolve().parent))
import rooms

PACK=bool(getattr(sys,"frozen",False))
LAN='--lan' in sys.argv
ROOT=rooms.BASE/'site'
ROOT=Path(os.environ.get("CRAFT_SITE",ROOT))
PORT=int(os.environ.get("CRAFT_PORT",8757 if PACK or LAN else 8745))
LOCAL=(PACK or LAN or '--local' in sys.argv)
FORMATS={'html':'text/html; charset=utf-8','webp':'image/webp','bin':'application/octet-stream','gz':'application/octet-stream'}
class Handler(BaseHTTPRequestHandler):
    def handle(self):
        if LAN and not ipaddress.ip_address(self.client_address[0]).is_private:return
        self.connection.settimeout(20)
        super().handle()
    def reply(self,data,cache="no-store",compress=False):
        body=rooms.encode(data).encode()
        # Explicit binary transport survives a tunnel without Content-Encoding.
        zipped=compress and len(body)>1250
        if zipped:body=gzip.compress(body,compresslevel=1)
        self.send_response(200)
        self.send_header('Content-Type','application/octet-stream' if zipped else 'application/json; charset=utf-8')
        self.send_header('Cache-Control',cache)
        self.send_header('Access-Control-Allow-Origin','*')
        self.send_header('X-Content-Type-Options','nosniff')
        self.send_header('Content-Length',str(len(body)))
        self.end_headers()
        if self.command!='HEAD':
            try:self.wfile.write(body)
            except ConnectionError:pass
    def do_POST(self):
        if urlsplit(self.path).path not in ('/haeon-craft/api/lobby','/api/lobby'):
            return self.send_error(404)
        compress=False
        try:
            size=int(self.headers.get('Content-Length',0))
            if not 0<size<=5*1024*1024:raise rooms.Problem('맵 파일은 5MB 이내로 준비해 주세요.')
            self.connection.settimeout(16)
            net=self.headers.get("X-Narae-Network","")
            if LOCAL or PORT!=8745 and os.environ.get("CRAFT_LOCAL_TEST"):net='local'
            message=json.loads(self.rfile.read(size))
            compress=isinstance(message,dict) and message.get('zip') is True and message.get('v')==2
            result=rooms.handle(message,net)
        except rooms.Problem as e:result=dict(error=str(e))
        except Exception as e:
            print('Lobby error',type(e).__name__,flush=True)
            result=dict(error='요청을 처리하지 못했습니다.')
        self.reply(result,compress=compress)
    def do_GET(self):
        path=urlsplit(self.path).path.removeprefix('/haeon-craft/')
        if path in ('','/','/haeon-craft'):name='index.html'
        else:name=path.removeprefix('/')
        if name=='api/device':
            return self.reply(dict(key=secrets.token_hex(32)),'private, max-age=31536000, immutable')
        if not re.fullmatch(r'index\.html|game-[0-9a-f]{12}\.(gz|bin)|story-[0-3]\.webp',name) or not (ROOT/name).is_file():
            self.send_error(404)
            return
        data=(ROOT/name).read_bytes()
        device=self.headers.get('X-Narae-Device','') if name=='index.html' and not LOCAL else ''
        testing=name=='index.html' and PORT!=8745 and os.environ.get('CRAFT_LOCAL_TEST')
        if testing:
            from http.cookies import SimpleCookie
            cookies=SimpleCookie(self.headers.get('Cookie',''))
            device=cookies['test_device'].value if 'test_device' in cookies else secrets.token_hex(32)
        if re.fullmatch('[a-fA-F0-9]{64}',device):
            data=data.replace(b'data-craft-session=""',b'data-craft-session="'+rooms.bootstrap(device).encode()+b'"',1)
        self.send_response(200)
        if testing:self.send_header('Set-Cookie','test_device='+device+'; HttpOnly; Path=/haeon-craft/; SameSite=Lax')
        self.send_header('Content-Type',FORMATS[name.split('.')[-1]])
        if os.environ.get('CRAFT_LOCAL_TEST') and name=='index.html':
            self.send_header('Content-Security-Policy','sandbox allow-scripts allow-forms allow-downloads allow-pointer-lock allow-orientation-lock')
        self.send_header('Content-Length',str(len(data)))
        self.send_header('Access-Control-Allow-Origin','*')
        self.send_header('X-Content-Type-Options','nosniff')
        self.send_header('Cache-Control','private, no-store' if name=='index.html' else 'public, max-age=604800, immutable')
        self.end_headers()
        if self.command!='HEAD':
            try:self.wfile.write(data)
            except ConnectionError:pass
    do_HEAD=do_GET
    def log_message(self,*args):pass

if __name__=='__main__':
    threading.Thread(target=rooms.cleanup,daemon=True).start()
    with ThreadingHTTPServer(('0.0.0.0' if LAN else '127.0.0.1',PORT),Handler) as server:
        print(f'Haeon Craft ready at http://127.0.0.1:{PORT}/haeon-craft/',flush=True)
        if LAN:print('LAN mode enabled. Use your PC private IPv4 address in place of 127.0.0.1.',flush=True)
        try:server.serve_forever()
        except KeyboardInterrupt:pass
