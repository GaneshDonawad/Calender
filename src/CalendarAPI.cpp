#include "CalendarAPI.h"
#include "config.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

CalendarAPI::CalendarAPI() {}

bool CalendarAPI::fetch(String& outDate, std::vector<AgendaItem>& outItems) {
    outItems.clear();
    outDate = "";

    WiFiClientSecure client;
    client.setInsecure();  // Skip SSL cert verification for simplicity

    HTTPClient http;
    http.begin(client, CALENDAR_API_URL);
    http.setTimeout(10000);

    Serial.println("[API] GET " + String(CALENDAR_API_URL));
    int code = http.GET();
    Serial.printf("[API] HTTP %d\n", code);

    if (code != 200) {
        Serial.printf("[API] Error: HTTP %d\n", code);
        http.end();
        return false;
    }

    String body = http.getString();
    http.end();

    Serial.println("[API] Response:");
    Serial.println(body);

    // ── Parse the response ────────────────────────────────────────────────
    // Expected format (plain text from n8n):
    //   Date: 13/4/2026
    //   1. Title (06:00 am - 07:00 am)
    //   2. Another Title (07:30 am - 08:30 am)
    //   ...
    //
    // Also handles JSON array of objects like:
    //   [{"date":"13/4/2026","title":"ABCD","time":"06:00 am - 07:00 am"}, ...]

    body.trim();

    // --- Try JSON first ---
    if (body.startsWith("[") || body.startsWith("{")) {
        // Simple manual JSON parse (avoid heavy lib)
        // Look for "date" field
        int datePos = body.indexOf("\"date\"");
        if (datePos != -1) {
            int colon = body.indexOf(':', datePos);
            int q1 = body.indexOf('"', colon + 1);
            int q2 = body.indexOf('"', q1 + 1);
            if (q1 != -1 && q2 != -1) {
                outDate = "Date: " + body.substring(q1 + 1, q2);
            }
        }

        // Extract all title+time pairs
        int pos = 0;
        while (true) {
            int titlePos = body.indexOf("\"title\"", pos);
            if (titlePos == -1) break;

            AgendaItem item;

            // title
            int c1 = body.indexOf(':', titlePos);
            int tq1 = body.indexOf('"', c1 + 1);
            int tq2 = body.indexOf('"', tq1 + 1);
            if (tq1 == -1 || tq2 == -1) { pos = titlePos + 1; continue; }
            item.title = body.substring(tq1 + 1, tq2);

            // time (look nearby)
            int timePos = body.indexOf("\"time\"", titlePos);
            int nextObj = body.indexOf("\"title\"", titlePos + 1);
            if (timePos != -1 && (nextObj == -1 || timePos < nextObj)) {
                int c2 = body.indexOf(':', timePos);
                int mq1 = body.indexOf('"', c2 + 1);
                int mq2 = body.indexOf('"', mq1 + 1);
                if (mq1 != -1 && mq2 != -1) {
                    item.timeRange = body.substring(mq1 + 1, mq2);
                }
            }

            outItems.push_back(item);
            pos = tq2 + 1;
        }

        if (!outItems.empty()) return true;
    }

    // --- Plain text parse ---
    // Split by newlines
    int start = 0;
    while (start < (int)body.length()) {
        int end = body.indexOf('\n', start);
        if (end == -1) end = body.length();

        String line = body.substring(start, end);
        line.trim();
        start = end + 1;

        if (line.length() == 0) continue;

        // Date line
        if (line.startsWith("Date:")) {
            outDate = line;
            continue;
        }

        // Agenda item: "1. Title (HH:MM am - HH:MM am)"
        AgendaItem item;
        if (_parseLine(line, item)) {
            outItems.push_back(item);
        }
    }

    return !outItems.empty() || outDate.length() > 0;
}

bool CalendarAPI::_parseLine(const String& line, AgendaItem& item) {
    // Pattern: "<number>. <title> (<time range>)"
    // Find the ". " separator after the number
    int dotPos = line.indexOf(". ");
    if (dotPos == -1 || dotPos > 3) return false;

    // Check that everything before dot is a digit
    for (int i = 0; i < dotPos; i++) {
        if (!isDigit(line[i])) return false;
    }

    String rest = line.substring(dotPos + 2);  // "Title (time)"

    // Extract time from parentheses at end
    int parenOpen  = rest.lastIndexOf('(');
    int parenClose = rest.lastIndexOf(')');

    if (parenOpen != -1 && parenClose > parenOpen) {
        item.title     = rest.substring(0, parenOpen);
        item.title.trim();
        item.timeRange = rest.substring(parenOpen + 1, parenClose);
        item.timeRange.trim();
    } else {
        // No parens — just use whole rest as title
        item.title = rest;
        item.title.trim();
        item.timeRange = "";
    }

    return item.title.length() > 0;
}
