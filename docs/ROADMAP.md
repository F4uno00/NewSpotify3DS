# Verifiche per NewSpotify3DS 0.6.0

Il backend in pair richiede Node 20 o superiore, dipendenze installate con npm ci e una directory di stato privata. Per le verifiche con risposte simulate esegui node test.mjs, node test-v3.mjs e node test-v4.mjs dalla cartella pair. Il workflow Player regression checks verifica anche i comandi e la sincronizzazione con un orologio simulato.

Su console controllare il rinnovo del consenso, la navigazione delle raccolte e il trasferimento tra dispositivi compatibili. Verificare anche la latenza del riallineamento periodico in Connect.

La Web API controlla la riproduzione su un dispositivo Spotify. Il [Web Playback SDK](https://developer.spotify.com/personal/documentation/web-playback-sdk) richiede un ambiente browser supportato. Non è stato individuato un percorso ufficiale per lo streaming Spotify nel client nativo 3DS.
