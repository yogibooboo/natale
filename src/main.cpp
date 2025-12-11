#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <time.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include "credentials.h"  // File con credenziali WiFi (escluso da Git)

// Configurazione PWM
const int PWM_FREQ = 5000;      // Frequenza PWM 5 KHz
const int PWM_CHANNEL = 0;       // Canale PWM
const int PWM_RESOLUTION = 8;    // Risoluzione 8 bit (0-255)

// Stato delle luci
bool lightsOn = false;
int brightness = 255;  // Luminosità (0-255)
bool blinkEnabled = false;  // Lampeggio abilitato
float blinkFrequency = 1.0;  // Frequenza lampeggio in Hz (0.2 - 5.0)
int blinkDutyCycle = 50;  // Duty cycle lampeggio in % (0-100)
unsigned long lastBlinkTime = 0;
bool blinkState = false;

// Modalità timer
enum LightMode { MODE_OFF, MODE_ON, MODE_TIMER };
LightMode lightMode = MODE_OFF;
int timerStartHour = 18;    // Ora di accensione (default 18:00)
int timerStartMinute = 0;
int timerEndHour = 23;      // Ora di spegnimento (default 23:00)
int timerEndMinute = 0;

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
    <meta name="theme-color" content="#667eea">
    <meta name="apple-mobile-web-app-capable" content="yes">
    <meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
    <meta name="apple-mobile-web-app-title" content="Luci Natale">
    <link rel="manifest" href="/manifest.json">
    <link rel="icon" type="image/svg+xml" href="/icon.svg">
    <link rel="apple-touch-icon" href="/icon192.png">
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
            padding: 15px;
            border-radius: 20px;
            box-shadow: 0 8px 32px 0 rgba(31, 38, 135, 0.37);
        }
        @media (max-width: 400px) {
            .container {
                margin: 10px;
                padding: 12px;
            }
            .button {
                font-size: 14px;
                padding: 10px 6px;
            }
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
            padding: 12px 8px;
            text-align: center;
            text-decoration: none;
            display: inline-block;
            font-size: 15px;
            margin: 5px;
            cursor: pointer;
            border-radius: 10px;
            transition: all 0.3s;
            box-shadow: 0 4px 6px rgba(0,0,0,0.2);
            flex: 1;
            min-width: 0;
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
        .button.active-mode {
            border: 3px solid #FFD700;
            box-shadow: 0 0 15px rgba(255, 215, 0, 0.5);
        }
        .time-picker {
            display: flex;
            justify-content: center;
            align-items: center;
            gap: 10px;
            padding: 15px;
        }
        .time-group {
            display: flex;
            flex-direction: column;
            align-items: center;
            gap: 5px;
        }
        .time-btn {
            background: rgba(255, 255, 255, 0.3);
            border: none;
            color: white;
            font-size: 1.5em;
            width: 50px;
            height: 35px;
            border-radius: 8px;
            cursor: pointer;
            transition: all 0.2s;
            font-weight: bold;
        }
        .time-btn:active {
            background: rgba(255, 255, 255, 0.5);
            transform: scale(0.95);
        }
        .time-number {
            width: 60px;
            padding: 10px;
            font-size: 1.8em;
            font-weight: bold;
            border: 2px solid rgba(255, 255, 255, 0.3);
            border-radius: 8px;
            background: rgba(255, 255, 255, 0.9);
            color: #333;
            text-align: center;
            -moz-appearance: textfield;
        }
        .time-number::-webkit-outer-spin-button,
        .time-number::-webkit-inner-spin-button {
            -webkit-appearance: none;
            margin: 0;
        }
        .time-separator {
            font-size: 2em;
            font-weight: bold;
            color: white;
        }
        .timer-row {
            display: flex;
            gap: 10px;
            justify-content: space-between;
            margin: 10px 0;
        }
        .timer-column {
            flex: 1;
            padding: 10px;
            background: rgba(255, 255, 255, 0.15);
            border-radius: 12px;
        }
        .timer-column .slider-label {
            text-align: center;
            font-size: 1em;
            margin-bottom: 8px;
        }
        .timer-column .time-picker {
            padding: 5px 2px;
            gap: 5px;
        }
        .timer-column .time-number {
            width: 40px;
            font-size: 1.3em;
            padding: 6px 2px;
        }
        .timer-column .time-btn {
            width: 35px;
            height: 28px;
            font-size: 1em;
        }
        .timer-column .time-separator {
            font-size: 1.3em;
        }
        .timer-column .time-group {
            gap: 3px;
        }
        .status-row {
            display: flex;
            gap: 10px;
            justify-content: space-between;
            margin: 10px 0;
        }
        .status-column {
            flex: 1;
            font-size: 1em;
            padding: 10px;
            background: rgba(255, 255, 255, 0.2);
            border-radius: 10px;
        }
        .mode-boxes {
            display: flex;
            gap: 10px;
            margin: 10px 0;
        }
        .mode-box {
            flex: 1;
            padding: 10px;
            background: rgba(255, 255, 255, 0.1);
            border-radius: 12px;
        }
        .mode-box .button {
            width: 100%;
            margin: 0;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1><span>🎄</span> Luci Natalizie <span id="lightEmoji">💡</span></h1>

        <div class="status-row">
            <div class="status-column">⏰ <span id="currentTime">--:--:--</span></div>
            <div class="status-column" id="status">Caricamento...</div>
        </div>

        <div class="button-row">
            <button class="button" id="btnOn" onclick="setMode('on')">✨ ACCENDI</button>
            <button class="button button-off" id="btnOff" onclick="setMode('off')">🌙 SPEGNI</button>
            <button class="button" style="background-color: #2196F3;" id="btnTimer" onclick="setMode('timer')">⏰ TIMER</button>
        </div>

        <div id="timerSettings" style="display: none;">
            <div class="timer-row">
                <div class="timer-column">
                    <div class="slider-label">⏰ ON</div>
                    <div class="time-picker">
                        <div class="time-group">
                            <button class="time-btn" onmousedown="startTimeAdjust('startH', 1, event)" onmouseup="stopTimeAdjust(event)" onmouseleave="stopTimeAdjust(event)" ontouchstart="startTimeAdjust('startH', 1, event)" ontouchend="stopTimeAdjust(event)">▲</button>
                            <input type="number" id="startHour" value="18" min="0" max="23" class="time-number" onchange="updateTimer()">
                            <button class="time-btn" onmousedown="startTimeAdjust('startH', -1, event)" onmouseup="stopTimeAdjust(event)" onmouseleave="stopTimeAdjust(event)" ontouchstart="startTimeAdjust('startH', -1, event)" ontouchend="stopTimeAdjust(event)">▼</button>
                        </div>
                        <span class="time-separator">:</span>
                        <div class="time-group">
                            <button class="time-btn" onmousedown="startTimeAdjust('startM', 1, event)" onmouseup="stopTimeAdjust(event)" onmouseleave="stopTimeAdjust(event)" ontouchstart="startTimeAdjust('startM', 1, event)" ontouchend="stopTimeAdjust(event)">▲</button>
                            <input type="number" id="startMinute" value="0" min="0" max="59" class="time-number" onchange="updateTimer()">
                            <button class="time-btn" onmousedown="startTimeAdjust('startM', -1, event)" onmouseup="stopTimeAdjust(event)" onmouseleave="stopTimeAdjust(event)" ontouchstart="startTimeAdjust('startM', -1, event)" ontouchend="stopTimeAdjust(event)">▼</button>
                        </div>
                    </div>
                </div>
                <div class="timer-column">
                    <div class="slider-label">🌙 OFF</div>
                    <div class="time-picker">
                        <div class="time-group">
                            <button class="time-btn" onmousedown="startTimeAdjust('endH', 1, event)" onmouseup="stopTimeAdjust(event)" onmouseleave="stopTimeAdjust(event)" ontouchstart="startTimeAdjust('endH', 1, event)" ontouchend="stopTimeAdjust(event)">▲</button>
                            <input type="number" id="endHour" value="23" min="0" max="23" class="time-number" onchange="updateTimer()">
                            <button class="time-btn" onmousedown="startTimeAdjust('endH', -1, event)" onmouseup="stopTimeAdjust(event)" onmouseleave="stopTimeAdjust(event)" ontouchstart="startTimeAdjust('endH', -1, event)" ontouchend="stopTimeAdjust(event)">▼</button>
                        </div>
                        <span class="time-separator">:</span>
                        <div class="time-group">
                            <button class="time-btn" onmousedown="startTimeAdjust('endM', 1, event)" onmouseup="stopTimeAdjust(event)" onmouseleave="stopTimeAdjust(event)" ontouchstart="startTimeAdjust('endM', 1, event)" ontouchend="stopTimeAdjust(event)">▲</button>
                            <input type="number" id="endMinute" value="0" min="0" max="59" class="time-number" onchange="updateTimer()">
                            <button class="time-btn" onmousedown="startTimeAdjust('endM', -1, event)" onmouseup="stopTimeAdjust(event)" onmouseleave="stopTimeAdjust(event)" ontouchstart="startTimeAdjust('endM', -1, event)" ontouchend="stopTimeAdjust(event)">▼</button>
                        </div>
                    </div>
                </div>
            </div>
        </div>

        <div class="slider-container">
            <div class="slider-label">☀️ Luminosità</div>
            <input type="range" min="0" max="255" value="255" class="slider" id="brightnessSlider" oninput="updateBrightness(this.value)">
            <div class="brightness-value" id="brightnessValue">100%</div>
        </div>

        <button class="button button-blink" id="blinkButton" onclick="toggleBlink()">⚡ LAMPEGGIO</button>

        <div class="slider-container" id="blinkFreqContainer" style="display: none;">
            <div class="slider-label">⚡ Frequenza/Duty Cycle</div>
            <input type="range" min="0.2" max="5.0" step="0.1" value="1.0" class="slider" id="blinkFreqSlider" oninput="updateBlinkFreq(this.value)">
            <div class="brightness-value" id="blinkFreqValue">1.0 Hz</div>
            <input type="range" min="0" max="100" step="1" value="50" class="slider" id="blinkDutyCycleSlider" oninput="updateBlinkDutyCycle(this.value)">
            <div class="brightness-value" id="blinkDutyCycleValue">50%</div>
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
                    const blinkDutyCycleSlider = document.getElementById('blinkDutyCycleSlider');
                    const blinkDutyCycleValue = document.getElementById('blinkDutyCycleValue');
                    const currentTime = document.getElementById('currentTime');
                    const timerSettings = document.getElementById('timerSettings');

                    // Aggiorna ora
                    if (data.time !== undefined) {
                        currentTime.textContent = data.time;
                    }

                    // Aggiorna modalità
                    document.getElementById('btnOn').classList.remove('active-mode');
                    document.getElementById('btnOff').classList.remove('active-mode');
                    document.getElementById('btnTimer').classList.remove('active-mode');

                    if (data.mode === 'timer') {
                        document.getElementById('btnTimer').classList.add('active-mode');
                        timerSettings.style.display = 'block';
                        if (data.timerStart) {
                            const [h, m] = data.timerStart.split(':');
                            document.getElementById('startHour').value = parseInt(h);
                            document.getElementById('startMinute').value = parseInt(m);
                        }
                        if (data.timerEnd) {
                            const [h, m] = data.timerEnd.split(':');
                            document.getElementById('endHour').value = parseInt(h);
                            document.getElementById('endMinute').value = parseInt(m);
                        }
                    } else {
                        timerSettings.style.display = 'none';
                        if (data.mode === 'on') {
                            document.getElementById('btnOn').classList.add('active-mode');
                        } else {
                            document.getElementById('btnOff').classList.add('active-mode');
                        }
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

                    // Aggiorna duty cycle lampeggio
                    if (data.blinkDuty !== undefined) {
                        blinkDutyCycleSlider.value = data.blinkDuty;
                        blinkDutyCycleValue.textContent = data.blinkDuty + '%';
                    }
                })
                .catch(error => console.error('Errore:', error));
        }

        function setMode(mode) {
            fetch('/mode?value=' + mode)
                .then(response => response.text())
                .then(data => {
                    updateStatus();
                })
                .catch(error => console.error('Errore:', error));
        }

        let timeAdjustInterval = null;
        let timeAdjustTimeout = null;

        function adjustTime(field, delta) {
            let input;
            let max;

            if (field === 'startH') {
                input = document.getElementById('startHour');
                max = 23;
            } else if (field === 'startM') {
                input = document.getElementById('startMinute');
                max = 59;
            } else if (field === 'endH') {
                input = document.getElementById('endHour');
                max = 23;
            } else if (field === 'endM') {
                input = document.getElementById('endMinute');
                max = 59;
            }

            let value = parseInt(input.value) + delta;
            if (value < 0) value = max;
            if (value > max) value = 0;

            input.value = value;
            updateTimer();
        }

        function startTimeAdjust(field, delta, event) {
            if (event) event.preventDefault();
            adjustTime(field, delta);
            timeAdjustTimeout = setTimeout(function() {
                timeAdjustInterval = setInterval(function() {
                    adjustTime(field, delta);
                }, 100);
            }, 500);
        }

        function stopTimeAdjust(event) {
            if (event) event.preventDefault();
            if (timeAdjustTimeout) {
                clearTimeout(timeAdjustTimeout);
                timeAdjustTimeout = null;
            }
            if (timeAdjustInterval) {
                clearInterval(timeAdjustInterval);
                timeAdjustInterval = null;
            }
        }

        function updateTimer() {
            const startH = String(document.getElementById('startHour').value).padStart(2, '0');
            const startM = String(document.getElementById('startMinute').value).padStart(2, '0');
            const endH = String(document.getElementById('endHour').value).padStart(2, '0');
            const endM = String(document.getElementById('endMinute').value).padStart(2, '0');

            const start = startH + ':' + startM;
            const end = endH + ':' + endM;

            fetch('/timer?start=' + start + '&end=' + end)
                .then(response => response.text())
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

        function updateBlinkDutyCycle(value) {
            const blinkDutyCycleValue = document.getElementById('blinkDutyCycleValue');
            blinkDutyCycleValue.textContent = value + '%';

            fetch('/blink/duty?value=' + value)
                .then(response => response.text())
                .catch(error => console.error('Errore:', error));
        }

        // Aggiorna lo stato ogni secondo
        setInterval(updateStatus, 1000);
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
        return "--:--:--";
    }
    char buffer[10];
    strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeinfo);
    return String(buffer);
}

