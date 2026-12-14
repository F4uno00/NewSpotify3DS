# NewSpotify3DS

**0.4.1 Alpha** per Nintendo 3DS e 2DS. Sfoglia le playlist Spotify dal 3DS e ascolta i tre brani demo locali. La riproduzione di audio Spotify non è inclusa.

## Collegare Spotify dal telefono

1. Apri **Wi-Fi** sul 3DS con una connessione Internet attiva. Inquadra il QR con il telefono o apri [Pair](https://srv1397421.hstgr.cloud/pair/). Inserisci il codice entro cinque minuti e autorizza Spotify.
2. Premi **Y** in Wi-Fi entro 90 secondi dalla conferma. La demo va in pausa e si apre **Home** con le prime tre playlist. I nomi e le anteprime rimangono in memoria fino alla chiusura dell’app.
3. Tocca una playlist oppure selezionala con le frecce e premi **A**. Puoi vedere fino a 20 elementi con titolo e artista quando disponibili. Usa **L/R** per cambiare pagina e **B** per tornare alla lista. Alcuni caratteri non latini ed emoji vengono sostituiti.
4. **Libreria** mostra le playlist importate. **Cerca** o **Y** filtra i nomi delle playlist. Conferma una ricerca vuota per rivederle tutte. Per aggiornare i dati ripeti il pairing.

## Demo locale

Premi **X** dalla vista Spotify per tornare alla demo. Tocca Home per rivedere le playlist importate. Prima del pairing sono disponibili le funzioni locali della 0.4.0, inclusi ricerca, recenti e preferiti su SD. START esce.

La build 0.4.1 richiede una prova reale sulla console. [Ripristino 0.4.0](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/bdf1628549a64ce83decf5add86b2d58c6b1edce/install/NewSpotify3DS.cia). Per il test locale del server con risposte simulate esegui `node pair/test.mjs` con Node 20.

## Installazione con QR e FBI

Bastano la console con FBI e una connessione Internet. Puoi visualizzare questa pagina anche sul telefono.

1. Apri **FBI → Remote Install → Scan QR Code** sulla console.
2. Inquadra il codice qui sotto. Se necessario, tocca l’immagine per ingrandirla.
3. Controlla che il link punti a **raw.githubusercontent.com/F4uno00/NewSpotify3DS/** e conferma con **A**.
4. Attendi la conferma di FBI e torna al menu HOME.

![Installa NewSpotify3DS alpha con FBI](docs/FBI.png)

[Scarica direttamente NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/b5cb2111855a380cefc3a6447a7097f6ca94086f/install/NewSpotify3DS.cia)

Il QR punta alla versione alpha indicata in fondo alla pagina. Se FBI non riesce a scaricarla via HTTPS, usa la scheda SD oppure il trasferimento locale.

## Installazione senza QR tramite scheda SD

1. Sul PC scarica [NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/b5cb2111855a380cefc3a6447a7097f6ca94086f/install/NewSpotify3DS.cia).
2. Spegni la console, inserisci la SD o microSD nel PC e copia il file in **/cias/**. Crea la cartella se manca.
3. Espelli la scheda, reinseriscila nella console e accendila.
4. Apri **FBI → SD → cias → NewSpotify3DS.cia → Install CIA** e conferma con **A**.
5. Attendi la conferma di FBI e torna al menu HOME. Se compare un pacchetto regalo, aprilo.

## QR alternativo sulla rete locale

Su un PC Windows con Python 3 scarica [NewSpotify3DS-FBI.zip](install/NewSpotify3DS-FBI.zip) con **Download raw file** ed estrailo. Collega PC e console alla stessa rete fidata, avvia **Installa.cmd** e scansiona con FBI il QR che appare sul PC. Il server locale permette ai dispositivi in rete di scaricare il CIA e si chiude dopo un trasferimento. Per interromperlo premi **Ctrl+C**.

## Prova tramite Homebrew Launcher

Se appare ErrDisp, copia [NewSpotify3DS.3dsx](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/b5cb2111855a380cefc3a6447a7097f6ca94086f/install/NewSpotify3DS.3dsx) nella cartella /3ds/ della SD e avvialo da Homebrew Launcher. Verifica se appare la copertina di Aurora prima di premere A.

## Versione inclusa

Entrambi i download contengono il CIA della [build 49197064819](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49197064819). Per usare una build successiva, scarica l’artefatto da Actions ed estrai il nuovo CIA nella cartella di Installa.cmd al posto del precedente.

SHA-256 del CIA incluso: `309815049d412d186e2015a150134935aa040ac22ad8e145c75eeb9c4d7c991d`.
