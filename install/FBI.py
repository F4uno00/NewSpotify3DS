import http.server, ipaddress, socket, sys, pathlib, os
root = pathlib.Path(__file__).resolve().parent
sys.path.insert(0,str(root/'lib'))
import segno
cia = root/'NewSpotify3DS.cia'
data = cia.read_bytes()
with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as s:
    s.connect(('192.0.2.1',80))
    ip = sys.argv[1] if len(sys.argv)>1 else s.getsockname()[0]
assert ipaddress.IPv4Address(ip).is_private
class Handler(http.server.BaseHTTPRequestHandler):
    def do_HEAD(self):
        if self.path != '/'+cia.name:
            self.send_error(404)
            return False
        self.send_response(200)
        self.send_header('Content-Type','application/octet-stream')
        self.send_header('Content-Length',str(len(data)))
        self.end_headers()
        return True
    def do_GET(self):
        if self.do_HEAD():
            self.wfile.write(data)
            self.wfile.flush()
            print('Trasferimento terminato. Verifica FBI.')
            self.server.done=True
try:
    listener = http.server.HTTPServer((ip,8765),Handler)
except OSError:
    listener = http.server.HTTPServer((ip,0),Handler)
with listener as server:
    url=f'http://{ip}:{server.server_port}/{cia.name}'
    qr=root/'FBI.png'
    segno.make_qr(url).save(str(qr),scale=10)
    print(url,'FBI > Remote Install > Scan QR Code. Ctrl+C per fermare.')
    os.startfile(qr)
    server.done=False
    while not server.done:
        server.handle_request()

