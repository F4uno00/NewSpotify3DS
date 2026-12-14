# NewSpotify3DS

**1.9.0** per Nintendo 3DS e 2DS. App indipendente per ascoltare Spotify Premium sulla console tramite Hostinger, controllare Spotify Connect e riprodurre gli MP3 della SD.

## Aggiornamento dalla 1.8.0

Nel CIA apri **SELECT → Impostazioni → Versione → Verifica → Installa CIA**. Usa Y per cambiare categoria. Controlla che appaia **1.9.0**, conferma con A e attendi la chiusura dell’app prima di riaprirla dal menu HOME. In alternativa usa il [QR FBI](#installazione-con-qr-e-fbi) o [scarica il CIA](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/b44f62bcb9e996b498edf652b381b48ac4f8deae/install/NewSpotify3DS.cia).

Se la 1.8.0 riproduceva già Spotify, conserva la sessione. Se appare 428, apri **Profilo → Disconnetti** e rifai il pairing per autorizzare il lettore web con i permessi streaming ed email.

## Novità della 1.9.0

- **B** riduce il lettore. Sfoglia Home e Cerca mentre ascolti, poi tocca il titolo o la copertina nella barra inferiore per tornare al lettore. **Stop** interrompe la riproduzione.
- **Mix** mescola la lista. **Repeat** passa da OFF al singolo brano e poi a tutta la lista. Regola il volume toccando la barra Vol o con su e giù.
- **X** mostra il testo sincronizzato se hai un file LRC autorizzato in `/3ds/NewSpotify3DS/lyrics/ID_BRANO.lrc`. Per parole singole usa Enhanced LRC.
- **SELECT → Prepara brano** aggiunge la selezione alla coda locale. Aprila con **Y** dal lettore. L/R sposta, X elimina, Y mescola, A avvia la selezione. I brani preparati hanno precedenza sulla lista quando passi al successivo. Repeat 1 continua a ripetere il brano corrente fino al cambio manuale.
- Alla riapertura, tocca **Riprendi** per continuare l’ultimo brano. Il file `last-track.bin` sulla SD contiene ID, posizione e impronta della sessione. Il salvataggio avviene ogni 30 secondi, alla pausa e all’uscita. La coda e il contesto della playlist valgono solo per la sessione corrente. Il passaggio agli MP3 o alla demo ferma lo streaming.
- In modalità Eco il lettore aggiorna lo schermo meno spesso. Durante lo streaming la sincronizzazione periodica del mini-player Connect è sospesa.

### Ripristino della 1.8.0

Conserva il [CIA 1.8.0 provato sulla console](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/dc9acebfc0bec7a9ffee668e32cb62fd1eda2a4f/install/NewSpotify3DS.cia) o il suo [QR FBI](docs/FBI-180.png). È disponibile anche il [3DSX](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/dc9acebfc0bec7a9ffee668e32cb62fd1eda2a4f/install/NewSpotify3DS.3dsx).

## Audio sulla console

1. Apri **Per te**, **Cerca**, un album o una playlist. Seleziona un brano con le frecce e premi **A**, oppure tocca **3DS** nella riga. La riproduzione prosegue in ordine fino alla fine della lista, anche oltre le prime tre righe.
2. Usa **A** per mettere in pausa o riprendere, **ZL/ZR** per cambiare brano e **B** per ridurre il lettore. Su console senza ZL/ZR usa i pulsanti touch. Tocca la barra per spostarti se è disponibile la durata. Pausa e spostamento riaprono il flusso dal punto scelto, con una breve attesa possibile.
3. Per ascoltare a console chiusa attiva **SELECT → Impostazioni → R → Audio chiuso**. L’opzione è condivisa con gli MP3 e aumenta il consumo di batteria.
4. Per comandare un dispositivo esterno usa la scheda **Connect**. Se è in corso un ascolto sul 3DS, la barra rimane dedicata alla console.

Il lettore web Spotify sul VPS invia audio stereo via HTTPS. Occorrono Premium e Wi-Fi continuo. Il PC può rimanere spento. Il servizio gestisce un ascolto alla volta, può riutilizzare il lettore per 15 secondi tra brani della stessa sessione e prova a riconnettersi fino a due volte dopo un’interruzione. Il cambio brano può richiedere un breve caricamento. I brani non vengono salvati sulla SD.

Se compare un errore, annota codice, PCM e Peak. Premi Y per il tono locale, poi B per tornare alla lista. Il codice 424 indica che il lettore web non è pronto, 403 indica un rifiuto di Spotify e 429 un servizio occupato o un limite di richieste.

### Ripristino della 1.7.2

La [1.7.2 provata su console](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/9263f760c9a48784511395404d3a5a93cf47b96c/install/beta/NewSpotify3DS.cia) rimane disponibile con il suo [QR FBI](docs/FBI-beta.png) e il [3DSX](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/9263f760c9a48784511395404d3a5a93cf47b96c/install/beta/NewSpotify3DS.3dsx). In questa versione usa Audio 3DS per un brano alla volta.

## Novità della 1.7.0

- **Home** evidenzia categorie e selezione. Scorri velocemente per avanzare fino a tre righe extra e tocca per fermarti. L’inerzia richiede animazioni attive e modalità Eco disattivata.
- **Mini-player**. Quando lo streaming locale è inattivo, tocca il titolo sulla barra per aprire Connect. Toccalo di nuovo o premi B per ridurla.
- **Coda locale**. Y mescola i brani preparati. ZR invia a Spotify solo il brano selezionato. A riproduce il brano selezionato sulla console. Il riordino vale per la coda locale.
- **Karaoke**. Premi L nel lettore MP3 o in Testi Connect per attivare o chiudere il testo a schermo intero. I file Enhanced LRC evidenziano anche la parola corrente.
- **Microfono**. Dopo la registrazione controlla il livello e premi X per scartare la prova e tornare alla registrazione. Il guadagno dei segnali deboli viene regolato localmente prima dell’invio confermato.
- **Timer**. In MP3 premi Y. Per Connect apri Impostazioni, premi R e scegli Timer. Regola i minuti con le frecce o il touch, oppure usa L/R per le durate predefinite. A conferma, B annulla e X disattiva.
- **Avvio**. La nuova animazione si può saltare con A o con un tocco. Tieni premuto B per entrare negli MP3 offline.

## Funzioni della 1.6.0

- **Per te** alterna gli artisti tra i brani salvati che mancano dagli ascolti recenti. Apri un artista dai risultati per vedere foto, anno, tipo di uscita e numero di tracce, se disponibili.
- **MP3 → X** apre cinque bande con regolazione da −6 a +6 dB. L/R cambia preset. **MP3 → SELECT** mostra i minuti ascoltati oggi e negli ultimi sette giorni secondo la data della console. I totali degli MP3 rimangono sulla SD.
- **Testi** mostra in verde sotto la riga la parola attiva se il file Enhanced LRC contiene marcatori come `[00:04.00]<00:04.00>Seconda <00:06.00>frase`. Con i normali LRC rimane la sincronizzazione per riga.
- **Impostazioni → R** mostra un’anteprima dei colori personalizzati. La cache usa una pagina in meno e la modalità Eco riduce la frequenza di ridisegno.

### Copertine sulla SD

Per provare il download metti [Orbita110.mp3](docs/Orbita110.mp3) in `/music/`. Dopo il login selezionalo negli MP3, premi **SELECT**, poi **X**. Hostinger riceve solo l’impronta SHA-256 dei primi 64 KiB e restituisce la copertina se presente nel catalogo autorizzato. Il file rimane accanto al brano anche offline. Per vederlo durante la riproduzione disattiva il visualizzatore e i testi. I file locali già presenti vengono conservati.

Per usare una tua immagine, installa Pillow sul PC ed esegui `python tools/cover.py foto.jpg titolo.rgb`. Copia il risultato accanto a `titolo.mp3` oppure crea `/3ds/NewSpotify3DS/covers/` e salva il file come `ID_PLAYLIST.rgb` usando i 22 caratteri dell’ID Spotify. Riapri la playlist nella lista. La modifica resta sul 3DS.

## Funzioni della 1.5.0

- **Home e copertine**. La lista usa riquadri arrotondati. Il mini player mostra la copertina quando disponibile e la posizione. Tocca il tempo in Connect oppure premi X dentro un album per ingrandire la copertina fino a 240 × 240 pixel. B torna alla vista normale.
- **Ricerca vocale sperimentale**. Dopo il login apri Cerca con R e tocca Mic. Premi A per registrare fino a cinque secondi, A per fermarti, poi A per inviare a Hostinger oppure B per cancellare. L’app usa il modello italiano o inglese in base alla lingua. Controlla il testo nella tastiera e conferma per cercare su Spotify. L’audio viene elaborato sul VPS con Vosk. Il servizio non salva registrazioni. La ricerca confermata segue le normali impostazioni della cronologia.
- **Mix MP3**. Seleziona un brano e premi SELECT nel lettore. L/R scelgono il mix di destinazione. Usa **Mix +/-** per aggiungere o togliere il brano. Il primo pulsante alterna Tutti e i tre mix. Cambiare raccolta ferma la riproduzione. I file sono `/music/NewSpotify3DS-Mix1.m3u`, Mix2 e Mix3. Sono gestiti dall’app e contengono nomi di MP3 della stessa cartella.
- **Riproduzione**. Nel menu Mix attiva Casuale oppure scegli la ripetizione del brano o della lista. Casuale continua a scegliere un brano diverso quando possibile. La ripetizione del singolo ha la precedenza a fine brano.
- **Riprendi**. Il lettore salva nome e posizione in `/music/.newspotify3ds-resume` ogni 30 secondi circa, in pausa e all’uscita. Apri SELECT → Riprendi nella raccolta contenente il file. A nel normale lettore avvia il brano dall’inizio.
- **Impostazioni**. Tocca Aspetto, Generale o Versione oppure premi Y per passare alla categoria successiva. L apre Home e R apre Extra. In Extra, Y seleziona il colore di accento, sfondo, testo o testo secondario. Regola i cursori RGB. X ripristina i colori predefiniti. La modalità Notte ha la precedenza.

## Altri comandi

- **MP3 offline**. Tieni premuto **B** durante la schermata iniziale per saltare le richieste di rete, oppure premi B nella schermata di login. Usa la cartella `/music/` sulla SD. B nel lettore torna al login, START chiude l’app. La sessione già salvata rimane sulla SD.
- **Visualizzatore**. R alterna le barre animate del segnale MP3 e la vista dei testi locali. X apre l’equalizzatore. L/R cambiano preset tra Flat, Bass Boost, Rock, Pop e Jazz. A azzera le regolazioni.
- **Ordine Home**. Apri SELECT → Impostazioni → L. Scegli una sezione con su/giù e spostala con sinistra/destra. X ripristina l’ordine iniziale. B torna alle impostazioni.
- **Playlist**. Seleziona una playlist o aprila. In SELECT → Playlist scegli In ordine o Casuale. Il comando cambia la modalità casuale del dispositivo Spotify attivo e avvia la playlist. Richiede Premium. Spotify può applicare i due comandi in tempi diversi.
- **Cuore**. Toccalo per salvare il brano nei preferiti Spotify. Il cuore è un pulsante di aggiunta. Per rimuovere un preferito usa SELECT → Togli dai preferiti.
- **Dispositivi**. In Connect apri Dispositivi. A trasferisce la sessione, X trasferisce e avvia la musica. Aggiorna ricarica l’elenco, B torna a Connect. La lista indica tipo, dispositivo attivo e volume quando disponibili.
- **Ricerca**. Premi Y e seleziona una ricerca recente. Destra apre il testo modificabile, SELECT elimina la singola voce e X cancella la cronologia.

## Navigazione

- **Circle Pad** in Home. Inclinalo in verticale per scorrere e spingilo più a fondo per accelerare. Spostalo a sinistra o destra per cambiare categoria. Riportalo al centro prima di cambiare direzione.
- La barra laterale indica la posizione nella lista. La console salva sulla SD l’ultima categoria scelta e la riapre dalla prima riga quando torni in Home o riavvii l’app.
- Le copertine nella vista standard passano da 112 a 140 pixel per lato. I titoli lunghi scorrono sullo schermo superiore dopo una breve pausa. Puoi disattivare il movimento in **Impostazioni → Animazioni**.
- La Home carica fino a sei elementi per richiesta e tiene pronte fino a tre righe successive. Il precaricamento riguarda solo dati e immagini. **Eco** mantiene gruppi da tre e sospende le animazioni. La prima richiesta può essere più lenta su reti deboli.

- **Sinistra e destra** in Home con l’ordine iniziale passano tra Per te, Fisse, Recenti, Playlist, Like e Album. Da Album puoi tornare a Per te con destra.
- **Su e giù** scorrono una riga alla volta. Tieni premuto per continuare oppure trascina la lista con lo stilo. Le righe successive vengono caricate automaticamente, con una possibile breve attesa sulla rete.
- Tocca una riga per selezionarla, poi **Play** o **Apri** per attivarla. Tocca di nuovo la categoria attiva per aggiornare la lista e tornare all’inizio.
- In **Connect** trascina la posizione o il volume e solleva lo stilo per applicare il valore.
- **Profilo** mostra la foto se disponibile, i conteggi di Like e playlist restituiti da Spotify e quelli locali delle playlist fissate e delle ricerche. Un trattino indica un dato non disponibile.
- **Aggiornamenti** dalla 1.1.0 in avanti mostrano percentuali separate per download e installazione. Il passaggio dalla 1.0.0 usa ancora la schermata precedente.

### SELECT → Impostazioni → R (Extra)

- **Audio chiuso** impedisce la sospensione durante la riproduzione MP3 e Spotify sul 3DS. Consuma più batteria. Metti in pausa o esci dal lettore prima di riporre la console. L’opzione è disattivata all’installazione.
- **Timer** mette in pausa la musica dopo 1–240 minuti e lascia accesa la console. Per gli MP3 premi **Y** nel lettore. Un timer sostituisce l’altro. L’app deve restare aperta. Per Connect occorrono rete e dispositivo attivo.
- **Notifiche** mostra per quattro secondi il nuovo titolo quando la sincronizzazione rileva un cambio di brano Spotify.
- **RGB** permette di scegliere il colore toccando le tre barre. La modalità Notte ha la precedenza. Se il colore è molto scuro l’app usa un colore più leggibile.
- **LRC online** è facoltativo e disattivato di default. Con Testi MP3 attivo e senza file LRC locale, il 3DS invia a Hostinger solo l’impronta SHA-256 dei primi 64 KiB dell’MP3 per cercare un testo autorizzato. Il servizio può riconoscere il brano dall’impronta. Un file trovato viene salvato accanto all’MP3. Il catalogo iniziale contiene solo le indicazioni temporizzate per il [brano dimostrativo Orbita](docs/Orbita110.mp3). Usa Download raw file, copia il file in `/music/` senza convertirlo e avvialo dal lettore.

## Mini player e libreria

- **Mini player** nelle schede Spotify. Senza riproduzione locale, tocca il titolo per aprire Connect, i pulsanti laterali per cambiare brano e Play o Pausa per controllare la riproduzione. La barra avanza localmente. Con Sync Connect attivo, la console aggiorna lo stato durante la navigazione ogni 30 secondi circa, ogni 90 in Eco. Una rete lenta può causare brevi attese.
- **Volume** in Connect. Premi su o giù per cambiare il livello di cinque punti sui dispositivi compatibili.
- **Cronologia**. Premi Y per una nuova ricerca o per ripetere una delle ultime cinque. Usa X nella cronologia per cancellarle tutte. B chiude il pannello.
- **Playlist fissate**. Seleziona una playlist in Home o Cerca, poi **SELECT → Playlist → Fissa / togli**. Apri **Home → Fisse** per ritrovare fino a tre playlist. Ripeti il comando per toglierne una. I nomi salvati sono quelli del momento in cui hai fissato la playlist.
- **Notte** attenua automaticamente i colori dalle 21 alle 7 secondo l’orologio della console. Puoi disattivarla in **SELECT → Impostazioni**. Nello stesso menu puoi rileggere **Novita**, la schermata che appare al primo accesso alla versione.

Con una sessione salvata, nomi e identificativi delle playlist fissate e ricerche sono memorizzati in chiaro sulla SD in `/3ds/NewSpotify3DS/personal.bin`. La disconnessione elimina il file.

## Primo accesso o aggiornamento da versioni precedenti alla 0.8.0

1. Installa il CIA con FBI. Verifica Wi-Fi, data e ora. Se compare **Nuovi permessi**, premi **X** per sostituire la vecchia sessione. Spotify chiederà di consentire anche le modifiche alle playlist pubbliche e private.
2. Inquadra il QR sullo schermo superiore con il telefono o apri [Pair](https://srv1397421.hstgr.cloud/pair/). Inserisci il codice entro cinque minuti e autorizza Spotify.
3. Premi **Y** sulla console entro 90 secondi. Per gli MP3 offline usa B all’avvio.

Le chiavi della sessione sulla SD in `/3ds/NewSpotify3DS/session.bin` sono personali. Non condividere questo file. Il server conserva i token Spotify cifrati. Usa **Profilo → Disconnetti** per eliminare la sessione. Se perdi la console, revoca l’accesso dalle [app del tuo account Spotify](https://www.spotify.com/account/apps/).

## Menu SELECT

Premi **SELECT** oppure tocca **Profilo → Menu**. Usa la croce direzionale e A oppure tocca un pulsante. B chiude il menu.

- **Coda Spotify** mostra i prossimi elementi disponibili. Per aggiungere un brano, selezionalo prima nella libreria o in Cerca e scegli **Aggiungi in coda**. I brani già inviati a Spotify non si possono riordinare o rimuovere da qui.
- **Prepara brano** aggiunge la selezione a una lista temporanea sul 3DS di massimo 24 brani. Apri **Coda locale**, seleziona con su/giù, sposta con L/R ed elimina con X. A riproduce la selezione sul 3DS. ZR la invia a Spotify Connect. La lista si svuota al logout o alla chiusura dell’app.
- **Impostazioni → Tema** alterna Mint, Ocean, Iris e Amber. **Animazioni** attiva il movimento delle copertine nella vista standard. Eco lo sospende.
- **Salva nei preferiti** modifica la libreria Spotify. **Togli dai preferiti** richiede conferma.
- **MP3 dalla SD** elenca fino a 256 file direttamente in `/music/`, senza sottocartelle. Usa su/giù per scegliere, sinistra/destra per scorrere quattro file, A per avviare o mettere in pausa, ZL/ZR per cambiare brano e B per fermarti e uscire. Il lettore prosegue in ordine alfabetico.
- **Testi Connect** mostra il testo sincronizzato del brano attivo se è presente il file LRC sulla SD. A controlla la pausa e ZL/ZR cambiano brano.
- **Impostazioni** salva sulla SD le preferenze per sfondo dinamico, testi MP3, controllo aggiornamenti e sincronizzazione Connect. Con Avvisi attivo il controllo parte all’avvio online prima del login. Usa Verifica e Installa CIA per gli aggiornamenti firmati.
- **Demo locale** apre i brani sintetizzati. Premi SELECT per tornare alla vista Spotify.

## Testi sincronizzati

Usa testi che hai diritto di utilizzare in formato LRC UTF-8. Per Connect i file restano manuali. Per MP3 puoi attivare il catalogo descritto sopra. Ogni riga può iniziare con uno o più marcatori temporali come `[00:12.50]`. Il lettore gestisce fino a 768 righe temporizzate.

- MP3 locale — affianca `/music/Brano.lrc` a `/music/Brano.mp3`.
- Spotify — apri **Testi Connect** per leggere l’ID sullo schermo inferiore. Salva il file in `/3ds/NewSpotify3DS/lyrics/ID.lrc` sostituendo ID con quello mostrato. Il tempo segue lo stato di Connect, quindi la rete può introdurre ritardi.

## Home e ricerca

Nella scheda **Cerca** scegli Brani, Artisti, Album o Playlist. Premi Y per cambiare la ricerca. Apri un artista con A per esplorare la discografia, poi scegli un album e un brano. B torna al livello precedente.

**Per te** propone una rotazione giornaliera di massimo 50 preferiti e fino a 50 ascolti recenti senza duplicati. Hanno la precedenza i preferiti che non compaiono nella cronologia. **Recenti** conserva anche le ripetizioni e mostra data e ora UTC. Apri un album per leggere data di uscita, tipo, numero di tracce, disco e durata dei brani.

La console conserva fino a quattro pagine in RAM per 45 secondi, estesi a due minuti per ricerche, artisti e album. In Home tocca la categoria attiva per rileggere i dati. Connect, dispositivi e coda Spotify restano esclusi dalla cache.

Tocca **Recenti**, **Playlist**, **Like** o **Album** sotto la barra principale. Recenti mostra fino a 50 ascolti. Like mostra i brani salvati su Spotify. Seleziona un elemento per vedere la copertina, poi premi A per aprire la raccolta o avviare un singolo brano. Alcuni caratteri non latini ed emoji vengono sostituiti. Il server conserva in RAM fino a 80 copertine ridimensionate per dieci minuti.

## Spotify Connect

Apri Spotify su un telefono, computer o altro dispositivo compatibile. Avvia un brano, poi apri **Connect → Scegli dispositivo** sulla console. Seleziona la destinazione e premi **A**. I controlli richiedono [Spotify Premium](https://developer.spotify.com/personal/documentation/web-api/reference/start-a-users-playback) e dipendono dai comandi supportati dal dispositivo.

- Tocca il tempo in Connect per ingrandire la copertina. B ripristina la vista normale.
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
| Sinistra / destra | In Home cambia categoria. Negli altri elenchi cambia pagina |
| A / B | Apri o riproduci / torna indietro |
| Y | Cerca online per titolo o artista |
| X | Mostra il QR del contenuto selezionato, se disponibile |
| SELECT | Apri il menu delle azioni |
| START | Esci mantenendo la sessione |

[Versione 1.6.0 provata su console](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/f2fdb923b3715421dbf9a079769a9434611aa932/install/NewSpotify3DS.cia) · [Test automatici](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49404478021)

## Installazione con QR e FBI

Bastano la console con FBI e una connessione Internet. Puoi visualizzare questa pagina anche sul telefono.

1. Apri **FBI → Remote Install → Scan QR Code** sulla console.
2. Inquadra il codice qui sotto. Se necessario, tocca l’immagine per ingrandirla.
3. Controlla che il link punti a **raw.githubusercontent.com/F4uno00/NewSpotify3DS/** e conferma con **A**.
4. Attendi la conferma di FBI e torna al menu HOME.

![Installa NewSpotify3DS 1.9.0 con FBI](docs/FBI.png)

[Scarica direttamente NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/b44f62bcb9e996b498edf652b381b48ac4f8deae/install/NewSpotify3DS.cia)

Il QR punta alla versione indicata in fondo alla pagina. Se FBI non riesce a scaricarla via HTTPS, usa la scheda SD oppure il trasferimento locale.

## Installazione senza QR tramite scheda SD

1. Sul PC scarica [NewSpotify3DS.cia](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/b44f62bcb9e996b498edf652b381b48ac4f8deae/install/NewSpotify3DS.cia).
2. Spegni la console, inserisci la SD o microSD nel PC e copia il file in **/cias/**. Crea la cartella se manca.
3. Espelli la scheda, reinseriscila nella console e accendila.
4. Apri **FBI → SD → cias → NewSpotify3DS.cia → Install CIA** e conferma con **A**.
5. Attendi la conferma di FBI e torna al menu HOME. Se compare un pacchetto regalo, aprilo.

## QR alternativo sulla rete locale

Su un PC Windows con Python 3 scarica [NewSpotify3DS-FBI.zip](install/NewSpotify3DS-FBI.zip) con **Download raw file** ed estrailo. Collega PC e console alla stessa rete fidata, avvia **Installa.cmd** e scansiona con FBI il QR che appare sul PC. Il server locale permette ai dispositivi in rete di scaricare il CIA e si chiude dopo un trasferimento. Per interromperlo premi **Ctrl+C**.

## Prova tramite Homebrew Launcher

Se appare ErrDisp, copia [NewSpotify3DS.3dsx](https://raw.githubusercontent.com/F4uno00/NewSpotify3DS/b44f62bcb9e996b498edf652b381b48ac4f8deae/install/NewSpotify3DS.3dsx) nella cartella /3ds/ della SD e avvialo da Homebrew Launcher. Verifica se appare il login o la libreria con sessione valida.

## Versione inclusa

Entrambi i download contengono il CIA della [build 49404477988](https://github.com/F4uno00/NewSpotify3DS/actions/runs/49404477988). Per usare una build successiva, scarica l’artefatto da Actions ed estrai il nuovo CIA nella cartella di Installa.cmd al posto del precedente.

SHA-256 del CIA incluso: `b9b87fe51e484f6ca986ee62bab7a091d5dcd7bfd5dba22b2ae3c4f550a73df6`.
