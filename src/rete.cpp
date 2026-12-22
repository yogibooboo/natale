#include "rete.h"
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>

static const unsigned long ATTESA_PORTALE = 60000;            // Offline da 1 minuto: apri il portale
static const unsigned long RIPROVA_NORMALE = 15000;
static const unsigned long RIPROVA_PORTALE = 30000;
static const unsigned long RIPROVA_PORTALE_IN_USO = 300000;   // I tentativi disturbano chi è collegato al portale
static const unsigned long ATTESA_RIAVVIO = 2000;
static const unsigned long ATTESA_SCANSIONE = 300;            // La scansione sposta la radio: prima deve partire la risposta HTTP
static const uint32_t SCANSIONE_MS_CANALE = 120;
static const size_t NOME_MAX = 20;                            // Il nome della rete di setup deve stare in 32 caratteri

static String ssid;
static String password;
static String nome;

static DNSServer dns;
static bool portaleAttivo = false;
static bool eraConnesso = false;
static bool serviziAvviati = false;
static unsigned long ultimaConnessione = 0;
static unsigned long ultimoTentativo = 0;
static volatile bool riavvioRichiesto = false;
static volatile unsigned long richiestaRiavvio = 0;
static volatile bool scansioneRichiesta = false;
static volatile unsigned long richiestaScansione = 0;

static const char wifi_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Impostazioni WiFi</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            text-align: center;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 20px;
            min-height: 100vh;
            margin: 0;
            box-sizing: border-box;
        }
        .container {
            max-width: 400px;
            margin: 0 auto;
            background: rgba(255, 255, 255, 0.1);
            padding: 20px;
            border-radius: 20px;
        }
        h1 { font-size: 1.4em; margin: 5px 0 15px; }
        label { display: block; text-align: left; margin: 15px 0 5px; font-weight: bold; }
        input[type="text"], input[type="password"] {
            width: 100%;
            box-sizing: border-box;
            padding: 12px;
            font-size: 16px;
            border: none;
            border-radius: 8px;
        }
        .nota { text-align: left; font-size: 0.85em; margin: 5px 0; }
        .mostra { font-weight: normal; margin: 8px 0; }
        .rete {
            display: flex;
            justify-content: space-between;
            width: 100%;
            padding: 12px;
            margin: 5px 0;
            font-size: 15px;
            color: white;
            background: rgba(255, 255, 255, 0.2);
            border: none;
            border-radius: 8px;
            cursor: pointer;
        }
        .salva {
            width: 100%;
            margin-top: 20px;
            padding: 15px;
            font-size: 16px;
            color: white;
            background: #2e7d32;
            border: none;
            border-radius: 10px;
            cursor: pointer;
        }
        #esito { margin-top: 15px; line-height: 1.5; }
        a { color: white; }
    </style>
