#include "DisplayManager.h"
#include "config.h"

DisplayManager::DisplayManager()
    : _display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1),
      _scrollOffset(0),
      _lastScroll(0)
{}

bool DisplayManager::begin() {
    Wire.begin(OLED_SDA, OLED_SCL);
    if (!_display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        return false;
    }
    _display.clearDisplay();
    _display.display();
    return true;
}

void DisplayManager::showBootScreen() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);

    // Big "DESK" text
    _display.setTextSize(2);
    _centerText("DESK", 10);

    _display.setTextSize(1);
    _centerText("BUDDY", 32);
    _centerText("Starting up...", 50);

    _display.display();
}

void DisplayManager::showConnecting() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);
    _centerText("Connecting to", 18);
    _centerText("WiFi...", 30);
    _display.display();
}

void DisplayManager::showFetching() {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);
    _centerText("Fetching", 20);
    _centerText("Calendar...", 32);
    _display.display();
}

void DisplayManager::showError(const String& msg) {
    _display.clearDisplay();
    _display.setTextColor(SSD1306_WHITE);
    _display.setTextSize(1);
    _centerText("! ERROR !", 8);

    // Draw a divider line
    _display.drawFastHLine(0, 20, OLED_WIDTH, SSD1306_WHITE);

    // Word-wrap the message across lines
    int y = 26;
    String word, line;
    for (int i = 0; i <= (int)msg.length(); i++) {
        char c = (i < (int)msg.length()) ? msg[i] : ' ';
        if (c == ' ' || c == '\n') {
            if ((line.length() + word.length()) * 6 > OLED_WIDTH) {
                _display.setCursor(0, y);
                _display.print(line);
                y += 10;
                line = word + " ";
            } else {
                line += word + " ";
            }
            word = "";
        } else {
            word += c;
        }
    }
    if (line.length()) {
        _display.setCursor(0, y);
        _display.print(line);
    }
    _display.display();
}

void DisplayManager::showAgenda(const String& date, const std::vector<AgendaItem>& items) {
    _date = date;
    _items = items;
    _scrollOffset = 0;
    _lastScroll = millis();

    _display.clearDisplay();
    _drawHeader(date);
    _drawItems(0);
    _display.display();
}

void DisplayManager::update() {
    if (_items.empty()) return;

    unsigned long now = millis();
    if (now - _lastScroll >= SCROLL_DELAY_MS) {
        _lastScroll = now;

        // Each "page" shows 3 items; advance by 1 each time, wrap around
        int total = (int)_items.size();
        _scrollOffset = (_scrollOffset + 1) % total;

        _display.clearDisplay();
        _drawHeader(_date);
        _drawItems(_scrollOffset);
        _display.display();
    }
}

// ── Private helpers ──────────────────────────────────────────────────────────

void DisplayManager::_drawHeader(const String& date) {
    // Solid header bar
    _display.fillRect(0, 0, OLED_WIDTH, 14, SSD1306_WHITE);
    _display.setTextColor(SSD1306_BLACK);
    _display.setTextSize(1);
    _centerText(date, 3);
    _display.setTextColor(SSD1306_WHITE);
}

void DisplayManager::_drawItems(int startIdx) {
    int total = (int)_items.size();
    if (total == 0) {
        _centerText("No events today!", 36);
        return;
    }

    // Show up to 3 items starting from startIdx (wrapping)
    int shown = min(3, total);
    int y = 17;

    for (int i = 0; i < shown; i++) {
        int idx = (startIdx + i) % total;
        const AgendaItem& item = _items[idx];

        // Item number dot
        _display.fillCircle(5, y + 3, 3, SSD1306_WHITE);
        _display.setTextColor(SSD1306_BLACK);
        String num = String(idx + 1);
        _display.setCursor(5 - (num.length() == 1 ? 2 : 4), y);
        _display.setTextSize(1);
        _display.print(num);
        _display.setTextColor(SSD1306_WHITE);

        // Title (truncate if too long)
        String title = item.title;
        if (title.length() > 14) title = title.substring(0, 13) + ".";
        _display.setCursor(12, y);
        _display.print(title);

        // Time range (right-aligned ish, smaller area)
        _display.setCursor(12, y + 9);
        String tr = item.timeRange;
        if (tr.length() > 20) tr = tr.substring(0, 20);
        _display.print(tr);

        y += 16;
        if (i < shown - 1) {
            _display.drawFastHLine(0, y - 1, OLED_WIDTH, SSD1306_WHITE);
        }
    }

    // Scroll indicator dots at bottom
    if (total > 3) {
        int dotY = 61;
        int dotSpacing = 6;
        int totalDots = total;
        int startX = (OLED_WIDTH - (totalDots * dotSpacing)) / 2;
        for (int i = 0; i < totalDots; i++) {
            if (i == startIdx % total) {
                _display.fillCircle(startX + i * dotSpacing, dotY, 2, SSD1306_WHITE);
            } else {
                _display.drawCircle(startX + i * dotSpacing, dotY, 2, SSD1306_WHITE);
            }
        }
    }
}

void DisplayManager::_centerText(const String& text, int y, uint8_t size) {
    _display.setTextSize(size);
    int16_t x1, y1;
    uint16_t w, h;
    _display.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
    int x = (OLED_WIDTH - w) / 2;
    _display.setCursor(x, y);
    _display.print(text);
}
