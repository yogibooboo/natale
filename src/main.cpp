#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <time.h>

// Configurazione WiFi - MODIFICA CON I TUOI DATI
const char* ssid = "TUO_SSID";
const char* password = "TUA_PASSWORD";

// Pin per controllare le luci (modifica secondo il tuo setup)
const int LIGHT_PIN = 2;

// Configurazione NTP
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 3600;      // Fuso orario Italia (UTC+1)
const int daylightOffset_sec = 3600;  // Ora legale (+1 ora)

// Configurazione PWM
const int PWM_FREQ = 5000;      // Frequenza PWM 5 KHz
const int PWM_CHANNEL = 0;       // Canale PWM
const int PWM_RESOLUTION = 8;    // Risoluzione 8 bit (0-255)

// Stato delle luci
bool lightsOn = false;
int brightness = 255;  // Luminosità (0-255)
bool blinkEnabled = false;  // Lampeggio abilitato
float blinkFrequency = 1.0;  // Frequenza lampeggio in Hz (0.5 - 5.0)
unsigned long lastBlinkTime = 0;
bool blinkState = false;

// Server web sulla porta 80
AsyncWebServer server(80);

// Oggetto Preferences per memorizzare le impostazioni
Preferences preferences;

// Pagina HTML
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Controllo Luci Natalizie</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            text-align: center;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 20px;
            min-height: 100vh;
            margin: 0;
        }
        .container {
            max-width: 400px;
            margin: 20px auto;
            background: rgba(255, 255, 255, 0.1);
            padding: 20px;
            border-radius: 20px;
            box-shadow: 0 8px 32px 0 rgba(31, 38, 135, 0.37);
        }
        h1 {
            margin: 10px 0;
            font-size: 1.5em;
            display: flex;
            align-items: center;
            justify-content: center;
            gap: 10px;
        }
        .emoji {
            font-size: 2em;
            margin: 5px 0;
        }
        .button {
            background-color: #4CAF50;
            border: none;
            color: white;
            padding: 12px 20px;
            text-align: center;
            text-decoration: none;
            display: inline-block;
            font-size: 16px;
            margin: 5px;
            cursor: pointer;
            border-radius: 10px;
            transition: all 0.3s;
            box-shadow: 0 4px 6px rgba(0,0,0,0.2);
            flex: 1;
        }
        .button:hover {
            transform: translateY(-2px);
            box-shadow: 0 6px 8px rgba(0,0,0,0.3);
        }
        .button-off {
            background-color: #f44336;
        }
        .button-row {
            display: flex;
            gap: 10px;
            margin: 10px 0;
        }
        .status {
            font-size: 1.2em;
            margin: 10px 0;
            padding: 10px;
            background: rgba(255, 255, 255, 0.2);
            border-radius: 10px;
        }
        .slider-container {
            margin: 15px 0;
            padding: 15px;
            background: rgba(255, 255, 255, 0.15);
            border-radius: 12px;
        }
        .slider-label {
            font-size: 1em;
            margin-bottom: 8px;
        }
        .slider {
            width: 100%;
            height: 8px;
            border-radius: 5px;
            background: rgba(255, 255, 255, 0.3);
            outline: none;
            -webkit-appearance: none;
            margin: 15px 0;
        }
        .slider::-webkit-slider-thumb {
            -webkit-appearance: none;
            appearance: none;
            width: 25px;
            height: 25px;
            border-radius: 50%;
            background: #4CAF50;
            cursor: pointer;
            box-shadow: 0 2px 5px rgba(0,0,0,0.3);
        }
        .slider::-moz-range-thumb {
            width: 25px;
            height: 25px;
            border-radius: 50%;
            background: #4CAF50;
            cursor: pointer;
            border: none;
            box-shadow: 0 2px 5px rgba(0,0,0,0.3);
        }
        .brightness-value {
            font-size: 1.2em;
            font-weight: bold;
            color: #FFD700;
            margin-top: 5px;
        }
        .button-blink {
            background-color: #FF9800;
            width: 100%;
            margin: 10px 0;
        }
        .button-blink.active {
            background-color: #FF5722;
            animation: pulse 1s infinite;
        }
        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.7; }
        }
    </style>
