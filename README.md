# NewSpotify3DS

Prototipo per Nintendo 3DS e 2DS. La build alpha è stata compilata con successo. L’avvio su console reale resta da verificare.

## Installazione con QR e FBI

Servono FBI sulla console e un PC Windows con Python 3. Collega entrambi alla stessa rete domestica fidata.

1. Accedi a GitHub sul PC, apri [NewSpotify3DS-FBI.zip](install/NewSpotify3DS-FBI.zip) e premi **Download raw file**.
2. Estrai tutto lo ZIP, avvia **Installa.cmd** e lascia aperta la finestra. Se Windows chiede l’accesso alla rete, autorizza solo le reti private.
3. Sulla console apri **FBI → Remote Install → Scan QR Code** e inquadra il QR mostrato dal PC.
4. Conferma con **A**, attendi il messaggio di installazione completata in FBI e torna al menu HOME.

### QR per la rete locale

Usa il QR qui sotto **solo se la finestra di Installa.cmd mostra esattamente** `http://192.168.1.60:8765/NewSpotify3DS.cia`. Se cambia l’indirizzo o la porta, usa il QR che si apre sul PC.

![QR FBI per il PC locale sulla porta 8765](docs/FBI.png)

Il QR punta al PC. FBI non può scaricare direttamente da questo repository privato. Mentre il programma è aperto, altri dispositivi sulla rete possono scaricare il CIA senza autenticazione. Il server si chiude dopo un trasferimento. Per riprovare riapri **Installa.cmd**. Per interrompere premi **Ctrl+C**.

## Installazione senza QR tramite scheda SD

1. Sul PC apri [NewSpotify3DS.cia](install/NewSpotify3DS.cia) e premi **Download raw file**.
2. Spegni la console, inserisci la SD o microSD nel PC e copia il file in **/cias/**. Crea la cartella se manca.
3. Espelli la scheda, reinseriscila nella console e accendila.
4. Apri **FBI → SD → cias → NewSpotify3DS.cia → Install CIA** e conferma con **A**.
5. Attendi la conferma di FBI e torna al menu HOME. Se compare un pacchetto regalo, aprilo.

## Versione inclusa

Entrambi i download contengono il CIA della [build 49186671430](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49186671430). Per usare una build successiva, scarica l’artefatto da Actions ed estrai il nuovo CIA nella cartella di Installa.cmd al posto del precedente.

SHA-256 del CIA incluso: `0dfa00ec0ea47e500c3f83e44209131e55d168bb5801f9e91078b3d685e2429c`.
