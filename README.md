# Controllo Luci Natalizie con ESP32-C3

Progetto completo per controllare le luci natalizie tramite interfaccia web usando ESP32-C3, con controllo PWM, effetti lampeggio e memorizzazione delle impostazioni.

## Caratteristiche

- ✨ **Web server integrato** su ESP32-C3
- 🎨 **Interfaccia web responsive** ottimizzata per smartphone con design natalizio
- 💡 **Controllo PWM della luminosità** (0-100%)
- ⚡ **Effetto lampeggio regolabile** (0.2 - 5.0 Hz)
- 💾 **Memorizzazione permanente** delle impostazioni (sopravvive ai riavvii)
- ⏰ **Sincronizzazione orologio via NTP** per data/ora corretta
- 📱 **Layout compatto** per uso mobile
- 🔄 **Aggiornamento stato in tempo reale**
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

1. Apri il file [src/main.cpp](src/main.cpp)
2. Modifica le credenziali WiFi:
   ```cpp
   const char* ssid = "TUO_SSID";
   const char* password = "TUA_PASSWORD";
   ```
3. Se necessario, cambia il pin delle luci:
   ```cpp
   const int LIGHT_PIN = 2;  // Cambia con il pin che usi
   ```

## Compilazione e Upload

1. Apri il progetto con PlatformIO
2. Compila il progetto: `pio run`
3. Carica su ESP32-C3: `pio run --target upload`
4. Apri il monitor seriale: `pio device monitor`

## Utilizzo

1. Dopo l'upload, apri il monitor seriale
2. Attendi la connessione WiFi
3. Annota l'indirizzo IP mostrato (es: 192.168.1.100)
4. Apri il browser e vai all'indirizzo IP
5. Usa i pulsanti per controllare le luci

## Funzionalità Interfaccia Web

### Controlli Disponibili
1. **Pulsanti ON/OFF**: Accensione e spegnimento immediato
2. **Slider Luminosità**: Regolazione PWM da 0% a 100%
3. **Pulsante Lampeggio**: Attiva/disattiva effetto lampeggio
4. **Slider Frequenza**: Regola velocità lampeggio (0.2 - 5.0 Hz)

### Memorizzazione Impostazioni
Tutte le impostazioni vengono salvate automaticamente nella memoria flash non volatile dell'ESP32-C3:
- Stato luci (accese/spente)
- Luminosità impostata
- Stato lampeggio
- Frequenza lampeggio

Le impostazioni vengono ripristinate automaticamente ad ogni riavvio!

## API Endpoints

- `GET /` - Pagina principale
- `GET /on` - Accendi le luci
- `GET /off` - Spegni le luci
- `GET /brightness?value=X` - Imposta luminosità (0-255)
- `GET /blink/toggle` - Attiva/disattiva lampeggio
- `GET /blink/freq?value=X` - Imposta frequenza lampeggio (0.2-5.0 Hz)
- `GET /status` - Ottieni stato corrente (JSON)

Esempio risposta `/status`:
```json
{
  "state": "on",
  "brightness": 200,
  "blink": true,
  "blinkFreq": 2.5,
  "time": "14:30",
  "datetime": "08/12/2025 14:30:45"
}
```

## Possibili Estensioni

- Aggiungere timer per accensione/spegnimento automatico
- Implementare effetti luminosi avanzati (fade, rainbow, etc.)
- Controllare più canali di luci indipendenti
- Aggiungere autenticazione HTTP
- Implementare controllo tramite MQTT o Alexa/Google Home
- Aggiungere sensore crepuscolare per accensione automatica

## Sicurezza

⚠️ **ATTENZIONE**: Questo è un progetto base. Per un uso in produzione:
- Aggiungi autenticazione (username/password)
- Usa HTTPS
- Implementa protezione contro attacchi DoS
- Assicurati che l'impianto elettrico sia sicuro

## Licenza

Progetto open source - modificalo come preferisci!

## Buone Feste! 🎄✨
