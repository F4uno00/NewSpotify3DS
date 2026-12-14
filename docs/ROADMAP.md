# Verifiche per NewSpotify3DS 0.7.0

Backend Node 20 o superiore. Nella cartella pair installa le dipendenze con npm ci e avvia con Node i test test.mjs, test-v3.mjs, test-v4.mjs e test-v5.mjs. Le risposte Spotify sono simulate. Il workflow Player regression checks verifica i comandi e genera MP3 sintetici mono e stereo con FFmpeg. Il decoder è [dr_mp3](https://github.com/mackron/dr_libs/blob/dfbebc36e7a17a0f9511798c1bd77d96f0e74413/dr_mp3.h), con licenza inclusa nel sorgente.

Per una nuova versione aggiorna il numero pubblicato in /etc/newspotify3ds/release sul VPS dopo avere verificato la build pubblica. Il servizio accetta una versione numerica in tre parti. Per la versione attuale il valore predefinito è 0.7.0.

Verificare su hardware l’uscita DSP, la continuità audio con file lunghi, la sincronizzazione dei testi, il livello batteria e i controlli reali di coda e preferiti. Lo streaming Spotify rimane sul dispositivo Connect.
