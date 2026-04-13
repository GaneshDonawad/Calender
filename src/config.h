#pragma once

// WiFi Credentials
#define WIFI_SSID       "Himalayan411"
#define WIFI_PASSWORD   "ABCD1234"

// API Endpoint
#define CALENDAR_API_URL "https://ganudonawad.app.n8n.cloud/webhook/calender"

// OLED Display (I2C)
#define OLED_SDA        4   // D4
#define OLED_SCL        5   // D5
#define OLED_WIDTH      128
#define OLED_HEIGHT     64
#define OLED_ADDRESS    0x3C

// Timings
#define WIFI_TIMEOUT_MS     15000
#define API_REFRESH_MS      300000  // Refresh every 5 minutes
#define SCROLL_DELAY_MS     3000    // Delay between scroll steps
