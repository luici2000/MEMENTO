#include "webserver.h"
#include "config.h"
#include "storage.h"
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <SD.h>

static AsyncWebServer server(80);
static bool server_running = false;
static String ip_address = "";

// HTML template for file browser
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>JumpAssist - File Browser</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; background: #1a1a2e; color: #eee; }
        h1 { color: #00d4ff; }
        .session { background: #16213e; padding: 15px; margin: 10px 0; border-radius: 8px; }
        .session h3 { margin: 0 0 10px 0; color: #00d4ff; }
        .files { display: flex; flex-wrap: wrap; gap: 10px; }
        .file { background: #0f3460; padding: 8px 15px; border-radius: 5px; text-decoration: none; color: #fff; }
        .file:hover { background: #00d4ff; color: #000; }
        .download-all { background: #00d4ff; color: #000; padding: 10px 20px; border: none; border-radius: 5px; cursor: pointer; font-size: 16px; }
        .stats { color: #888; font-size: 14px; margin-top: 10px; }
    </style>
</head>
<body>
    <h1>JumpAssist</h1>
    <p>Pferdesprung-Analyse System</p>
    <div id="sessions"></div>
    <script>
        async function loadSessions() {
            const res = await fetch('/api/sessions');
            const sessions = await res.json();
            const container = document.getElementById('sessions');
            container.innerHTML = '';

            for (const session of sessions) {
                const div = document.createElement('div');
                div.className = 'session';
                div.innerHTML = `
                    <h3>${session.name}</h3>
                    <div class="files">
                        ${session.files.map(f => `<a class="file" href="/download${session.path}/${f}">${f}</a>`).join('')}
                    </div>
                    <div class="stats">
                        ${session.meta ? `Duration: ${(session.meta.duration_ms/1000).toFixed(1)}s | Frames: ${session.meta.video_frames} | FPS: ${session.meta.actual_fps?.toFixed(1) || 'N/A'}` : ''}
                    </div>
                `;
                container.appendChild(div);
            }
        }
        loadSessions();
    </script>
</body>
</html>
)rawliteral";

bool webserver_init() {
    // Start WiFi Access Point
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);

    ip_address = WiFi.softAPIP().toString();
    Serial.printf("[WIFI] AP started: %s\n", WIFI_SSID);
    Serial.printf("[WIFI] IP: %s\n", ip_address.c_str());

    // Serve index page
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
        request->send_P(200, "text/html", INDEX_HTML);
    });

    // API: List sessions
    server.on("/api/sessions", HTTP_GET, [](AsyncWebServerRequest *request) {
        String json = "[";
        File root = SD.open(SESSION_PATH);
        bool first = true;

        if (root && root.isDirectory()) {
            File session;
            while ((session = root.openNextFile())) {
                if (session.isDirectory()) {
                    if (!first) json += ",";
                    first = false;

                    json += "{\"name\":\"" + String(session.name()) + "\",";
                    json += "\"path\":\"" + String(SESSION_PATH) + "/" + String(session.name()) + "\",";
                    json += "\"files\":[";

                    // List files in session
                    bool firstFile = true;
                    File file;
                    while ((file = session.openNextFile())) {
                        if (!firstFile) json += ",";
                        firstFile = false;
                        json += "\"" + String(file.name()) + "\"";
                        file.close();
                    }
                    json += "],";

                    // Try to read meta.json
                    String metaPath = String(SESSION_PATH) + "/" + String(session.name()) + "/meta.json";
                    File meta = SD.open(metaPath);
                    if (meta) {
                        json += "\"meta\":";
                        while (meta.available()) {
                            json += (char)meta.read();
                        }
                        meta.close();
                    } else {
                        json += "\"meta\":null";
                    }
                    json += "}";
                }
                session.close();
            }
            root.close();
        }

        json += "]";
        request->send(200, "application/json", json);
    });

    // Download files
    server.on("/download/*", HTTP_GET, [](AsyncWebServerRequest *request) {
        String path = request->url().substring(9);  // Remove "/download"
        if (!path.startsWith("/")) path = "/" + path;

        if (SD.exists(path)) {
            request->send(SD, path, "application/octet-stream");
        } else {
            request->send(404, "text/plain", "File not found");
        }
    });

    // Delete session
    server.on("/api/delete", HTTP_POST, [](AsyncWebServerRequest *request) {
        if (request->hasParam("path", true)) {
            String path = request->getParam("path", true)->value();
            if (storage_delete_session(path.c_str())) {
                request->send(200, "application/json", "{\"success\":true}");
            } else {
                request->send(500, "application/json", "{\"success\":false}");
            }
        } else {
            request->send(400, "application/json", "{\"error\":\"Missing path\"}");
        }
    });

    server.begin();
    server_running = true;
    Serial.println("[WEB] Server started on port 80");

    return true;
}

void webserver_start() {
    if (!server_running) {
        server.begin();
        server_running = true;
    }
}

void webserver_stop() {
    if (server_running) {
        server.end();
        server_running = false;
    }
}

String webserver_get_ip() {
    return ip_address;
}

bool webserver_is_client_connected() {
    return WiFi.softAPgetStationNum() > 0;
}
