# NewSpotify3DS

**0.2.2 Alpha** — Lettore demo per Nintendo 3DS e 2DS. I tre brani di 16 secondi sono sintetizzati sulla console e riprodotti in loop. Accesso e streaming Spotify non sono ancora disponibili.

![Anteprima dei due schermi](docs/Anteprima.png)

Tocca un brano per avviarlo. Premi **A** o il pulsante centrale per riprodurre o mettere in pausa. Usa **L/R**, la croce direzionale o le frecce a schermo per cambiare brano. **START** chiude il lettore.

Il CIA 0.2.2 usa il logo Nintendo 3DS di makerom. Il lettore mostra il logo Spotify per circa 1,5 secondi. Premi A o tocca lo schermo per saltarlo. Il formato 3DSX avvia direttamente il lettore con la schermata Spotify.

![Avvio del lettore](docs/Avvio.png)

La 0.2.2 richiede ancora una prova su console. [Scarica il CIA 0.2.1 già provato](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/9707fd247202e5a120bfbf22c1f5bf3670aff7cf/install/NewSpotify3DS.cia). Evita la 0.2.0 per il crash del menu HOME.

## Installazione con QR e FBI

Bastano la console con FBI e una connessione Internet. Puoi visualizzare questa pagina anche sul telefono.

1. Apri **FBI → Remote Install → Scan QR Code** sulla console.
2. Inquadra il codice qui sotto. Se necessario, tocca l’immagine per ingrandirla.
3. Controlla che il link punti a **raw.githubusercontent.com/F4uno00/NewSpotify3DS/** e conferma con **A**.
4. Attendi la conferma di FBI e torna al menu HOME.

![Installa NewSpotify3DS alpha con FBI](docs/FBI.png)

[Scarica direttamente NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/ab7fe20b4054441937758d9500345aa5ea921236/install/NewSpotify3DS.cia)

Il QR punta alla versione alpha indicata in fondo alla pagina. Se FBI non riesce a scaricarla via HTTPS, usa la scheda SD oppure il trasferimento locale.

## Installazione senza QR tramite scheda SD

1. Sul PC scarica [NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/ab7fe20b4054441937758d9500345aa5ea921236/install/NewSpotify3DS.cia).
2. Spegni la console, inserisci la SD o microSD nel PC e copia il file in **/cias/**. Crea la cartella se manca.
3. Espelli la scheda, reinseriscila nella console e accendila.
4. Apri **FBI → SD → cias → NewSpotify3DS.cia → Install CIA** e conferma con **A**.
5. Attendi la conferma di FBI e torna al menu HOME. Se compare un pacchetto regalo, aprilo.

## QR alternativo sulla rete locale

Su un PC Windows con Python 3 scarica [NewSpotify3DS-FBI.zip](install/NewSpotify3DS-FBI.zip) con **Download raw file** ed estrailo. Collega PC e console alla stessa rete fidata, avvia **Installa.cmd** e scansiona con FBI il QR che appare sul PC. Il server locale permette ai dispositivi in rete di scaricare il CIA e si chiude dopo un trasferimento. Per interromperlo premi **Ctrl+C**.

## Prova tramite Homebrew Launcher

Se appare ErrDisp, copia [NewSpotify3DS.3dsx](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/ab7fe20b4054441937758d9500345aa5ea921236/install/NewSpotify3DS.3dsx) nella cartella /3ds/ della SD e avvialo da Homebrew Launcher. Verifica se appare la copertina di Aurora prima di premere A.

## Versione inclusa

Entrambi i download contengono il CIA della [build 49191775646](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49191775646). Per usare una build successiva, scarica l’artefatto da Actions ed estrai il nuovo CIA nella cartella di Installa.cmd al posto del precedente.

SHA-256 del CIA incluso: `055d354b5d65dd0fa3fa1613dc6cda0f7c865b6fddb3ce889d7a990ad27b4df9`.

