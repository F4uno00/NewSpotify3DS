"""Spotify PKCE on a trusted PC. Only three playlist labels leave the PC for the 3DS."""
import base64, hashlib, http.server, ipaddress, json, os, re, secrets
import socket, sys, time, unicodedata, urllib.parse as url, urllib.request as web
import webbrowser
from getpass import getpass
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / 'lib'))
CALLBACK = 'http://127.0.0.1:43831/callback'

def consent(client, state, verifier):
    digest = hashlib.sha256(verifier.encode()).digest()
    challenge = base64.urlsafe_b64encode(digest).rstrip(b'=').decode()
    return 'https://accounts.spotify.com/authorize?' + url.urlencode(dict(
        client_id=client, response_type='code', redirect_uri=CALLBACK,
        state=state, code_challenge_method='S256', code_challenge=challenge,
        scope='playlist-read-private'))

def validate(address, state):
    parsed = url.urlsplit(address)
    if parsed._replace(query='', fragment='').geturl() != CALLBACK:
        raise ValueError('Indirizzo di ritorno errato')
    data = url.parse_qs(parsed.query)
    if data.get('state') != [state] or len(data.get('code', [])) != 1:
        raise ValueError('Accesso annullato o sessione non valida')
    return data['code'][0]

class Callback(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass
    def do_GET(self):
        try:
            self.server.code = validate('http://127.0.0.1:43831'+self.path, self.server.state)
        except ValueError:
            self.send_error(400, 'Callback non valido')
            return
        self.send_response(200)
        self.send_header('Cache-Control','no-store')
        self.send_header('Referrer-Policy','no-referrer')
        self.end_headers()
        self.wfile.write(b'Torna al programma NewSpotify3DS sul PC. Puoi chiudere questa scheda.')

def login(client):
    state, verifier = secrets.token_urlsafe(24), secrets.token_urlsafe(64)
    link = consent(client, state, verifier)
    if input('1 Browser PC (automatico) / 2 QR telefono: ').strip()=='2':
        import segno
        import io
        image = io.BytesIO()
        segno.make_qr(link).save(image,kind='png',scale=6)
        html = '<img alt="Spotify" src="data:image/png;base64,'+base64.b64encode(image.getvalue()).decode()+'">'
        class QR(http.server.BaseHTTPRequestHandler):
            def do_GET(self):
                self.send_response(200)
                self.send_header('Cache-Control','no-store')
                self.send_header('Content-Type','text/html')
                self.end_headers()
                self.wfile.write(html.encode())
        with http.server.HTTPServer(('127.0.0.1',0), QR) as srv:
            srv.timeout=180
            webbrowser.open('http://127.0.0.1:%d/' % srv.server_port)
            srv.handle_request()
        print('Scansiona il QR, autorizza Spotify. Sul telefono la pagina 127.0.0.1 non si apre.')
        print('Trasferisci in privato l’indirizzo finale sul PC. Non condividerlo in chat.')
        code = validate(getpass('Incolla qui il ritorno completo (nascosto): ').strip(),state)
    else:
        with http.server.HTTPServer(('127.0.0.1',43831),Callback) as srv:
            srv.state, srv.code, srv.timeout = state, None, 1
            webbrowser.open(link)
            end=time.monotonic()+180
            while not srv.code and time.monotonic()<end:
                srv.handle_request()
            if not srv.code:
                raise TimeoutError
            code=srv.code
    form=url.urlencode(dict(client_id=client,grant_type='authorization_code',
        code=code,redirect_uri=CALLBACK,code_verifier=verifier)).encode()
    with web.urlopen('https://accounts.spotify.com/api/token',form,timeout=15) as result:
        return json.load(result)['access_token']

def playlists(token):
    request=web.Request('https://api.spotify.com/v1/me/playlists?limit=3',
                        headers={'Authorization':'Bearer '+token})
    with web.urlopen(request,timeout=15) as result:
        return [p['name'] for p in json.load(result)['items'] if p]

def packet(pin,names):
    if not re.fullmatch('[0-9]{6}',pin):
        raise ValueError('PIN non valido')
    data=('NS3:'+pin+':').encode()
    for title in ((names or ['Nessuna playlist'])+['',''])[:3]:
        plain=unicodedata.normalize('NFKD',title).encode('ascii','ignore')
        label=re.sub(b'[^ -~]',b' ',plain)[:31] or (b'Playlist' if title else b'')
        data+=label.ljust(32,b'\0')
    return data

def main():
    client=os.getenv('SPOTIFY_CLIENT_ID') or input('Client ID pubblico: ').strip()
    if not re.fullmatch('[a-zA-Z0-9]{32}',client):
        raise ValueError('Controlla il Client ID')
    names=playlists(login(client))
    print('Accesso riuscito. In Wi-Fi sul 3DS controlla IP e PIN.')
    ip=ipaddress.IPv4Address(input('IP del 3DS: ').strip())
    if not any(ip in ipaddress.ip_network(n) for n in ('192.168.0.0/16','10.0.0.0/8','172.16.0.0/12')):
        raise ValueError('Usa un indirizzo della rete locale privata')
    msg=packet(input('PIN: ').strip(),names)
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        for _ in range(3):
            sock.sendto(msg,(str(ip),43830))
            time.sleep(.15)
    print('Invio completato. Verifica i titoli sul 3DS.')

if __name__=='__main__':
    try:
        main()
    except web.HTTPError as ex:
        print('Spotify HTTP',ex.code,'- controlla app, account autorizzato e permessi.')
    except (OSError,ValueError,KeyError,ImportError):
        print('Connessione non completata. Verifica Client ID, redirect, rete e Segno.')
