# Controllo Luci Natalizie con ESP32-C3

Progetto completo per controllare le luci natalizie tramite interfaccia web usando ESP32-C3, con controllo PWM, effetti lampeggio e memorizzazione delle impostazioni.

## Caratteristiche

- ✨ **Web server integrato** su ESP32-C3
- 🎨 **Interfaccia web responsive** ottimizzata per smartphone con design natalizio
- 💡 **Controllo PWM della luminosità** (0-100%)
- ⚡ **Effetto lampeggio regolabile** (0.2 - 5.0 Hz)
- 💾 **Memorizzazione permanente** delle impostazioni (sopravvive ai riavvii)
- ⏰ **Sincronizzazione orologio via NTP** per data/ora corretta
- ⏲️ **Modalità timer** con orario di accensione e spegnimento programmabile
- 📱 **Layout compatto** per uso mobile con icona PWA
- 🔄 **Aggiornamento stato in tempo reale** (ogni secondo)
- 📡 **Aggiornamento firmware OTA** via WiFi (Arduino IDE e browser web)
- 🚀 **Facile da configurare e usare**

## Hardware Necessario

- ESP32-C3 DevKit
- Relè o modulo per controllare le luci (collegato al pin GPIO2)
- Luci natalizie
- Alimentatore adeguato per le luci

## Schema di Collegamento

```
ESP32-C3 GPIO2 -> Modulo Relè IN
Relè COM -> Alimentazione luci
Relè NO -> Luci natalizie
```

**IMPORTANTE**: Assicurati di utilizzare un relè adeguato per la tensione e corrente delle tue luci. Per luci a 220V, usa sempre un relè con isolamento adeguato e rispetta le norme di sicurezza elettrica.

## Configurazione

### Prima configurazione

1. **Crea il file di configurazione**:
   - Copia il file [src/credentials.h.example](src/credentials.h.example)
   - Rinominalo in `credentials.h` nella stessa cartella `src/`

2. **Modifica le credenziali WiFi** in `src/credentials.h`:
   ```cpp
   const char* WIFI_SSID = "TUO_SSID";
   const char* WIFI_PASSWORD = "TUA_PASSWORD";
   ```

3. **Opzionale** - Se necessario, cambia il pin delle luci in `src/credentials.h`:
   ```cpp
   const int LIGHT_PIN = 2;  // Cambia con il pin che usi
   ```

**NOTA**: Il file `credentials.h` è escluso da Git per proteggere le tue credenziali. Non verrà mai caricato sul repository!

## Compilazione e Upload

### Primo upload (via USB)

1. Apri il progetto con PlatformIO
2. Compila il progetto: `pio run`
3. Carica su ESP32-C3: `pio run --target upload`
4. Apri il monitor seriale: `pio device monitor`

### Aggiornamenti successivi (via OTA)

Dopo il primo upload, puoi aggiornare il firmware via WiFi in due modi:

#### Metodo 1: Via Browser Web
1. Apri il browser e vai su `http://[IP-ESP32]/update`
2. Seleziona il file `.bin` dalla cartella `.pio/build/esp32-c3-devkitm-1/firmware.bin`
3. Clicca "Carica Firmware"
4. Attendi il completamento e il riavvio automatico

#### Metodo 2: Via Arduino IDE / PlatformIO
1. Nella rete apparirà il dispositivo "luci-natale"
2. In PlatformIO, aggiungi in `platformio.ini`:
   ```ini
   upload_protocol = espota
   upload_port = luci-natale.local
   upload_flags =
       --auth=natale2024
   ```
3. Esegui l'upload: `pio run --target upload`

**Password OTA**: `natale2024` (modificabile in `main.cpp`)

## Utilizzo

1. Dopo l'upload, apri il monitor seriale
2. Attendi la connessione WiFi
3. Annota l'indirizzo IP mostrato (es: 192.168.1.100)
4. Apri il browser e vai all'indirizzo IP
5. Usa i pulsanti per controllare le luci