// Funzione per salvare le impostazioni
void saveSettings() {
    preferences.begin("luci", false);
    preferences.putBool("lightsOn", lightsOn);
    preferences.putUInt("brightness", brightness);
    preferences.putBool("blink", blinkEnabled);
    preferences.putFloat("blinkFreq", blinkFrequency);
    preferences.putUInt("blinkDuty", blinkDutyCycle);
    preferences.putUInt("mode", (uint8_t)lightMode);
    preferences.putUInt("timerStartH", timerStartHour);
    preferences.putUInt("timerStartM", timerStartMinute);
    preferences.putUInt("timerEndH", timerEndHour);
    preferences.putUInt("timerEndM", timerEndMinute);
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
    blinkDutyCycle = preferences.getUInt("blinkDuty", 50);
    lightMode = (LightMode)preferences.getUInt("mode", MODE_OFF);
    timerStartHour = preferences.getUInt("timerStartH", 18);
    timerStartMinute = preferences.getUInt("timerStartM", 0);
    timerEndHour = preferences.getUInt("timerEndH", 23);
    timerEndMinute = preferences.getUInt("timerEndM", 0);
    preferences.end();

    Serial.println("Impostazioni caricate:");
    Serial.print("  - Modalità: ");
    Serial.println(lightMode == MODE_ON ? "SEMPRE ACCESE" : (lightMode == MODE_TIMER ? "TIMER" : "SEMPRE SPENTE"));
    if (lightMode == MODE_TIMER) {
        Serial.printf("    Timer: %02d:%02d - %02d:%02d\n", timerStartHour, timerStartMinute, timerEndHour, timerEndMinute);
    }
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
    Serial.println(WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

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
        configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET_SEC, NTP_SERVER);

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

        // Configura ArduinoOTA
        ArduinoOTA.setHostname("luci-natale");
        ArduinoOTA.setPassword("natale2024");  // Password per proteggere l'OTA

        ArduinoOTA.onStart([]() {
            String type;
            if (ArduinoOTA.getCommand() == U_FLASH) {
                type = "sketch";
            } else {
                type = "filesystem";
            }
            Serial.println("Inizio aggiornamento OTA: " + type);
            // Spegni le luci durante l'aggiornamento
            ledcWrite(PWM_CHANNEL, 0);
        });

        ArduinoOTA.onEnd([]() {
            Serial.println("\nAggiornamento OTA completato!");
        });

        ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
            Serial.printf("Progresso: %u%%\r", (progress / (total / 100)));
        });

        ArduinoOTA.onError([](ota_error_t error) {
            Serial.printf("Errore[%u]: ", error);
            if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
            else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
            else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
            else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
            else if (error == OTA_END_ERROR) Serial.println("End Failed");
        });

        ArduinoOTA.begin();
        Serial.println("ArduinoOTA pronto");
        Serial.println("Hostname: luci-natale");
    } else {
        Serial.println("ERRORE: Impossibile connettersi al WiFi!");
        Serial.println("Verifica SSID e password in main.cpp");
    }

    // Route per la pagina principale
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(200, "text/html", index_html);
    });

    // Route per il manifest PWA
    server.on("/manifest.json", HTTP_GET, [](AsyncWebServerRequest *request){
        String manifest = R"({
            "name": "Luci Natalizie",
            "short_name": "Natale",
            "description": "Controllo Luci Natalizie ESP32",
            "start_url": "/",
            "display": "standalone",
            "background_color": "#667eea",
            "theme_color": "#667eea",
            "icons": [
                {
                    "src": "/icon192.png",
                    "sizes": "192x192",
                    "type": "image/png",
                    "purpose": "any maskable"
                },
                {
                    "src": "/icon512.png",
                    "sizes": "512x512",
                    "type": "image/png",
                    "purpose": "any maskable"
                }
            ]
        })";
        request->send(200, "application/json", manifest);
    });

    // Route per l'icona SVG (favicon)
    server.on("/icon.svg", HTTP_GET, [](AsyncWebServerRequest *request){
        String svg = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><rect fill="#667eea" width="100" height="100" rx="20"/><text x="50" y="70" font-size="60" text-anchor="middle">🎄</text></svg>)";
        request->send(200, "image/svg+xml", svg);
    });

    // Route per icona PNG 192x192
    server.on("/icon192.png", HTTP_GET, [](AsyncWebServerRequest *request){
        // Immagine PNG base64 192x192 con emoji albero di Natale su sfondo viola
        const char* png192 = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAMAAAADACAYAAABS3GwHAAAACXBIWXMAAAsTAAALEwEAmpwYAAADjklEQVR4nO3dMW7bQBRAUZqkS5MqXbr0KVOlS5cuRZoABowgQGIhzj/k5b0GhZHF+YuZT5Is/gMAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAICv4/d0AzXu/vz1+/3X7v/u7s9ffz5+3v3Z/dndn/1++/Hxc/dnv99+fPzc/dn/vP36+Ln7s/95+/Xxc/dn//P26+Pn7s/+5+3Xx8/dn/3P26+Pn7s/+5+3Xx8/d3/2P2+/Pn7u/ux/3n59/Nz92f+8/fr4ufuz/3n79fFz92f/8/br4+fuz/7n7dfHz92f/c/br4+fuz/7n7dfHz93f/Y/b78+fu7+7H/efn383P3Z/7z9+vi5+7P/efv18XP3Z//z9uvj5+7P/uft18fP3Z/9z9uvj5+7P/uft18fP3d/9j9vvz5+7v7sf95+ffzc/dn/vP36+Ln7s/95+/Xxc/dn//P26+Pn7s/+5+3Xx8/dn/3P26+Pn7s/+5+3Xx8/d3/2P2+/Pn7u/ux/3n59/Nz92f+8/fr4ufuz/3n79fFz92f/8/br4+fuz/7n7dfHz92f/c/br4+fuz/7n7dfHz93f/Y/b78+fu7+7H/efn383P3Z/7z9+vi5+7P/efv18XP3Z//z9uvj5+7P/uft18fP3Z/9z9uvj5+7P/uft18fP3d/9j9vvz5+7v7sf95+ffzc/dn/vP36+Ln7s/95+/Xxc/dn//P26+Pn7s/+5+3Xx8/dn/3P26+Pn7s/+5+3Xx8/d3/2P2+/Pn7u/ux/3n59/Nz92f+8/fr4ufuz/3n79fFz92f/8/br4+fuz/7n7dfHz92f/c/br4+fuz/7n7dfHz93f/Y/b78+fu7+7H/efn383P3Z/7z9+vi5+7P/efv18XP3Z//z9uvj5+7P/uft18fP3Z/9z9uvj5+7P/uft18fP3d/9j9vvz5+7v7sf95+ffzc/dn/vP36+Ln7s/95+/Xxc/dn//P26+Pn7s/+5+3Xx8/dn/3P26+Pn7s/+5+3Xx8/d3/2P2+/Pn7u/ux/3n59/Nz92f+8/fr4ufuz/3n79fFz92f/8/br4+fuz/7n7dfHz92f/c/br4+fuz/7n7dfHz93f/Y/b78+fu7+7H/efn383P3Z/7z9+vi5+7P/efv18XP3Z//z9uvj5+7P/uft18fP3Z/9z9uvj5+7PwAAAAAAAAAAAAAAAAAAAAAAAGDqLzjGBb/SdgzsAAAAAElFTkSuQmCC";
        request->send(200, "text/plain", "Icon placeholder");
    });

    // Route per icona PNG 512x512
    server.on("/icon512.png", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(200, "text/plain", "Icon placeholder");
    });

    // Route per la pagina di aggiornamento OTA
    server.on("/update", HTTP_GET, [](AsyncWebServerRequest *request){
        String html = R"(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Aggiornamento Firmware</title>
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
            margin: 50px auto;
            background: rgba(255, 255, 255, 0.1);
            padding: 30px;
            border-radius: 20px;
            box-shadow: 0 8px 32px 0 rgba(31, 38, 135, 0.37);
        }
        h1 { margin-bottom: 30px; }
        input[type="file"] {
            margin: 20px 0;
            padding: 10px;
            background: white;
            border-radius: 5px;
            width: 100%;
            color: #333;
        }
        #filename {
            margin: 10px 0;
            padding: 10px;
            background: rgba(255,255,255,0.2);
            border-radius: 5px;
            min-height: 20px;
            font-style: italic;
        }
        button {
            background-color: #4CAF50;
            border: none;
            color: white;
            padding: 15px 32px;
            font-size: 16px;
            cursor: pointer;
            border-radius: 10px;
            width: 100%;
            margin-top: 10px;
        }
        button:hover { background-color: #45a049; }
        #progress {
            width: 100%;
            height: 30px;
            background: rgba(255,255,255,0.2);
            border-radius: 15px;
            margin-top: 20px;
            overflow: hidden;
            display: none;
        }
        #bar {
            height: 100%;
            background: #4CAF50;
            width: 0%;
            transition: width 0.3s;
            display: flex;
            align-items: center;
            justify-content: center;
            color: white;
            font-weight: bold;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>🎄 Aggiornamento Firmware</h1>
        <p style="font-size: 0.9em; opacity: 0.8;">Versione attuale: )" + String(__DATE__) + " " + String(__TIME__) + R"(</p>
        <p>Seleziona il file .bin per aggiornare</p>
        <form id="upload_form" enctype="multipart/form-data">
            <input type="file" name="update" id="file" accept=".bin">
            <div id="filename">Nessun file selezionato</div>
            <button type="submit">📤 Carica Firmware</button>
        </form>
        <div id="progress"><div id="bar">0%</div></div>
        <p id="status"></p>
    </div>
    <script>
        // Mostra il nome del file quando viene selezionato
        document.getElementById('file').addEventListener('change', function(e) {
            var filename = document.getElementById('filename');
            if (e.target.files.length > 0) {
                var file = e.target.files[0];
                filename.textContent = '📁 ' + file.name + ' (' + (file.size / 1024).toFixed(1) + ' KB)';
            } else {
                filename.textContent = 'Nessun file selezionato';
            }
        });

        document.getElementById('upload_form').addEventListener('submit', function(e) {
            e.preventDefault();
            var file = document.getElementById('file').files[0];
            if (!file) {
                alert('Seleziona un file!');
                return;
            }

            var formData = new FormData();
            formData.append('update', file);

            var xhr = new XMLHttpRequest();
            xhr.upload.addEventListener('progress', function(e) {
                if (e.lengthComputable) {
                    var percent = (e.loaded / e.total * 100).toFixed(0);
                    document.getElementById('progress').style.display = 'block';
                    document.getElementById('bar').style.width = percent + '%';
                    document.getElementById('bar').textContent = percent + '%';
                }
            });

            xhr.addEventListener('load', function(e) {
                document.getElementById('status').innerHTML = '✅ Aggiornamento completato!<br>Riavvio in corso...';
                setTimeout(function() {
                    window.location.href = '/';
                }, 5000);
            });

            xhr.addEventListener('error', function(e) {
                document.getElementById('status').innerHTML = '❌ Errore durante l\'aggiornamento';
            });

            xhr.open('POST', '/update');
            xhr.send(formData);
        });
    </script>
</body>
</html>
        )";
        request->send(200, "text/html", html);
    });

    // Route POST per ricevere il firmware
    server.on("/update", HTTP_POST, [](AsyncWebServerRequest *request){
        bool shouldReboot = !Update.hasError();
        AsyncWebServerResponse *response = request->beginResponse(200, "text/plain", shouldReboot ? "OK" : "FAIL");
        response->addHeader("Connection", "close");
        request->send(response);
        if (shouldReboot) {
            delay(1000);
            ESP.restart();
        }
    }, [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final){
        if (!index) {
            Serial.printf("Inizio aggiornamento: %s\n", filename.c_str());
            ledcWrite(PWM_CHANNEL, 0);  // Spegni le luci
            if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
                Update.printError(Serial);
            }
        }
        if (!Update.hasError()) {
            if (Update.write(data, len) != len) {
                Update.printError(Serial);
            }
        }
        if (final) {
            if (Update.end(true)) {
                Serial.printf("Aggiornamento completato: %u bytes\n", index+len);
            } else {
                Update.printError(Serial);
            }
        }
    });

    // Route per impostare la modalità
    server.on("/mode", HTTP_GET, [](AsyncWebServerRequest *request){
        if (request->hasParam("value")) {
            String mode = request->getParam("value")->value();
            if (mode == "on") {
                lightMode = MODE_ON;
                lightsOn = true;
                ledcWrite(PWM_CHANNEL, brightness);
                Serial.println("Modalità: SEMPRE ACCESE");
            } else if (mode == "off") {
                lightMode = MODE_OFF;
                lightsOn = false;
                ledcWrite(PWM_CHANNEL, 0);
                Serial.println("Modalità: SEMPRE SPENTE");
            } else if (mode == "timer") {
                lightMode = MODE_TIMER;
                Serial.println("Modalità: TIMER");
            }
            saveSettings();
            request->send(200, "text/plain", "OK");
        } else {
            request->send(400, "text/plain", "Parametro mancante");
        }
    });

    // Route per impostare il timer
    server.on("/timer", HTTP_GET, [](AsyncWebServerRequest *request){
        if (request->hasParam("start") && request->hasParam("end")) {
            String start = request->getParam("start")->value();
            String end = request->getParam("end")->value();

            // Parse start time (formato HH:MM)
            timerStartHour = start.substring(0, 2).toInt();
            timerStartMinute = start.substring(3, 5).toInt();

            // Parse end time
            timerEndHour = end.substring(0, 2).toInt();
            timerEndMinute = end.substring(3, 5).toInt();

            Serial.printf("Timer impostato: %02d:%02d - %02d:%02d\n",
                         timerStartHour, timerStartMinute, timerEndHour, timerEndMinute);

            saveSettings();
            request->send(200, "text/plain", "OK");
        } else {
            request->send(400, "text/plain", "Parametri mancanti");
        }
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

    // Route per modificare il duty cycle del lampeggio
    server.on("/blink/duty", HTTP_GET, [](AsyncWebServerRequest *request){
        if (request->hasParam("value")) {
            blinkDutyCycle = request->getParam("value")->value().toInt();
            if (blinkDutyCycle < 0) blinkDutyCycle = 0;
            if (blinkDutyCycle > 100) blinkDutyCycle = 100;

            Serial.print("Duty cycle lampeggio impostato a: ");
            Serial.print(blinkDutyCycle);
            Serial.println("%");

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
        json += "\",\"mode\":\"";
        json += (lightMode == MODE_ON ? "on" : (lightMode == MODE_TIMER ? "timer" : "off"));
        json += "\",\"brightness\":";
        json += brightness;
        json += ",\"blink\":";
        json += blinkEnabled ? "true" : "false";
        json += ",\"blinkFreq\":";
        json += String(blinkFrequency, 1);
        json += ",\"blinkDuty\":";
        json += blinkDutyCycle;
        json += ",\"time\":\"";
        json += getTimeOnly();
        json += "\",\"datetime\":\"";
        json += getFormattedTime();
        json += "\",\"timerStart\":\"";
        char timeBuffer[6];
        sprintf(timeBuffer, "%02d:%02d", timerStartHour, timerStartMinute);
        json += timeBuffer;
        json += "\",\"timerEnd\":\"";
        sprintf(timeBuffer, "%02d:%02d", timerEndHour, timerEndMinute);
        json += timeBuffer;
        json += "\"}";
        request->send(200, "application/json", json);
    });

    // Avvia il server
    server.begin();
    Serial.println("Server HTTP avviato");
}

void loop() {
    // Gestisce le richieste OTA
    ArduinoOTA.handle();

    unsigned long currentMillis = millis();

    // Riconnessione automatica WiFi
    static unsigned long lastWiFiCheck = 0;
    if (currentMillis - lastWiFiCheck >= 30000) {  // Controlla ogni 30 secondi
        lastWiFiCheck = currentMillis;

        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("WiFi disconnesso! Tentativo di riconnessione...");
            WiFi.disconnect();
            delay(100);
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

            int tentativo = 0;
            while (WiFi.status() != WL_CONNECTED && tentativo < 20) {
                delay(500);
                Serial.print(".");
                tentativo++;
            }

            if (WiFi.status() == WL_CONNECTED) {
                Serial.println("\nWiFi riconnesso!");
                Serial.print("Indirizzo IP: ");
                Serial.println(WiFi.localIP());
            } else {
                Serial.println("\nRiconnessione fallita, riproverò tra 30 secondi");
            }
        }
    }

    // Gestione modalità timer
    static unsigned long lastTimerCheck = 0;
    if (lightMode == MODE_TIMER && currentMillis - lastTimerCheck >= 1000) {
        lastTimerCheck = currentMillis;

        struct tm timeinfo;
        if (getLocalTime(&timeinfo)) {
            int currentMinutes = timeinfo.tm_hour * 60 + timeinfo.tm_min;
            int startMinutes = timerStartHour * 60 + timerStartMinute;
            int endMinutes = timerEndHour * 60 + timerEndMinute;

            bool shouldBeOn;
            if (startMinutes <= endMinutes) {
                // Normale: es. 18:00 - 23:00
                shouldBeOn = (currentMinutes >= startMinutes && currentMinutes < endMinutes);
            } else {
                // Attraversa mezzanotte: es. 22:00 - 02:00
                shouldBeOn = (currentMinutes >= startMinutes || currentMinutes < endMinutes);
            }

            if (shouldBeOn && !lightsOn) {
                lightsOn = true;
                Serial.println("Timer: Luci accese");
            } else if (!shouldBeOn && lightsOn) {
                lightsOn = false;
                ledcWrite(PWM_CHANNEL, 0);
                Serial.println("Timer: Luci spente");
            }
        }
    }

    // Gestione lampeggio
    if (lightsOn && blinkEnabled) {
        unsigned long period = 1000.0 / blinkFrequency;  // Periodo totale in ms
        unsigned long onTime = (period * blinkDutyCycle) / 100.0;  // Tempo ON basato sul duty cycle
        unsigned long offTime = period - onTime;  // Tempo OFF

        unsigned long interval = blinkState ? onTime : offTime;

        if (currentMillis - lastBlinkTime >= interval) {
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

        // Data e ora
        Serial.print("[");
        Serial.print(getFormattedTime());
        Serial.print("] ");

        // Stato WiFi
        Serial.print("WiFi: ");
        if (WiFi.status() == WL_CONNECTED) {
            Serial.print("Connesso");
            Serial.print(" (RSSI: ");
            Serial.print(WiFi.RSSI());
            Serial.print(" dBm)");
        } else {
            Serial.print("Disconnesso");
        }

        Serial.print(" - IP: ");
        Serial.print(WiFi.localIP());

        Serial.print(" - Modalità: ");
        if (lightMode == MODE_ON) Serial.print("ON");
        else if (lightMode == MODE_OFF) Serial.print("OFF");
        else {
            Serial.printf("TIMER (%02d:%02d-%02d:%02d)",
                         timerStartHour, timerStartMinute, timerEndHour, timerEndMinute);
        }

        Serial.print(" - Luci: ");
        Serial.print(lightsOn ? "ACCESE" : "SPENTE");

        if (blinkEnabled) {
            Serial.print(" - Lampeggio: ");
            Serial.print(blinkFrequency);
            Serial.print(" Hz (");
            Serial.print(blinkDutyCycle);
            Serial.print("%)");
        }
        Serial.println();
    }

    delay(10);
}
