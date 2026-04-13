#include <Arduino.h>
#include "config.h"
#include "WiFiManager.h"
#include "CalendarAPI.h"
#include "DisplayManager.h"

// ── Globals ──────────────────────────────────────────────────────────────────
WiFiManager  wifiMgr;
CalendarAPI  calAPI;
DisplayManager display;

String                 gDate;
std::vector<AgendaItem> gItems;

unsigned long lastFetch = 0;
bool          firstBoot  = true;

// ── Forward declarations ──────────────────────────────────────────────────────
void doFetch();

// ── Setup ─────────────────────────────────────────────────────────────────────
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== Desk Buddy Calendar ===");

    // Init OLED
    if (!display.begin()) {
        Serial.println("[OLED] Failed to initialise!");
        // Can't show anything — just loop
        while (true) delay(1000);
    }

    display.showBootScreen();
    delay(1500);

    // Connect WiFi
    display.showConnecting();
    if (!wifiMgr.connect(WIFI_SSID, WIFI_PASSWORD, WIFI_TIMEOUT_MS)) {
        display.showError("WiFi failed!\nCheck SSID/Password");
        // Retry after 30 s
        delay(30000);
        ESP.restart();
    }

    // First fetch
    doFetch();
}

// ── Loop ──────────────────────────────────────────────────────────────────────
void loop() {
    // Auto-scroll agenda on display
    display.update();

    // Periodic refresh
    unsigned long now = millis();
    if (now - lastFetch >= API_REFRESH_MS) {
        doFetch();
    }

    // Reconnect if dropped
    if (!wifiMgr.isConnected()) {
        Serial.println("[WiFi] Lost connection — reconnecting...");
        wifiMgr.connect(WIFI_SSID, WIFI_PASSWORD, WIFI_TIMEOUT_MS);
    }
}

// ── Fetch & display ───────────────────────────────────────────────────────────
void doFetch() {
    lastFetch = millis();
    Serial.println("[Main] Fetching calendar...");
    display.showFetching();

    String newDate;
    std::vector<AgendaItem> newItems;

    if (calAPI.fetch(newDate, newItems)) {
        gDate  = newDate;
        gItems = newItems;
        Serial.printf("[Main] Got %d events\n", (int)gItems.size());
        display.showAgenda(gDate, gItems);
    } else {
        Serial.println("[Main] Fetch failed");
        if (firstBoot) {
            display.showError("API Error\nCheck webhook URL");
        } else {
            // Keep showing old data, don't blank the screen
            display.showAgenda(gDate, gItems);
        }
    }

    firstBoot = false;
}