</head>
<body>
    <div class="container">
        <h1><span>🎄</span> Luci Natalizie <span id="lightEmoji">💡</span></h1>
        <div class="status" style="font-size: 1em; padding: 5px;">⏰ <span id="currentTime">--:--</span></div>
        <div class="status" id="status">Caricamento...</div>

        <div class="button-row">
            <button class="button" onclick="toggleLights('on')">✨ ACCENDI</button>
            <button class="button button-off" onclick="toggleLights('off')">🌙 SPEGNI</button>
        </div>

        <div class="slider-container">
            <div class="slider-label">☀️ Luminosità</div>
            <input type="range" min="0" max="255" value="255" class="slider" id="brightnessSlider" oninput="updateBrightness(this.value)">
            <div class="brightness-value" id="brightnessValue">100%</div>
        </div>

        <button class="button button-blink" id="blinkButton" onclick="toggleBlink()">⚡ LAMPEGGIO</button>

        <div class="slider-container" id="blinkFreqContainer" style="display: none;">
            <div class="slider-label">⚡ Frequenza</div>
            <input type="range" min="0.2" max="5.0" step="0.1" value="1.0" class="slider" id="blinkFreqSlider" oninput="updateBlinkFreq(this.value)">
            <div class="brightness-value" id="blinkFreqValue">1.0 Hz</div>
        </div>
    </div>

    <script>
        function updateStatus() {
            fetch('/status')
                .then(response => response.json())
                .then(data => {
                    const statusDiv = document.getElementById('status');
                    const emojiDiv = document.getElementById('lightEmoji');
                    const brightnessSlider = document.getElementById('brightnessSlider');
                    const brightnessValue = document.getElementById('brightnessValue');
                    const blinkButton = document.getElementById('blinkButton');
                    const blinkFreqContainer = document.getElementById('blinkFreqContainer');
                    const blinkFreqSlider = document.getElementById('blinkFreqSlider');
                    const blinkFreqValue = document.getElementById('blinkFreqValue');
                    const currentTime = document.getElementById('currentTime');

                    // Aggiorna ora
                    if (data.time !== undefined) {
                        currentTime.textContent = data.time;
                    }

                    if (data.state === 'on') {
                        statusDiv.textContent = '✨ Luci ACCESE';
                        emojiDiv.textContent = '✨';
                    } else {
                        statusDiv.textContent = 'Luci SPENTE';
                        emojiDiv.textContent = '💡';
                    }

                    // Aggiorna slider e valore luminosità
                    if (data.brightness !== undefined) {
                        brightnessSlider.value = data.brightness;
                        brightnessValue.textContent = Math.round((data.brightness / 255) * 100) + '%';
                    }

                    // Aggiorna stato lampeggio
                    if (data.blink !== undefined) {
                        if (data.blink) {
                            blinkButton.classList.add('active');
                            blinkFreqContainer.style.display = 'block';
                        } else {
                            blinkButton.classList.remove('active');
                            blinkFreqContainer.style.display = 'none';
                        }
                    }

                    // Aggiorna frequenza lampeggio
                    if (data.blinkFreq !== undefined) {
                        blinkFreqSlider.value = data.blinkFreq;
                        blinkFreqValue.textContent = data.blinkFreq + ' Hz';
                    }
                })
                .catch(error => console.error('Errore:', error));
        }

        function toggleLights(action) {
            fetch('/' + action)
                .then(response => response.text())
                .then(data => {
                    updateStatus();
                })
                .catch(error => console.error('Errore:', error));
        }

        function updateBrightness(value) {
            const brightnessValue = document.getElementById('brightnessValue');
            brightnessValue.textContent = Math.round((value / 255) * 100) + '%';

            fetch('/brightness?value=' + value)
                .then(response => response.text())
                .catch(error => console.error('Errore:', error));
        }

        function toggleBlink() {
            fetch('/blink/toggle')
                .then(response => response.text())
                .then(data => {
                    updateStatus();
                })
                .catch(error => console.error('Errore:', error));
        }

        function updateBlinkFreq(value) {
            const blinkFreqValue = document.getElementById('blinkFreqValue');
            blinkFreqValue.textContent = parseFloat(value).toFixed(1) + ' Hz';

            fetch('/blink/freq?value=' + value)
                .then(response => response.text())
                .catch(error => console.error('Errore:', error));
        }

        // Aggiorna lo stato ogni 2 secondi
        setInterval(updateStatus, 2000);
        // Carica lo stato iniziale
        updateStatus();
    </script>
</body>
</html>
)rawliteral";

