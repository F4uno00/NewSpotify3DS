# NewSpotify3DS 0.5.0

Il backend in pair richiede Node 20 o superiore, dipendenze installate con npm ci e una directory di stato privata. Per le verifiche con risposte simulate esegui node test.mjs e node test-v3.mjs dalla cartella pair. Il workflow Player regression checks verifica anche i comandi del lettore con una simulazione dei tasti.

Da verificare su hardware reale con un account autorizzato

- Primo accesso, riavvio e disconnessione.
- Compatibilità dei tasti ZL/ZR sui modelli New e comandi touch sugli altri modelli.
- Prestazioni di caricamento delle immagini e controlli Connect su dispositivo attivo.
- Possibili miglioramenti di testo Unicode, cache temporanea e aggiornamento della riproduzione.