</head>
<body>
    <div class="container">
        <h1>📶 WiFi e nome dispositivo</h1>
        <div id="stato">Caricamento...</div>
        <form id="modulo">
            <label>Reti trovate</label>
            <div id="reti">Ricerca in corso...</div>
            <button type="button" class="rete" id="cerca" style="justify-content:center">🔄 Cerca di nuovo</button>

            <label for="ssid">Nome rete WiFi</label>
            <input type="text" id="ssid" maxlength="32" autocapitalize="none" autocorrect="off" required>

            <label for="pass">Password WiFi</label>
            <input type="password" id="pass" maxlength="64" autocomplete="off">
            <label class="mostra"><input type="checkbox" id="mostra"> Mostra password</label>
            <div class="nota" id="notaPass"></div>

            <label for="nome">Nome dispositivo</label>
            <input type="text" id="nome" maxlength="20" autocapitalize="none" autocorrect="off" required>
            <div class="nota">Indirizzo: <b>http://<span id="anteprima"></span>.local</b><br>
            Lettere, numeri e trattini. Usa un nome diverso per ogni dispositivo.</div>

            <button type="submit" class="salva">💾 Salva e riavvia</button>
        </form>
        <div id="esito"></div>
        <p><a href="/">← Controllo luci</a></p>
    </div>
    <script>
        const $ = id => document.getElementById(id);
        let ssidSalvato = '';

        function aggiornaNote() {
            $('anteprima').textContent = $('nome').value.trim().toLowerCase();
            $('notaPass').textContent = ssidSalvato && $('ssid').value === ssidSalvato
                ? 'Lascia vuoto per mantenere la password attuale.'
                : 'Lascia vuoto solo se la rete è senza password.';
        }

        function cercaReti() {
            fetch('/wifi/scan').then(r => r.json()).then(d => {
                if (d.scanning) { setTimeout(cercaReti, 1500); return; }
                const viste = new Set();
                $('reti').textContent = '';
                d.networks.sort((a, b) => b.rssi - a.rssi).forEach(n => {
                    if (!n.ssid || viste.has(n.ssid)) return;
                    viste.add(n.ssid);
                    const b = document.createElement('button');
                    b.type = 'button';
                    b.className = 'rete';
                    const s = document.createElement('span');
                    s.textContent = (n.open ? '' : '🔒 ') + n.ssid;
                    const p = document.createElement('span');
                    p.textContent = n.rssi + ' dBm';
                    b.append(s, p);
                    b.onclick = () => { $('ssid').value = n.ssid; aggiornaNote(); $('pass').focus(); };
                    $('reti').append(b);
                });
                if (!viste.size) $('reti').textContent = 'Nessuna rete trovata';
            }).catch(() => setTimeout(cercaReti, 3000));
        }

        $('cerca').onclick = () => { $('reti').textContent = 'Ricerca in corso...'; cercaReti(); };
        $('mostra').onchange = e => { $('pass').type = e.target.checked ? 'text' : 'password'; };
        $('ssid').oninput = $('nome').oninput = aggiornaNote;

        $('modulo').onsubmit = e => {
            e.preventDefault();
            const nome = $('nome').value.trim().toLowerCase();
            const rete = $('ssid').value;
            fetch('/wifi/save', {
                method: 'POST',
                body: new URLSearchParams({ ssid: rete, pass: $('pass').value, host: nome })
            }).then(async r => {
                const testo = await r.text();
                if (!r.ok) { $('esito').textContent = '❌ ' + testo; return; }
                $('modulo').style.display = 'none';
                $('esito').textContent = '✅ Salvato, riavvio in corso. Ricollega il telefono alla rete "' + rete +
                    '" e apri http://' + nome + '.local - Se la connessione non riesce, dopo circa un minuto ricompare la rete di configurazione.';
            }).catch(() => { $('esito').textContent = '❌ Dispositivo non raggiungibile, riprova.'; });
        };

        fetch('/wifi/info').then(r => r.json()).then(d => {
            ssidSalvato = d.ssid;
            $('ssid').value = d.ssid;
            $('nome').value = d.host;
            $('stato').textContent = d.connected ? 'Connesso a ' + d.ssid + ' (' + d.ip + ')' : 'Non connesso';
            aggiornaNote();
        }).catch(() => { $('stato').textContent = 'Stato non disponibile'; });
        cercaReti();
    </script>
</body>
</html>
)rawliteral";

static String jsonStringa(const String &testo) {
    String out = "\"";
    for (size_t i = 0; i < testo.length(); i++) {
        char c = testo[i];
        if (c == '"' || c == '\\') {
            out += '\\';
            out += c;
        } else if ((uint8_t)c < 0x20) {
            char buffer[7];
            snprintf(buffer, sizeof(buffer), "\\u%04x", c);
            out += buffer;
        } else {
            out += c;
        }
    }
    return out + "\"";
}

