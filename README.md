# NewSpotify3DS

**0.5.0 Alpha** per Nintendo 3DS e 2DS. App indipendente per consultare Spotify e controllare il dispositivo Spotify attivo. Lo streaming rimane sul dispositivo collegato. Solo i brani della demo locale si sentono sul 3DS.

## Accesso obbligatorio

1. Installa la versione aggiornata con il QR FBI sotto. Avvia il lettore con data, ora e rete Wi-Fi funzionanti.
2. Al primo avvio inquadra il QR sullo schermo superiore con il telefono Android o iPhone. In alternativa apri [Pair](https://srv1397421.hstgr.cloud/pair/). Inserisci il codice di otto cifre della tua console entro cinque minuti e autorizza i permessi richiesti da Spotify.
3. Premi **Y** entro 90 secondi dalla conferma. La 0.5.0 richiede un nuovo accesso anche a chi aveva associato la 0.4.1.
4. Agli avvii successivi l’app verifica la sessione online. In caso di errore di rete riprova con **A**. Con **X** richiedi un nuovo codice.

Il server conserva i token Spotify cifrati. La chiave della sessione si trova in `/3ds/NewSpotify3DS/session.bin` sulla SD. Non condividere il file o copie della SD. Per cancellare la sessione scegli **Profilo → Disconnetti** e conferma con A mentre sei online. In caso di smarrimento revoca l’accesso dalle [app del tuo account Spotify](https://www.spotify.com/account/apps/). Il server elimina le sessioni non rinnovate da oltre 30 giorni. Spotify può richiedere prima una nuova autorizzazione.

## Comandi

| Comando | Azione |
|---|---|
| L / R | Scheda precedente o successiva tra Playlist, Cerca, Connect e Profilo |
| ZL / ZR | Brano precedente o successivo sul dispositivo Spotify attivo |
| Su / giù | Seleziona un elemento e mostra la copertina, se disponibile |
| Sinistra / destra | Pagina precedente o successiva, tre elementi per volta |
| A / B | Apri una playlist o avvia un brano / torna alle playlist |
| Y | Cerca brani online per titolo o artista |
| X | Mostra o nasconde il QR Spotify dell’elemento selezionato, se disponibile |
| SELECT | Passa alla demo locale o torna alla vista Spotify |
| START | Esci mantenendo la sessione |

Per il controllo remoto avvia Spotify su un telefono, PC o altro dispositivo compatibile e avvia un brano. Serve [Spotify Premium per avviare la riproduzione tramite Web API](https://developer.spotify.com/documentation/web-api/reference/start-a-users-playback). I pulsanti in basso funzionano anche senza ZL e ZR. La scheda Connect mostra il brano e il dispositivo attivo. Tocca Aggiorna per rileggere lo stato.

Le playlist e i brani si caricano pagina per pagina nei limiti dell’API. Copertine, foto profilo e metadati dipendono dai dati disponibili. Alcuni caratteri non latini ed emoji vengono sostituiti. La demo conserva preferiti e recenti locali. La riproduzione dei risultati online invia un comando per il singolo brano al dispositivo attivo.

[Versione 0.4.1 già provata su console](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/b5cb2111855a380cefc3a6447a7097f6ca94086f/install/NewSpotify3DS.cia) · [Test di regressione](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49198956376)

## Installazione con QR e FBI

Bastano la console con FBI e una connessione Internet. Puoi visualizzare questa pagina anche sul telefono.

1. Apri **FBI → Remote Install → Scan QR Code** sulla console.
2. Inquadra il codice qui sotto. Se necessario, tocca l’immagine per ingrandirla.
3. Controlla che il link punti a **raw.githubusercontent.com/F4uno00/NewSpotify3DS/** e conferma con **A**.
4. Attendi la conferma di FBI e torna al menu HOME.

![Installa NewSpotify3DS alpha con FBI](docs/FBI.png)

[Scarica direttamente NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/4c946310a86ba6c18fae86f5ce8ae07bae6ad23f/install/NewSpotify3DS.cia)

Il QR punta alla versione alpha indicata in fondo alla pagina. Se FBI non riesce a scaricarla via HTTPS, usa la scheda SD oppure il trasferimento locale.

## Installazione senza QR tramite scheda SD

1. Sul PC scarica [NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/4c946310a86ba6c18fae86f5ce8ae07bae6ad23f/install/NewSpotify3DS.cia).
2. Spegni la console, inserisci la SD o microSD nel PC e copia il file in **/cias/**. Crea la cartella se manca.
3. Espelli la scheda, reinseriscila nella console e accendila.
4. Apri **FBI → SD → cias → NewSpotify3DS.cia → Install CIA** e conferma con **A**.
5. Attendi la conferma di FBI e torna al menu HOME. Se compare un pacchetto regalo, aprilo.

## QR alternativo sulla rete locale

Su un PC Windows con Python 3 scarica [NewSpotify3DS-FBI.zip](install/NewSpotify3DS-FBI.zip) con **Download raw file** ed estrailo. Collega PC e console alla stessa rete fidata, avvia **Installa.cmd** e scansiona con FBI il QR che appare sul PC. Il server locale permette ai dispositivi in rete di scaricare il CIA e si chiude dopo un trasferimento. Per interromperlo premi **Ctrl+C**.

## Prova tramite Homebrew Launcher

Se appare ErrDisp, copia [NewSpotify3DS.3dsx](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/4c946310a86ba6c18fae86f5ce8ae07bae6ad23f/install/NewSpotify3DS.3dsx) nella cartella /3ds/ della SD e avvialo da Homebrew Launcher. Verifica se appare il login o la libreria con sessione valida.

## Versione inclusa

Entrambi i download contengono il CIA della [build 49198956296](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49198956296). Per usare una build successiva, scarica l’artefatto da Actions ed estrai il nuovo CIA nella cartella di Installa.cmd al posto del precedente.

SHA-256 del CIA incluso: `4cb03be169db9ea653de8c4c2b4b43f5564527a22f8ab85d60c2eb8bd8e4b9f2`.
