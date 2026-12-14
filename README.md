# NewSpotify3DS

**0.4.0 Alpha** per Nintendo 3DS e 2DS. Lettore locale con anteprima delle playlist Spotify. L'avvio mantiene il logo Nintendo e la schermata Spotify della 0.2.2. Premi A o tocca per saltare la seconda schermata.

- **Home** mostra i tre brani sintetizzati da 16 secondi, i recenti e le playlist Relax ed Energia.
- **Cerca** o **Y** apre la tastiera per titolo o genere locale. Conferma un campo vuoto per rivedere tutti i brani. **B** torna alla Home.
- **Libreria** raccoglie i preferiti. Tocca + o * oppure premi **X** per il brano corrente. Preferiti e recenti sono salvati in `/3ds/NewSpotify3DS/library.bin`.
- **Lettore** usa A per la pausa, L/R o la croce per cambiare brano. Tocca la barra inferiore durante la riproduzione per saltare a un punto. I brani si ripetono. START esce.
- **Wi-Fi** avvia Pair. Il programma PC della 0.3.0 non serve più.

## Collegare Spotify dal telefono

1. Apri Wi-Fi sul 3DS con data e ora corrette e una connessione Internet attiva. Attendi il codice di otto cifre.
2. Inquadra il QR sullo schermo superiore con il telefono Android o iPhone oppure apri [Pair](https://srv1397421.hstgr.cloud/pair/). Inserisci il codice entro cinque minuti. Usa solo il codice della tua console.
3. Autorizza Spotify nel browser. Premi **Y** sulla scheda Wi-Fi entro 90 secondi dalla conferma per ricevere i nomi delle prime tre playlist. Se il codice scade, tocca nuovamente Wi-Fi.

Il server legge solo i nomi delle playlist per questa anteprima. I risultati si cancellano al ritiro o scadono. Non sono inclusi streaming, login permanente o controllo remoto. Il servizio richiede un Client ID configurato e un account consentito dall’app Spotify. Per il test locale del server con risposte simulate esegui `node pair/test.mjs` con Node 20.

La 0.4.0 richiede una prova reale con console e account. [Ripristino 0.2.2 già testata](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/ab7fe20b4054441937758d9500345aa5ea921236/install/NewSpotify3DS.cia).

## Installazione con QR e FBI

Bastano la console con FBI e una connessione Internet. Puoi visualizzare questa pagina anche sul telefono.

1. Apri **FBI → Remote Install → Scan QR Code** sulla console.
2. Inquadra il codice qui sotto. Se necessario, tocca l’immagine per ingrandirla.
3. Controlla che il link punti a **raw.githubusercontent.com/F4uno00/NewSpotify3DS/** e conferma con **A**.
4. Attendi la conferma di FBI e torna al menu HOME.

![Installa NewSpotify3DS alpha con FBI](docs/FBI.png)

[Scarica direttamente NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/bdf1628549a64ce83decf5add86b2d58c6b1edce/install/NewSpotify3DS.cia)

Il QR punta alla versione alpha indicata in fondo alla pagina. Se FBI non riesce a scaricarla via HTTPS, usa la scheda SD oppure il trasferimento locale.

## Installazione senza QR tramite scheda SD

1. Sul PC scarica [NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/bdf1628549a64ce83decf5add86b2d58c6b1edce/install/NewSpotify3DS.cia).
2. Spegni la console, inserisci la SD o microSD nel PC e copia il file in **/cias/**. Crea la cartella se manca.
3. Espelli la scheda, reinseriscila nella console e accendila.
4. Apri **FBI → SD → cias → NewSpotify3DS.cia → Install CIA** e conferma con **A**.
5. Attendi la conferma di FBI e torna al menu HOME. Se compare un pacchetto regalo, aprilo.

## QR alternativo sulla rete locale

Su un PC Windows con Python 3 scarica [NewSpotify3DS-FBI.zip](install/NewSpotify3DS-FBI.zip) con **Download raw file** ed estrailo. Collega PC e console alla stessa rete fidata, avvia **Installa.cmd** e scansiona con FBI il QR che appare sul PC. Il server locale permette ai dispositivi in rete di scaricare il CIA e si chiude dopo un trasferimento. Per interromperlo premi **Ctrl+C**.

## Prova tramite Homebrew Launcher

Se appare ErrDisp, copia [NewSpotify3DS.3dsx](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/bdf1628549a64ce83decf5add86b2d58c6b1edce/install/NewSpotify3DS.3dsx) nella cartella /3ds/ della SD e avvialo da Homebrew Launcher. Verifica se appare la copertina di Aurora prima di premere A.

## Versione inclusa

Entrambi i download contengono il CIA della [build 49194311235](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49194311235). Per usare una build successiva, scarica l’artefatto da Actions ed estrai il nuovo CIA nella cartella di Installa.cmd al posto del precedente.

SHA-256 del CIA incluso: `b6fb59f12139354d984dbc5f6cb0d5d4a38f62eff906fc745be7086e3cc5ac19`.
