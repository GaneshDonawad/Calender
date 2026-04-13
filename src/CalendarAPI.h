#pragma once

#include <Arduino.h>
#include <vector>
#include "DisplayManager.h"

class CalendarAPI {
public:
    CalendarAPI();

    // Fetch agenda from n8n webhook. Returns true on success.
    bool fetch(String& outDate, std::vector<AgendaItem>& outItems);

private:
    String _parseDate(const String& raw);
    bool   _parseLine(const String& line, AgendaItem& item);
};