// Funzione per ottenere l'ora corrente formattata
String getFormattedTime() {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return "Non sincronizzato";
    }
    char buffer[30];
    strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", &timeinfo);
    return String(buffer);
}

// Funzione per ottenere solo l'ora
String getTimeOnly() {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return "--:--";
    }
    char buffer[10];
    strftime(buffer, sizeof(buffer), "%H:%M", &timeinfo);
    return String(buffer);
}

// Funzione per salvare le impostazioni
void saveSettings() {
    preferences.begin("luci", false);
    preferences.putBool("lightsOn", lightsOn);
    preferences.putUInt("brightness", brightness);
    preferences.putBool("blink", blinkEnabled);
    preferences.putFloat("blinkFreq", blinkFrequency);
    preferences.end();
    Serial.println("Impostazioni salvate!");
}

// Funzione per caricare le impostazioni
void loadSettings() {
    preferences.begin("luci", true);
    lightsOn = preferences.getBool("lightsOn", false);
    brightness = preferences.getUInt("brightness", 255);
    blinkEnabled = preferences.getBool("blink", false);
    blinkFrequency = preferences.getFloat("blinkFreq", 1.0);
    preferences.end();

    Serial.println("Impostazioni caricate:");
    Serial.print("  - Luci: ");
    Serial.println(lightsOn ? "ACCESE" : "SPENTE");
    Serial.print("  - Luminosità: ");
    Serial.print(brightness);
    Serial.print(" (");
    Serial.print((brightness * 100) / 255);
    Serial.println("%)");
    Serial.print("  - Lampeggio: ");
    Serial.println(blinkEnabled ? "ABILITATO" : "DISABILITATO");
    Serial.print("  - Frequenza: ");
    Serial.print(blinkFrequency);
    Serial.println(" Hz");
}

