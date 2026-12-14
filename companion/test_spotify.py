import io, unittest, threading, urllib.parse as url, http.client
from unittest.mock import patch
import spotify as s

class Test(unittest.TestCase):
    def test_return(self):
        self.assertEqual(s.validate(s.CALLBACK+'?state=s&code=ok','s'),'ok')
        for address in [s.CALLBACK+'?state=x&code=ok',s.CALLBACK+'?state=s&error=denied',
                        'https://example.org/callback?state=s&code=x']:
            with self.assertRaises(ValueError):
                s.validate(address,'s')
    def test_pc(self):
        def browser(link):
            q=url.parse_qs(url.urlsplit(link).query)
            self.assertEqual(q['code_challenge_method'],['S256'])
            self.assertNotIn('code_verifier',q)
            def callback():
                c=http.client.HTTPConnection('127.0.0.1',43831,timeout=3)
                c.request('GET','/callback?code=example&state='+q['state'][0])
                c.getresponse().read()
                c.close()
            threading.Thread(target=callback).start()
        with patch('builtins.input',return_value='1'), patch.object(s.webbrowser,'open',browser),patch.object(s.web,'urlopen',side_effect=[io.BytesIO(b'{"access_token":"mock"}'),io.BytesIO(b'{"items":[{"name":"Aurora"}]}')]):
            self.assertEqual(s.playlists(s.login('a'*32)),['Aurora'])
    def test_phone(self):
        def browser(local):
            c=http.client.HTTPConnection(url.urlsplit(local).netloc,timeout=5)
            c.request('GET','/')
            self.assertIn(b'data:image/png;base64',c.getresponse().read())
            c.close()
        with patch('builtins.input',return_value='2'),patch.object(s.webbrowser,'open',lambda link:threading.Thread(target=browser,args=(link,)).start()),patch.object(s.secrets,'token_urlsafe',side_effect=['state','v'*64]),patch.object(s,'getpass',return_value=s.CALLBACK+'?code=x&state=state'),patch.object(s.web,'urlopen',return_value=io.BytesIO(b'{"access_token":"mock"}')):
            self.assertEqual(s.login('a'*32),'mock')
    def test_packet(self):
        data=s.packet('123456',['Città','x'*90,'3','4'])
        self.assertEqual(len(data),107)
        self.assertEqual(data[:16],b'NS3:123456:Citta')
        self.assertEqual(data[43:75],b'x'*31+b'\0')
        self.assertEqual(data[75],51)
        self.assertEqual(len(s.packet('123456',[])),107)
        with self.assertRaises(ValueError):s.packet('bad',[])
if __name__=='__main__':unittest.main()