## Funzionalità Interfaccia Web

### Controlli Disponibili
1. **Pulsanti ACCENDI/SPEGNI/TIMER**: Tre modalità operative
   - **ACCENDI**: Luci sempre accese
   - **SPEGNI**: Luci sempre spente
   - **TIMER**: Accensione/spegnimento automatico programmabile
2. **Impostazioni Timer** (visibili in modalità TIMER):
   - Orario di accensione (ON)
   - Orario di spegnimento (OFF)
   - Gestisce correttamente il passaggio della mezzanotte
3. **Slider Luminosità**: Regolazione PWM da 0% a 100%
4. **Pulsante Lampeggio**: Attiva/disattiva effetto lampeggio
5. **Slider Frequenza**: Regola velocità lampeggio (0.2 - 5.0 Hz)
6. **Orologio in tempo reale**: Visualizza ora corrente con secondi
7. **Link aggiornamento OTA**: Accesso rapido alla pagina di upload firmware

### Memorizzazione Impostazioni
Tutte le impostazioni vengono salvate automaticamente nella memoria flash non volatile dell'ESP32-C3:
- Modalità operativa (ON/OFF/TIMER)
- Orari timer (accensione e spegnimento)
- Stato luci (accese/spente)
- Luminosità impostata
- Stato lampeggio
- Frequenza lampeggio

Le impostazioni vengono ripristinate automaticamente ad ogni riavvio!

### Progressive Web App (PWA)
L'interfaccia può essere aggiunta alla home screen del telefono:
- Su Android/iOS: "Aggiungi alla schermata Home"
- L'icona mostrerà un albero di Natale 🎄
- Si aprirà come un'app standalone senza barra degli indirizzi

## API Endpoints

- `GET /` - Pagina principale
- `GET /update` - Pagina upload firmware OTA
- `POST /update` - Upload firmware (multipart/form-data)
- `GET /mode?value=[on|off|timer]` - Imposta modalità operativa
- `GET /timer?start=HH:MM&end=HH:MM` - Imposta orari timer
- `GET /brightness?value=X` - Imposta luminosità (0-255)
- `GET /blink/toggle` - Attiva/disattiva lampeggio
- `GET /blink/freq?value=X` - Imposta frequenza lampeggio (0.2-5.0 Hz)
- `GET /status` - Ottieni stato corrente (JSON)
- `GET /manifest.json` - Manifest PWA
- `GET /icon.svg` - Icona favicon
- `GET /icon192.png` - Icona PWA 192x192
- `GET /icon512.png` - Icona PWA 512x512

Esempio risposta `/status`:
```json
{
  "state": "on",
  "mode": "timer",
  "brightness": 200,
  "blink": true,
  "blinkFreq": 2.5,
  "time": "14:30:45",
  "datetime": "08/12/2025 14:30:45",
  "timerStart": "18:00",
  "timerEnd": "23:00"
}
```

## Possibili Estensioni

- Implementare effetti luminosi avanzati (fade, rainbow, etc.)
- Controllare più canali di luci indipendenti
- Aggiungere autenticazione HTTP per l'interfaccia web
- Implementare controllo tramite MQTT o Alexa/Google Home
- Aggiungere sensore crepuscolare per accensione automatica
- Integrare con Home Assistant o Domoticz

## Sicurezza

⚠️ **ATTENZIONE**: Questo è un progetto base. Per un uso in produzione:
- Aggiungi autenticazione (username/password) per l'interfaccia web
- Usa HTTPS invece di HTTP
- Implementa protezione contro attacchi DoS
- Cambia la password OTA predefinita (`natale2024`)
- Assicurati che l'impianto elettrico sia sicuro e conforme alle normative

## Licenza

Progetto open source - modificalo come preferisci!

## Buone Feste! 🎄✨