void setup() {
    Serial.begin(115200);

    // Aspetta che la seriale USB sia pronta (max 3 secondi)
    unsigned long startTime = millis();
    while (!Serial && (millis() - startTime) < 3000) {
        delay(100);
    }

    delay(500);

    Serial.println("\n\n=================================");
    Serial.println("ESP32-C3 Controllo Luci Natalizie");
    Serial.println("=================================");
    Serial.println("Firmware avviato correttamente!");

    // Carica le impostazioni salvate
    loadSettings();

    // Configura PWM per il controllo della luminosità
    ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
    ledcAttachPin(LIGHT_PIN, PWM_CHANNEL);

    // Ripristina lo stato delle luci
    if (lightsOn) {
        ledcWrite(PWM_CHANNEL, brightness);
        Serial.println("Luci ripristinate allo stato precedente");
    } else {
        ledcWrite(PWM_CHANNEL, 0);
    }
    Serial.println("PWM configurato - Pin GPIO pronto");

    // Connessione al WiFi
    Serial.print("Connessione al WiFi: ");
    Serial.println(ssid);
    WiFi.begin(ssid, password);

    int tentativo = 0;
    while (WiFi.status() != WL_CONNECTED && tentativo < 40) {
        delay(500);
        Serial.print(".");
        tentativo++;
    }

    Serial.println("");
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("WiFi connesso!");
        Serial.print("Indirizzo IP: ");
        Serial.println(WiFi.localIP());

        // Sincronizza orologio via NTP
        Serial.println("Sincronizzazione orologio NTP...");
        configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

        // Attendi sincronizzazione (max 5 secondi)
        int syncAttempts = 0;
        struct tm timeinfo;
        while (!getLocalTime(&timeinfo) && syncAttempts < 10) {
            delay(500);
            Serial.print(".");
            syncAttempts++;
        }
        Serial.println();

        if (getLocalTime(&timeinfo)) {
            Serial.println("Orologio sincronizzato!");
            Serial.print("Data e ora: ");
            Serial.println(getFormattedTime());
        } else {
            Serial.println("ATTENZIONE: Sincronizzazione NTP fallita");
        }
    } else {
        Serial.println("ERRORE: Impossibile connettersi al WiFi!");
        Serial.println("Verifica SSID e password in main.cpp");
    }

    // Route per la pagina principale
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(200, "text/html", index_html);
    });

    // Route per accendere le luci
    server.on("/on", HTTP_GET, [](AsyncWebServerRequest *request){
        lightsOn = true;
        ledcWrite(PWM_CHANNEL, brightness);
        Serial.print("Luci accese - Luminosità: ");
        Serial.println(brightness);
        saveSettings();
        request->send(200, "text/plain", "Luci accese");
    });

    // Route per spegnere le luci
    server.on("/off", HTTP_GET, [](AsyncWebServerRequest *request){
        lightsOn = false;
        ledcWrite(PWM_CHANNEL, 0);
        Serial.println("Luci spente");
        saveSettings();
        request->send(200, "text/plain", "Luci spente");
    });

    // Route per modificare la luminosità
    server.on("/brightness", HTTP_GET, [](AsyncWebServerRequest *request){
        if (request->hasParam("value")) {
            brightness = request->getParam("value")->value().toInt();
            if (brightness < 0) brightness = 0;
            if (brightness > 255) brightness = 255;

            if (lightsOn) {
                ledcWrite(PWM_CHANNEL, brightness);
            }

            Serial.print("Luminosità impostata a: ");
            Serial.print(brightness);
            Serial.print(" (");
            Serial.print((brightness * 100) / 255);
            Serial.println("%)");

            saveSettings();
            request->send(200, "text/plain", "OK");
        } else {
            request->send(400, "text/plain", "Parametro mancante");
        }
    });

    // Route per abilitare/disabilitare lampeggio
    server.on("/blink/toggle", HTTP_GET, [](AsyncWebServerRequest *request){
        blinkEnabled = !blinkEnabled;
        Serial.print("Lampeggio: ");
        Serial.println(blinkEnabled ? "ABILITATO" : "DISABILITATO");
        saveSettings();
        request->send(200, "text/plain", blinkEnabled ? "Lampeggio abilitato" : "Lampeggio disabilitato");
    });

    // Route per modificare la frequenza del lampeggio
    server.on("/blink/freq", HTTP_GET, [](AsyncWebServerRequest *request){
        if (request->hasParam("value")) {
            blinkFrequency = request->getParam("value")->value().toFloat();
            if (blinkFrequency < 0.2) blinkFrequency = 0.2;
            if (blinkFrequency > 5.0) blinkFrequency = 5.0;

            Serial.print("Frequenza lampeggio impostata a: ");
            Serial.print(blinkFrequency);
            Serial.println(" Hz");

            saveSettings();
            request->send(200, "text/plain", "OK");
        } else {
            request->send(400, "text/plain", "Parametro mancante");
        }
    });

    // Route per ottenere lo stato
    server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request){
        String json = "{\"state\":\"";
        json += lightsOn ? "on" : "off";
        json += "\",\"brightness\":";
        json += brightness;
        json += ",\"blink\":";
        json += blinkEnabled ? "true" : "false";
        json += ",\"blinkFreq\":";
        json += String(blinkFrequency, 1);
        json += ",\"time\":\"";
        json += getTimeOnly();
        json += "\",\"datetime\":\"";
        json += getFormattedTime();
        json += "\"}";
        request->send(200, "application/json", json);
    });

    // Avvia il server
    server.begin();
    Serial.println("Server HTTP avviato");
}

void loop() {
    unsigned long currentMillis = millis();

    // Gestione lampeggio
    if (lightsOn && blinkEnabled) {
        unsigned long blinkInterval = (1000.0 / blinkFrequency) / 2.0;  // Metà periodo per on/off

        if (currentMillis - lastBlinkTime >= blinkInterval) {
            lastBlinkTime = currentMillis;
            blinkState = !blinkState;

            if (blinkState) {
                ledcWrite(PWM_CHANNEL, brightness);
            } else {
                ledcWrite(PWM_CHANNEL, 0);
            }
        }
    } else if (lightsOn && !blinkEnabled) {
        // Se lampeggio disabilitato ma luci accese, mantieni luminosità costante
        ledcWrite(PWM_CHANNEL, brightness);
    }

    // Stampa stato ogni 5 secondi
    static unsigned long lastPrint = 0;
    if (currentMillis - lastPrint >= 5000) {
        lastPrint = currentMillis;
        Serial.print("Sistema attivo - WiFi: ");
        Serial.print(WiFi.status() == WL_CONNECTED ? "Connesso" : "Disconnesso");
        Serial.print(" - IP: ");
        Serial.print(WiFi.localIP());
        Serial.print(" - Luci: ");
        Serial.print(lightsOn ? "ACCESE" : "SPENTE");
        if (blinkEnabled) {
            Serial.print(" - Lampeggio: ");
            Serial.print(blinkFrequency);
            Serial.print(" Hz");
        }
        Serial.println();
    }

    delay(10);
}
