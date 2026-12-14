# Verifiche per NewSpotify3DS 0.9.0

Backend Node 20 o superiore. Nella cartella pair installa le dipendenze con npm ci e avvia con Node i test test.mjs, test-v3.mjs, test-v4.mjs, test-v5.mjs, test-v6.mjs e test-v7.mjs. Le risposte Spotify sono simulate. Il workflow Player regression checks verifica i comandi e genera MP3 sintetici mono e stereo con FFmpeg. Il decoder è [dr_mp3](https://github.com/mackron/dr_libs/blob/dfbebc36e7a17a0f9511798c1bd77d96f0e74413/dr_mp3.h), con licenza inclusa nel sorgente.

## Distribuzione

Il pacchetto update.bin contiene NS3D, un intero little-endian a 32 bit (major × 1000000 + minor × 1000 + patch), il CIA e la firma RSA-2048 PKCS#1 v1.5 SHA-256 di tutti i byte precedenti. Conserva la chiave privata fuori dal repository. Verifica prima hash CI e identificativo del titolo. Aggiorna la soglia in source/update.h insieme alla versione in source/style.h. Pubblica update.bin in /etc/newspotify3ds sul VPS, confronta il download con l’originale e aggiorna release solo dopo la verifica.

## Da verificare sulla console

Prova login con nuovi permessi, playlist di prova, comandi Connect, resa audio, testi e autonomia. Verifica il primo aggiornamento dalla 0.8.0 alla 0.9.0 su hardware con FBI disponibile per il ripristino.
