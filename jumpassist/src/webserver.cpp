#include "webserver.h"
#include "config.h"
#include "storage.h"
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiAP.h>
#include <SD.h>

// Simple web server implementation
static WiFiServer server(80);
static bool server_running = false;
static String ip_address = "";

// HTML template for file browser
const char INDEX_HTML[] = R"rawliteral(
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
        .stats { color: #888; font-size: 14px; margin-top: 10px; }
    </style>
</head>
<body>
    <h1>JumpAssist</h1>
    <p>Pferdesprung-Analyse System</p>
    <p>WiFi IP: )rawliteral";

const char INDEX_HTML_END[] = R"rawliteral(</p>
    <h2>Sessions</h2>
    <div id="sessions">Loading...</div>
    <script>
        async function loadSessions() {
            const res = await fetch('/api/sessions');
            const sessions = await res.json();
            const container = document.getElementById('sessions');
            container.innerHTML = '';
            if (sessions.length === 0) {
                container.innerHTML = '<p>No sessions found.</p>';
                return;
            }
            for (const session of sessions) {
                const div = document.createElement('div');
                div.className = 'session';
                div.innerHTML = '<h3>' + session.name + '</h3>' +
                    '<div class="files">' +
                    session.files.map(f => '<a class="file" href="/download' + session.path + '/' + f + '">' + f + '</a>').join('') +
                    '</div>';
                container.appendChild(div);
            }
        }
        loadSessions();
    </script>
</body>
</html>
)rawliteral";

void handleClient(WiFiClient& client) {
    String request = "";
    unsigned long timeout = millis() + 3000;

    while (client.connected() && millis() < timeout) {
        if (client.available()) {
            char c = client.read();
            request += c;
            if (request.endsWith("\r\n\r\n")) break;
        }
    }

    if (request.length() == 0) {
        client.stop();
        return;
    }

    // Parse request line
    int space1 = request.indexOf(' ');
    int space2 = request.indexOf(' ', space1 + 1);
    String method = request.substring(0, space1);
    String path = request.substring(space1 + 1, space2);

    Serial.printf("[WEB] %s %s\n", method.c_str(), path.c_str());

    if (path == "/" || path == "/index.html") {
        // Serve index page
        client.println("HTTP/1.1 200 OK");
        client.println("Content-Type: text/html");
        client.println("Connection: close");
        client.println();
        client.print(INDEX_HTML);
        client.print(ip_address);
        client.print(INDEX_HTML_END);
    }
    else if (path == "/api/sessions") {
        // List sessions as JSON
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

                    bool firstFile = true;
                    File file;
                    while ((file = session.openNextFile())) {
                        if (!firstFile) json += ",";
                        firstFile = false;
                        json += "\"" + String(file.name()) + "\"";
                        file.close();
                    }
                    json += "]}";
                }
                session.close();
            }
            root.close();
        }
        json += "]";

        client.println("HTTP/1.1 200 OK");
        client.println("Content-Type: application/json");
        client.println("Connection: close");
        client.println();
        client.print(json);
    }
    else if (path.startsWith("/download/")) {
        // Serve file from SD card
        String filePath = path.substring(9);  // Remove "/download"
        if (SD.exists(filePath)) {
            File file = SD.open(filePath);
            if (file && !file.isDirectory()) {
                client.println("HTTP/1.1 200 OK");
                client.println("Content-Type: application/octet-stream");
                client.printf("Content-Length: %d\r\n", file.size());
                client.println("Connection: close");
                client.println();

                uint8_t buf[1024];
                while (file.available()) {
                    int len = file.read(buf, sizeof(buf));
                    client.write(buf, len);
                }
                file.close();
            } else {
                client.println("HTTP/1.1 500 Error");
                client.println("Connection: close");
                client.println();
            }
        } else {
            client.println("HTTP/1.1 404 Not Found");
            client.println("Connection: close");
            client.println();
            client.println("File not found");
        }
    }
    else {
        client.println("HTTP/1.1 404 Not Found");
        client.println("Connection: close");
        client.println();
    }

    client.stop();
}

bool webserver_init() {
    // Start WiFi Access Point
    WiFi.mode(WIFI_AP);
    WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);

    ip_address = WiFi.softAPIP().toString();
    Serial.printf("[WIFI] AP started: %s\n", WIFI_SSID);
    Serial.printf("[WIFI] IP: %s\n", ip_address.c_str());

    server.begin();
    server_running = true;
    Serial.println("[WEB] Server started on port 80");

    // Start background task to handle clients
    xTaskCreatePinnedToCore(
        [](void* param) {
            while (true) {
                WiFiClient client = server.available();
                if (client) {
                    handleClient(client);
                }
                vTaskDelay(pdMS_TO_TICKS(10));
            }
        },
        "WebServer",
        8192,
        NULL,
        1,
        NULL,
        0
    );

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
        server.stop();
        server_running = false;
    }
}

String webserver_get_ip() {
    return ip_address;
}

bool webserver_is_client_connected() {
    return WiFi.softAPgetStationNum() > 0;
}
