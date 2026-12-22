#pragma once
#include <Arduino.h>
#include <ESPAsyncWebServer.h>

// Password della rete WiFi di configurazione (minimo 8 caratteri)
#ifndef PORTALE_PASSWORD
#define PORTALE_PASSWORD "natale2024"
#endif

// Nome predefinito del dispositivo: http://luci-natale.local
#define NOME_PREDEFINITO "luci-natale"

// Carica la configurazione salvata, avvia la connessione (senza bloccare) e
// registra le pagine /wifi. I valori predefiniti si usano solo se dalla pagina
// non è mai stata salvata una rete.
void reteBegin(AsyncWebServer &server, const char *ssidPredefinito, const char *passwordPredefinita);

// Da chiamare a ogni giro di loop(): riconnessione, portale, mDNS e OTA
void reteLoop();

// Nome del dispositivo (senza ".local")
const String &reteNome();
