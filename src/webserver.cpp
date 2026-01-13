#include "webserver.h"
#include "config.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <ArduinoJson.h>

// HTTP server handle
static httpd_handle_t server = NULL;
volatile uint32_t lastIRCode = 0;

void setLastIRCode(uint32_t code) {
    lastIRCode = code;
}

uint32_t getLastIRCode() {
    return lastIRCode;
}

// HTML page
const char indexHtml[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>IR Remote Config</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; background: #1a1a2e; color: #eee; }
        h1 { color: #0f0; }
        .card { background: #16213e; padding: 15px; margin: 10px 0; border-radius: 8px; }
        button { background: #0f0; color: #000; border: none; padding: 10px 20px; margin: 5px; border-radius: 4px; cursor: pointer; font-weight: bold; }
        button:hover { background: #0c0; }
        button.delete { background: #f00; color: #fff; }
        select, input { padding: 8px; margin: 5px; border-radius: 4px; border: 1px solid #444; background: #0f3460; color: #fff; }
        table { width: 100%; border-collapse: collapse; }
        th, td { padding: 10px; text-align: left; border-bottom: 1px solid #333; }
        .ir-code { font-family: monospace; color: #0f0; }
        #lastCode { font-size: 24px; color: #0f0; font-family: monospace; }
        .status { padding: 10px; margin: 10px 0; border-radius: 4px; }
        .success { background: #0a3; }
        .error { background: #a03; }
    </style>
</head>
<body>
    <h1>IR Remote Config</h1>
    <div class="card">
        <h2>Learn New Button</h2>
        <p>Press a button on your remote:</p>
        <p id="lastCode">Waiting...</p>
        <div>
            <input type="text" id="buttonName" placeholder="Button name">
            <select id="keySelect"></select>
            <button onclick="addMapping()">Add Mapping</button>
        </div>
        <div id="status"></div>
    </div>
    <div class="card">
        <h2>Current Mappings</h2>
        <table>
            <thead><tr><th>Name</th><th>IR Code</th><th>Key</th><th></th></tr></thead>
            <tbody id="mappings"></tbody>
        </table>
        <button onclick="clearAll()" class="delete">Clear All</button>
    </div>
    <script>
        var keys = [
            {code: 218, name: 'UP'}, {code: 217, name: 'DOWN'},
            {code: 216, name: 'LEFT'}, {code: 215, name: 'RIGHT'},
            {code: 176, name: 'ENTER'}, {code: 178, name: 'BACKSPACE'},
            {code: 32, name: 'SPACE'}, {code: 179, name: 'ESC'},
            {code: 177, name: 'TAB'}
        ];
        for (var i = 97; i <= 122; i++) keys.push({code: i, name: String.fromCharCode(i-32)});
        var sel = document.getElementById('keySelect');
        keys.forEach(function(k) {
            var opt = document.createElement('option');
            opt.value = k.code;
            opt.textContent = k.name;
            sel.appendChild(opt);
        });
        var currentCode = 0;
        function pollIR() {
            fetch('/api/lastir').then(function(r){return r.json();}).then(function(d){
                if (d.code && d.code !== currentCode) {
                    currentCode = d.code;
                    document.getElementById('lastCode').textContent = '0x' + currentCode.toString(16).toUpperCase();
                }
            }).catch(function(){});
            setTimeout(pollIR, 500);
        }
        function loadMappings() {
            fetch('/api/mappings').then(function(r){return r.json();}).then(function(data){
                var tbody = document.getElementById('mappings');
                tbody.innerHTML = '';
                data.forEach(function(m){
                    var tr = document.createElement('tr');
                    var keyName = '?';
                    for(var i=0;i<keys.length;i++){if(keys[i].code===m.key){keyName=keys[i].name;break;}}
                    tr.innerHTML = '<td>'+m.name+'</td><td class="ir-code">0x'+m.ir.toString(16).toUpperCase()+'</td><td>'+keyName+'</td><td><button class="delete" onclick="deleteMapping('+m.ir+')">X</button></td>';
                    tbody.appendChild(tr);
                });
            });
        }
        function addMapping() {
            if (!currentCode) { showStatus('Press remote first!', false); return; }
            var name = document.getElementById('buttonName').value || 'Button';
            var key = parseInt(document.getElementById('keySelect').value);
            fetch('/api/add?ir='+currentCode+'&key='+key+'&name='+encodeURIComponent(name)).then(function(r){
                if (r.ok) { showStatus('Added!', true); loadMappings(); document.getElementById('buttonName').value=''; }
                else { showStatus('Failed', false); }
            });
        }
        function deleteMapping(ir) { fetch('/api/delete?ir='+ir).then(loadMappings); }
        function clearAll() { if(confirm('Delete all?')) fetch('/api/clear').then(loadMappings); }
        function showStatus(msg, ok) {
            var el = document.getElementById('status');
            el.textContent = msg;
            el.className = 'status ' + (ok ? 'success' : 'error');
            setTimeout(function(){ el.textContent=''; }, 3000);
        }
        pollIR();
        loadMappings();
    </script>
</body>
</html>
)rawliteral";

// Helper to get query parameter value
static String getQueryParam(httpd_req_t *req, const char* param) {
    size_t buf_len = httpd_req_get_url_query_len(req) + 1;
    if (buf_len > 1) {
        char* buf = (char*)malloc(buf_len);
        if (httpd_req_get_url_query_str(req, buf, buf_len) == ESP_OK) {
            char value[64];
            if (httpd_query_key_value(buf, param, value, sizeof(value)) == ESP_OK) {
                free(buf);
                return String(value);
            }
        }
        free(buf);
    }
    return String();
}

static esp_err_t handleRoot(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, indexHtml, strlen(indexHtml));
    return ESP_OK;
}

static esp_err_t handleLastIR(httpd_req_t *req) {
    JsonDocument doc;
    doc["code"] = lastIRCode;
    String json;
    serializeJson(doc, json);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json.c_str(), json.length());
    return ESP_OK;
}

static esp_err_t handleGetMappings(httpd_req_t *req) {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    IRMapping* mappings = config.getMappings();
    int count = config.getMappingCount();
    for (int i = 0; i < count; i++) {
        JsonObject obj = arr.add<JsonObject>();
        obj["ir"] = mappings[i].irCode;
        obj["key"] = mappings[i].keyCode;
        obj["name"] = mappings[i].name;
    }
    String json;
    serializeJson(doc, json);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json.c_str(), json.length());
    return ESP_OK;
}

static esp_err_t handleAddMapping(httpd_req_t *req) {
    String irStr = getQueryParam(req, "ir");
    String keyStr = getQueryParam(req, "key");
    String name = getQueryParam(req, "name");

    if (irStr.length() > 0 && keyStr.length() > 0) {
        uint32_t ir = strtoul(irStr.c_str(), NULL, 10);
        uint8_t key = (uint8_t)keyStr.toInt();
        if (name.length() == 0) name = "Button";

        httpd_resp_set_type(req, "application/json");
        if (config.addMapping(ir, key, name.c_str())) {
            httpd_resp_send(req, "{\"ok\":true}", 11);
        } else {
            httpd_resp_set_status(req, "500 Internal Server Error");
            httpd_resp_send(req, "{\"error\":\"Failed\"}", 18);
        }
    } else {
        httpd_resp_set_type(req, "application/json");
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_send(req, "{\"error\":\"Missing params\"}", 26);
    }
    return ESP_OK;
}

static esp_err_t handleDeleteMapping(httpd_req_t *req) {
    String irStr = getQueryParam(req, "ir");

    httpd_resp_set_type(req, "application/json");
    if (irStr.length() > 0) {
        uint32_t ir = strtoul(irStr.c_str(), NULL, 10);
        config.removeMapping(ir);
        httpd_resp_send(req, "{\"ok\":true}", 11);
    } else {
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_send(req, "{\"error\":\"Missing ir\"}", 22);
    }
    return ESP_OK;
}

static esp_err_t handleClearMappings(httpd_req_t *req) {
    config.clearMappings();
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, "{\"ok\":true}", 11);
    return ESP_OK;
}

void setupWebServer() {
    WiFi.softAP(config.getAPSSID(), config.getAPPassword());
    Serial.print("WiFi AP started: ");
    Serial.println(config.getAPSSID());
    Serial.print("IP: ");
    Serial.println(WiFi.softAPIP());

    httpd_config_t httpConfig = HTTPD_DEFAULT_CONFIG();
    httpConfig.uri_match_fn = httpd_uri_match_wildcard;

    if (httpd_start(&server, &httpConfig) == ESP_OK) {
        // Register URI handlers
        httpd_uri_t rootUri = { .uri = "/", .method = HTTP_GET, .handler = handleRoot, .user_ctx = NULL };
        httpd_register_uri_handler(server, &rootUri);

        httpd_uri_t lastirUri = { .uri = "/api/lastir", .method = HTTP_GET, .handler = handleLastIR, .user_ctx = NULL };
        httpd_register_uri_handler(server, &lastirUri);

        httpd_uri_t mappingsUri = { .uri = "/api/mappings", .method = HTTP_GET, .handler = handleGetMappings, .user_ctx = NULL };
        httpd_register_uri_handler(server, &mappingsUri);

        httpd_uri_t addUri = { .uri = "/api/add", .method = HTTP_GET, .handler = handleAddMapping, .user_ctx = NULL };
        httpd_register_uri_handler(server, &addUri);

        httpd_uri_t deleteUri = { .uri = "/api/delete", .method = HTTP_GET, .handler = handleDeleteMapping, .user_ctx = NULL };
        httpd_register_uri_handler(server, &deleteUri);

        httpd_uri_t clearUri = { .uri = "/api/clear", .method = HTTP_GET, .handler = handleClearMappings, .user_ctx = NULL };
        httpd_register_uri_handler(server, &clearUri);

        Serial.println("Web server started on port 80");
    } else {
        Serial.println("Failed to start web server!");
    }
}

void handleWebServer() {
    // ESP-IDF HTTP server handles requests internally via tasks
    // No polling needed here
}