static bool nomeValido(const String &n) {
    if (n.length() == 0 || n.length() > NOME_MAX) return false;
    if (n.startsWith("-") || n.endsWith("-")) return false;
    for (size_t i = 0; i < n.length(); i++) {
        char c = n[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
    }
    return true;
}

static void connetti() {
    ultimoTentativo = millis();
    if (ssid.length() == 0) return;
    Serial.printf("Connessione al WiFi: %s\n", ssid.c_str());
    WiFi.begin(ssid.c_str(), password.length() ? password.c_str() : nullptr);
}

// Serve sia sulla rete di casa sia su quella di configurazione
static void avviaServizi() {
    if (serviziAvviati) return;
    serviziAvviati = true;
    ArduinoOTA.begin();    // Avvia anche mDNS con il nome del dispositivo
    MDNS.addService("http", "tcp", 80);
    Serial.printf("Dispositivo raggiungibile su http://%s.local\n", nome.c_str());
}

static void avviaPortale() {
    // Le ultime cifre del MAC distinguono due dispositivi ancora da configurare
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char suffisso[12];
    snprintf(suffisso, sizeof(suffisso), "-setup-%02X%02X", mac[4], mac[5]);
    String retePortale = nome + suffisso;

    if (!WiFi.softAP(retePortale.c_str(), PORTALE_PASSWORD)) {
        Serial.println("ERRORE: impossibile creare la rete di configurazione");
        return;
    }
    dns.start(53, "*", WiFi.softAPIP());
    portaleAttivo = true;
    avviaServizi();
    Serial.printf("Rete di configurazione attiva: %s - http://%s/wifi\n",
                  retePortale.c_str(), WiFi.softAPIP().toString().c_str());
}

static void fermaPortale() {
    dns.stop();
    WiFi.softAPdisconnect(true);
    portaleAttivo = false;
    Serial.println("Rete di configurazione disattivata");
}

static void gestisciScan(AsyncWebServerRequest *request) {
    int n = WiFi.scanComplete();
    if (n < 0) {
        if (n == WIFI_SCAN_FAILED && !scansioneRichiesta) {
            richiestaScansione = millis();
            scansioneRichiesta = true;
        }
        request->send(200, "application/json", "{\"scanning\":true}");
        return;
    }
    String json = "{\"scanning\":false,\"networks\":[";
    for (int i = 0; i < n; i++) {
        if (i) json += ",";
        json += "{\"ssid\":" + jsonStringa(WiFi.SSID(i));
        json += ",\"rssi\":" + String(WiFi.RSSI(i));
        json += ",\"open\":";
        json += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false";
        json += "}";
    }
    json += "]}";
    WiFi.scanDelete();
    request->send(200, "application/json", json);
}

static void gestisciSalva(AsyncWebServerRequest *request) {
    if (!request->hasParam("ssid", true) || !request->hasParam("pass", true) || !request->hasParam("host", true)) {
        request->send(400, "text/plain", "Parametri mancanti");
        return;
    }
    String nuovoSsid = request->getParam("ssid", true)->value();
    String nuovaPass = request->getParam("pass", true)->value();
    String nuovoNome = request->getParam("host", true)->value();
    nuovoNome.trim();
    nuovoNome.toLowerCase();

    if (nuovoSsid.length() == 0 || nuovoSsid.length() > 32) {
        request->send(400, "text/plain", "Nome della rete non valido");
        return;
    }
    if (nuovaPass.length() != 0 && (nuovaPass.length() < 8 || nuovaPass.length() > 64)) {
        request->send(400, "text/plain", "La password WiFi deve avere almeno 8 caratteri");
        return;
    }
    if (!nomeValido(nuovoNome)) {
        request->send(400, "text/plain", "Nome dispositivo non valido: solo lettere, numeri e trattini (max 20)");
        return;
    }
    // Stessa rete e password vuota: mantieni quella salvata
    if (nuovaPass.length() == 0 && nuovoSsid == ssid) nuovaPass = password;

    Preferences prefs;
    bool ok = prefs.begin("rete", false);
    if (ok) {
        ok = prefs.putString("ssid", nuovoSsid) > 0;
        prefs.putString("pass", nuovaPass);
        ok = ok && prefs.getString("pass", "") == nuovaPass;
        ok = ok && prefs.putString("nome", nuovoNome) > 0;
        prefs.end();
    }
    if (!ok) {
        request->send(500, "text/plain", "Errore durante il salvataggio");
        return;
    }
    request->send(200, "text/plain", "OK");
    richiestaRiavvio = millis();
    riavvioRichiesto = true;
}

void reteBegin(AsyncWebServer &server, const char *ssidPredefinito, const char *passwordPredefinita) {
    Preferences prefs;
    if (prefs.begin("rete", true)) {   // Fallisce se non è mai stato salvato nulla
        ssid = prefs.getString("ssid", "");
        password = prefs.getString("pass", "");
        nome = prefs.getString("nome", "");
        prefs.end();
    }
    if (ssid.length() == 0 && strcmp(ssidPredefinito, "TUO_SSID") != 0) {
        ssid = ssidPredefinito;
        password = passwordPredefinita;
    }
    if (!nomeValido(nome)) nome = NOME_PREDEFINITO;

    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);      // La riconnessione è gestita in reteLoop()
    WiFi.setHostname(nome.c_str());    // Nome comunicato al router: va impostato prima di mode()
    WiFi.mode(WIFI_STA);
    ArduinoOTA.setHostname(nome.c_str());

    ultimaConnessione = millis();
    connetti();

    // Le route più specifiche vanno prima: "/wifi" corrisponde anche a "/wifi/..."
    server.on("/wifi/scan", HTTP_GET, gestisciScan);
    server.on("/wifi/info", HTTP_GET, [](AsyncWebServerRequest *request) {
        bool connesso = WiFi.status() == WL_CONNECTED;
        String json = "{\"ssid\":" + jsonStringa(ssid);
        json += ",\"host\":" + jsonStringa(nome);
        json += ",\"connected\":";
        json += connesso ? "true" : "false";
        json += ",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
        request->send(200, "application/json", json);
    });
    server.on("/wifi/save", HTTP_POST, gestisciSalva);
    server.on("/wifi", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send(200, "text/html", wifi_html);
    });

    // Chi è collegato alla rete di configurazione viene portato alla pagina WiFi:
    // è ciò che la fa aprire da sola su telefoni e PC
    server.onNotFound([](AsyncWebServerRequest *request) {
        if (portaleAttivo && request->client()->localIP() == WiFi.softAPIP()) {
            request->redirect("http://" + WiFi.softAPIP().toString() + "/wifi");
        } else {
            request->send(404, "text/plain", "Pagina non trovata");
        }
    });
}

