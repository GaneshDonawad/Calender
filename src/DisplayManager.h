#pragma once

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <vector>

struct AgendaItem {
    String title;
    String timeRange;
};

class DisplayManager {
public:
    DisplayManager();
    bool begin();

    void showBootScreen();
    void showConnecting();
    void showFetching();
    void showError(const String& msg);
    void showAgenda(const String& date, const std::vector<AgendaItem>& items);

    // Call in loop() to handle auto-scroll
    void update();

private:
    Adafruit_SSD1306 _display;

    String _date;
    std::vector<AgendaItem> _items;

    int _scrollOffset;         // current item index for scrolling
    unsigned long _lastScroll;

    void _drawHeader(const String& date);
    void _drawItems(int startIdx);
    void _centerText(const String& text, int y, uint8_t size = 1);
};
