# NewSpotify3DS

**0.6.0 Alpha** per Nintendo 3DS e 2DS. App indipendente per sfogliare la libreria e controllare Spotify Connect. L’audio Spotify esce dal dispositivo scelto. Gli altoparlanti della console riproducono soltanto la demo locale.

## Primo accesso e aggiornamento dalla 0.5.0

1. Installa il CIA con FBI. Verifica Wi-Fi, data e ora. Se compare **Nuovi permessi**, premi **X** per sostituire la vecchia sessione. Spotify deve autorizzare la lettura di libreria e ascolti recenti.
2. Scansiona con il telefono il QR sullo schermo superiore o apri [Pair](https://srv1397421.hstgr.cloud/pair/). Inserisci il codice di otto cifre entro cinque minuti e autorizza Spotify.
3. Premi **Y** sul 3DS entro 90 secondi dalla conferma. La console verifica la sessione online agli avvii successivi. Per un errore temporaneo riprova con **A**.

Il server conserva i token Spotify cifrati. La chiave della sessione si trova in `/3ds/NewSpotify3DS/session.bin` sulla SD. Non condividere il file o copie della SD. Per cancellare la sessione scegli **Profilo → Disconnetti** e conferma con A mentre sei online. In caso di smarrimento revoca l’accesso dalle [app del tuo account Spotify](https://www.spotify.com/account/apps/). Il server elimina le sessioni non rinnovate da oltre 30 giorni.

## Home e ricerca

Tocca **Recenti**, **Playlist**, **Preferiti** o **Album** sotto la barra principale. Recenti mostra fino a 50 ascolti. Preferiti mostra i brani salvati su Spotify. Seleziona un elemento per vedere la copertina, poi premi A per aprire la raccolta o avviare un singolo brano. Alcuni caratteri non latini ed emoji vengono sostituiti. Il server conserva in RAM fino a 80 copertine ridimensionate per dieci minuti.

## Spotify Connect

Apri Spotify su un telefono, computer o altro dispositivo compatibile. Avvia un brano, poi apri **Connect → Scegli dispositivo** sulla console. Seleziona la destinazione e premi **A**. I controlli richiedono [Spotify Premium](https://developer.spotify.com/personal/documentation/web-api/reference/start-a-users-playback) e dipendono dai comandi supportati dal dispositivo.

- Tocca la barra di avanzamento per spostarti nel brano. Il tempo avanza localmente e la schermata Connect richiede lo stato a Spotify ogni 15 secondi quando è aperta e inattiva. Tocca **Aggiorna** per rileggerlo subito.
- Tocca la barra del volume per impostare il livello sul dispositivo scelto, se disponibile.
- **Casuale** attiva o disattiva lo shuffle. **Ripeti** alterna disattivato, intera coda e brano singolo.
- Se il servizio limita le richieste, attendi prima di riprovare. La lettura dello stato e il caricamento delle pagine possono rallentare su reti lente.

## Comandi

| Tasto | Azione |
|---|---|
| L / R | Cambia scheda tra Home, Cerca, Connect e Profilo |
| ZL / ZR | Brano precedente o successivo, anche nella demo |
| Su / giù | Seleziona un elemento |
| Sinistra / destra | Pagina precedente o successiva |
| A / B | Apri o riproduci / torna indietro |
| Y | Cerca online per titolo o artista |
| X | Mostra il QR del contenuto selezionato, se disponibile |
| SELECT | Passa alla demo locale o torna a Spotify |
| START | Esci mantenendo la sessione |

[Versione 0.5.0 provata su console](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/4c946310a86ba6c18fae86f5ce8ae07bae6ad23f/install/NewSpotify3DS.cia) · [Test automatici con risposte simulate](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49200328136)

## Installazione con QR e FBI

Bastano la console con FBI e una connessione Internet. Puoi visualizzare questa pagina anche sul telefono.

1. Apri **FBI → Remote Install → Scan QR Code** sulla console.
2. Inquadra il codice qui sotto. Se necessario, tocca l’immagine per ingrandirla.
3. Controlla che il link punti a **raw.githubusercontent.com/F4uno00/NewSpotify3DS/** e conferma con **A**.
4. Attendi la conferma di FBI e torna al menu HOME.

![Installa NewSpotify3DS alpha con FBI](docs/FBI.png)

[Scarica direttamente NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/bd83e9cdbf62b1747c4ffc4a506e4f3ccf4fb321/install/NewSpotify3DS.cia)

Il QR punta alla versione alpha indicata in fondo alla pagina. Se FBI non riesce a scaricarla via HTTPS, usa la scheda SD oppure il trasferimento locale.

## Installazione senza QR tramite scheda SD

1. Sul PC scarica [NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/bd83e9cdbf62b1747c4ffc4a506e4f3ccf4fb321/install/NewSpotify3DS.cia).
2. Spegni la console, inserisci la SD o microSD nel PC e copia il file in **/cias/**. Crea la cartella se manca.
3. Espelli la scheda, reinseriscila nella console e accendila.
4. Apri **FBI → SD → cias → NewSpotify3DS.cia → Install CIA** e conferma con **A**.
5. Attendi la conferma di FBI e torna al menu HOME. Se compare un pacchetto regalo, aprilo.

## QR alternativo sulla rete locale

Su un PC Windows con Python 3 scarica [NewSpotify3DS-FBI.zip](install/NewSpotify3DS-FBI.zip) con **Download raw file** ed estrailo. Collega PC e console alla stessa rete fidata, avvia **Installa.cmd** e scansiona con FBI il QR che appare sul PC. Il server locale permette ai dispositivi in rete di scaricare il CIA e si chiude dopo un trasferimento. Per interromperlo premi **Ctrl+C**.

## Prova tramite Homebrew Launcher

Se appare ErrDisp, copia [NewSpotify3DS.3dsx](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/bd83e9cdbf62b1747c4ffc4a506e4f3ccf4fb321/install/NewSpotify3DS.3dsx) nella cartella /3ds/ della SD e avvialo da Homebrew Launcher. Verifica se appare il login o la libreria con sessione valida.

## Versione inclusa

Entrambi i download contengono il CIA della [build 49200328022](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49200328022). Per usare una build successiva, scarica l’artefatto da Actions ed estrai il nuovo CIA nella cartella di Installa.cmd al posto del precedente.

SHA-256 del CIA incluso: `5e08f1c665aaa6958d5d22b14a1918521a14f5db6d74a3a0c6324e08549ba4fb`.