void reteLoop() {
    unsigned long adesso = millis();

    if (riavvioRichiesto && adesso - richiestaRiavvio >= ATTESA_RIAVVIO) {
        Serial.println("Nuova configurazione di rete, riavvio...");
        ESP.restart();
    }

    if (scansioneRichiesta && adesso - richiestaScansione >= ATTESA_SCANSIONE) {
        WiFi.scanNetworks(true, false, false, SCANSIONE_MS_CANALE);
        scansioneRichiesta = false;
    }

    if (WiFi.status() == WL_CONNECTED) {
        ultimaConnessione = adesso;
        if (!eraConnesso) {
            eraConnesso = true;
            Serial.printf("WiFi connesso! IP: %s\n", WiFi.localIP().toString().c_str());
            if (portaleAttivo) fermaPortale();
            avviaServizi();
        }
    } else {
        if (eraConnesso) {
            eraConnesso = false;
            Serial.println("WiFi disconnesso!");
        }
        if (!portaleAttivo && (ssid.length() == 0 || adesso - ultimaConnessione >= ATTESA_PORTALE)) {
            avviaPortale();
        }
        unsigned long intervallo = RIPROVA_NORMALE;
        if (portaleAttivo) {
            intervallo = WiFi.softAPgetStationNum() > 0 ? RIPROVA_PORTALE_IN_USO : RIPROVA_PORTALE;
        }
        if (adesso - ultimoTentativo >= intervallo && WiFi.scanComplete() != WIFI_SCAN_RUNNING) {
            connetti();
        }
    }

    if (portaleAttivo) dns.processNextRequest();
    if (serviziAvviati) ArduinoOTA.handle();
}

const String &reteNome() {
    return nome;
}
