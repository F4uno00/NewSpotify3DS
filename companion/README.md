# Collegare Spotify alla 0.3.0

Usa un PC Windows con Python 3.10 o successivo e la stessa rete Wi-Fi privata del 3DS. Il pacchetto ZIP include Segno per creare il QR offline. Se usi i sorgenti, installa le dipendenze con `python -m pip install -r requirements.txt`.

1. Nel [Dashboard Spotify](https://developer.spotify.com/dashboard) apri le impostazioni della tua app e registra esattamente `http://127.0.0.1:43831/callback` tra i Redirect URI. Salva. Usa un account autorizzato per questa app.
2. Estrai lo ZIP sul PC, avvia **Spotify.cmd** e inserisci il **Client ID** pubblico. Se preferisci puoi impostare la variabile locale SPOTIFY_CLIENT_ID. Non usare il Client Secret.
3. Scegli una modalità di autorizzazione. L'accesso PKCE richiede solo il permesso di leggere le playlist private.
   - **1 · PC** apre il browser e riceve automaticamente la risposta sul PC per tre minuti. Se la pagina non si apre, verifica che la porta locale 43831 sia libera.
   - **2 · Telefono** mostra un QR nel browser del PC. Scansionalo dal telefono e autorizza su accounts.spotify.com. Il telefono tenta poi di aprire il proprio indirizzo 127.0.0.1 e può mostrare un errore di connessione. Copia subito l'indirizzo finale completo dalla barra, trasferiscilo privatamente al PC e incollalo nel campo nascosto del programma. Contiene un codice temporaneo. Non condividerlo in chat e cancella gli appunti dopo l'uso. Se il browser non mostra l'indirizzo completo, riparti con la modalità 1.
4. Sul 3DS tocca **Wi-Fi**. Inserisci sul PC l'IP e il PIN mostrati sulla console. Lascia la scheda aperta fino alla comparsa dei titoli. In caso di mancata ricezione, verifica che il router non isoli i dispositivi, tocca nuovamente Wi-Fi e ripeti con il nuovo PIN.

Il PC richiede le prime tre playlist tramite [Spotify Web API](https://developer.spotify.com/documentation/web-api/reference/get-a-list-of-current-users-playlists). Il programma non salva i token su disco. La console riceve soltanto il PIN e fino a tre titoli abbreviati a 31 caratteri ASCII via UDP 43830 in chiaro. Usa solo una rete fidata. Il PIN associa il pacchetto alla schermata aperta e non cifra i dati. Il ricevitore si chiude al primo pacchetto valido o lasciando la scheda. I titoli restano in RAM fino alla chiusura dell'app.

Questa anteprima mostra i titoli delle playlist. I comandi audio e la ricerca agiscono sul catalogo demo locale. Non sono inclusi streaming Spotify, controllo remoto o sincronizzazione dei preferiti.
