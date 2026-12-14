# NewSpotify3DS

**0.2.0 Alpha** — Lettore demo per Nintendo 3DS e 2DS. I tre brani di 16 secondi sono sintetizzati sulla console e riprodotti in loop. Accesso e streaming Spotify non sono ancora disponibili.

![Anteprima dei due schermi](docs/Anteprima.png)

Tocca un brano per avviarlo. Premi **A** o il pulsante centrale per riprodurre o mettere in pausa. Usa **L/R**, la croce direzionale o le frecce a schermo per cambiare brano. **START** chiude il lettore.

La versione 0.1.3 è stata avviata su console reale. La 0.2.0 è da provare. Se appare un errore DSP, annota il codice.

## Installazione con QR e FBI

Bastano la console con FBI e una connessione Internet. Puoi visualizzare questa pagina anche sul telefono.

1. Apri **FBI → Remote Install → Scan QR Code** sulla console.
2. Inquadra il codice qui sotto. Se necessario, tocca l’immagine per ingrandirla.
3. Controlla che il link punti a **raw.githubusercontent.com/F4uno00/NewSpotify3DS/** e conferma con **A**.
4. Attendi la conferma di FBI e torna al menu HOME.

![Installa NewSpotify3DS alpha con FBI](docs/FBI.png)

[Scarica direttamente NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/a1c8397f573e2b22759a3302e593567403d07d5e/install/NewSpotify3DS.cia)

Il QR punta alla versione alpha indicata in fondo alla pagina. Se FBI non riesce a scaricarla via HTTPS, usa la scheda SD oppure il trasferimento locale.

## Installazione senza QR tramite scheda SD

1. Sul PC scarica [NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/a1c8397f573e2b22759a3302e593567403d07d5e/install/NewSpotify3DS.cia).
2. Spegni la console, inserisci la SD o microSD nel PC e copia il file in **/cias/**. Crea la cartella se manca.
3. Espelli la scheda, reinseriscila nella console e accendila.
4. Apri **FBI → SD → cias → NewSpotify3DS.cia → Install CIA** e conferma con **A**.
5. Attendi la conferma di FBI e torna al menu HOME. Se compare un pacchetto regalo, aprilo.

## QR alternativo sulla rete locale

Su un PC Windows con Python 3 scarica [NewSpotify3DS-FBI.zip](install/NewSpotify3DS-FBI.zip) con **Download raw file** ed estrailo. Collega PC e console alla stessa rete fidata, avvia **Installa.cmd** e scansiona con FBI il QR che appare sul PC. Il server locale permette ai dispositivi in rete di scaricare il CIA e si chiude dopo un trasferimento. Per interromperlo premi **Ctrl+C**.

## Prova tramite Homebrew Launcher

Se appare ErrDisp, copia [NewSpotify3DS.3dsx](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/a1c8397f573e2b22759a3302e593567403d07d5e/install/NewSpotify3DS.3dsx) nella cartella /3ds/ della SD e avvialo da Homebrew Launcher. Verifica se appare la copertina di Aurora prima di premere A.

## Versione inclusa

Entrambi i download contengono il CIA della [build 49190676091](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49190676091). Per usare una build successiva, scarica l’artefatto da Actions ed estrai il nuovo CIA nella cartella di Installa.cmd al posto del precedente.

SHA-256 del CIA incluso: `3f9c0b1260bcd10d0ca9d3cc720033f5677cfe59ea8da1bc7dd92f063dd6960c`.
