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
*{box-sizing:border-box}
body{font-family:Arial,sans-serif;margin:0;padding:20px;background:#1a1a2e;color:#eee;min-height:100vh}
h1{color:#0f0;text-align:center;margin-bottom:20px}
.hidden{display:none!important}
.card{background:#16213e;padding:20px;margin:10px auto;border-radius:12px;max-width:400px}
.templates{display:flex;gap:10px;justify-content:center;margin:20px 0}
.templates button{flex:1;padding:20px;font-size:18px;border:3px solid transparent}
.templates button.active{border-color:#0f0;background:#062}
#mode-label{text-align:center;color:#0f0;font-size:14px;margin-bottom:10px}
button{background:#0f0;color:#000;border:none;padding:12px 24px;border-radius:6px;cursor:pointer;font-weight:bold;font-size:14px}
button:hover{background:#0c0}
button:disabled{background:#555;color:#888;cursor:not-allowed}
.btn-secondary{background:#0f3460;color:#fff}
.btn-secondary:hover{background:#1a4a7a}
.btn-danger{background:#c00;color:#fff}
.btn-danger:hover{background:#a00}
#status-bar{text-align:center;margin:15px 0;font-size:14px;color:#aaa}
.remote{background:#222;border-radius:30px;padding:20px 15px;max-width:320px;margin:0 auto}
.remote-row{display:flex;justify-content:center;gap:8px;margin:8px 0}
.rbtn{width:60px;height:45px;border-radius:8px;background:#333;border:2px solid #444;color:#fff;font-size:11px;cursor:pointer;display:flex;align-items:center;justify-content:center;transition:all 0.2s}
.rbtn:hover{background:#444;border-color:#666}
.rbtn.configured{background:#062;border-color:#0a4}
.rbtn.programming{background:#630;border-color:#a50;animation:pulse 1s infinite}
.rbtn.small{width:45px}
.rbtn.wide{width:80px}
.rbtn.dpad{width:55px;height:55px;border-radius:12px}
.rbtn.ok{width:60px;height:60px;border-radius:50%;background:#0a0;border-color:#0c0}
.rbtn.ok.configured{background:#0c0}
.rbtn.color-red{background:#800}
.rbtn.color-green{background:#060}
.rbtn.color-yellow{background:#660}
.rbtn.color-blue{background:#006}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:0.5}}
.spacer{width:60px;height:45px}
.modal-overlay{position:fixed;top:0;left:0;right:0;bottom:0;background:rgba(0,0,0,0.8);display:flex;align-items:center;justify-content:center;z-index:100}
.modal{background:#16213e;padding:30px;border-radius:12px;text-align:center;max-width:350px}
.modal h2{color:#0f0;margin-top:0}
.modal p{margin:15px 0}
#modal-ir{font-size:28px;color:#0f0;font-family:monospace}
.modal-btns{display:flex;gap:10px;justify-content:center;margin-top:20px}
.progress{margin:20px 0;text-align:center}
.progress-text{font-size:14px;color:#888}
select{padding:10px;border-radius:6px;border:1px solid #444;background:#0f3460;color:#fff;font-size:14px;width:100%}
.custom-key{margin:15px 0}
</style>
</head>
<body>
<h1>IR Remote Config</h1>

<div id="home" class="card">
<h2 style="text-align:center;margin-top:0">Select Template</h2>
<div class="templates">
<button id="btn-kodi" class="active" onclick="selectTemplate('kodi')">Kodi</button>
<button id="btn-custom" onclick="selectTemplate('custom')">Custom</button>
</div>
<div id="mode-label">Mode: Kodi</div>
<div id="status-bar">0 of 22 buttons configured</div>
<button onclick="startWizard()" style="width:100%;margin-top:10px">Start Programming</button>
<button onclick="showMappings()" class="btn-secondary" style="width:100%;margin-top:10px">View Mappings</button>
</div>

<div id="wizard" class="hidden">
<div class="remote">
<div class="remote-row"><button class="rbtn wide" data-id="power">Power</button></div>
<div class="remote-row">
<button class="rbtn" data-id="back">Back</button>
<button class="rbtn" data-id="info">Info</button>
<button class="rbtn" data-id="menu">Menu</button>
</div>
<div class="remote-row"><button class="rbtn dpad" data-id="up">Up</button></div>
<div class="remote-row">
<button class="rbtn dpad" data-id="left">Left</button>
<button class="rbtn dpad ok" data-id="ok">OK</button>
<button class="rbtn dpad" data-id="right">Right</button>
</div>
<div class="remote-row"><button class="rbtn dpad" data-id="down">Down</button></div>
<div class="remote-row" style="margin-top:15px">
<button class="rbtn" data-id="rew">Rew</button>
<button class="rbtn" data-id="play">Play</button>
<button class="rbtn" data-id="ff">FF</button>
</div>
<div class="remote-row">
<button class="rbtn" data-id="prev">Prev</button>
<button class="rbtn" data-id="stop">Stop</button>
<button class="rbtn" data-id="next">Next</button>
</div>
<div class="remote-row" style="margin-top:15px">
<button class="rbtn small" data-id="voldown">Vol-</button>
<button class="rbtn small" data-id="mute">Mute</button>
<button class="rbtn small" data-id="volup">Vol+</button>
</div>
<div class="remote-row" style="margin-top:15px">
<button class="rbtn small color-red" data-id="red">Red</button>
<button class="rbtn small color-green" data-id="green">Green</button>
<button class="rbtn small color-yellow" data-id="yellow">Yellow</button>
<button class="rbtn small color-blue" data-id="blue">Blue</button>
</div>
</div>
<div class="progress"><span class="progress-text" id="prog-text">Click a button to program it</span></div>
<div style="text-align:center;margin-top:15px">
<button onclick="finishWizard()" class="btn-secondary">Done</button>
<button onclick="clearAll()" class="btn-danger" style="margin-left:10px">Clear All</button>
</div>
</div>

<div id="mappings-view" class="hidden card" style="max-width:500px">
<h2 style="margin-top:0">Current Mappings</h2>
<div id="mappings-list"></div>
<div style="text-align:center;margin-top:15px">
<button onclick="hideMappings()" class="btn-secondary">Back</button>
</div>
</div>

<div id="modal" class="modal-overlay hidden">
<div class="modal">
<h2 id="modal-title">Program Button</h2>
<p>Press <strong id="modal-btn-name">Button</strong> on your remote</p>
<p id="modal-ir">Waiting...</p>
<div id="custom-key-select" class="custom-key hidden">
<select id="key-select"></select>
</div>
<div class="modal-btns">
<button onclick="skipButton()" class="btn-secondary">Skip</button>
<button onclick="cancelModal()">Cancel</button>
</div>
</div>
</div>

<script>
var template='kodi';
var buttons={
kodi:[
{id:'power',name:'Power',key:177},
{id:'back',name:'Back',key:178},
{id:'info',name:'Info',key:105},
{id:'menu',name:'Menu',key:99},
{id:'up',name:'Up',key:218},
{id:'down',name:'Down',key:217},
{id:'left',name:'Left',key:216},
{id:'right',name:'Right',key:215},
{id:'ok',name:'OK',key:176},
{id:'rew',name:'Rewind',key:114},
{id:'play',name:'Play/Pause',key:32},
{id:'ff',name:'Fast Fwd',key:102},
{id:'prev',name:'Previous',key:212},
{id:'stop',name:'Stop',key:120},
{id:'next',name:'Next',key:211},
{id:'voldown',name:'Vol-',key:45},
{id:'mute',name:'Mute',key:193},
{id:'volup',name:'Vol+',key:43},
{id:'red',name:'OSD Menu',key:109},
{id:'green',name:'Audio',key:97},
{id:'yellow',name:'Subtitles',key:116},
{id:'blue',name:'Fullscreen',key:9}
]
};
buttons.custom=buttons.kodi.map(function(b){return{id:b.id,name:b.name,key:0}});
var mappings={};
var programming=null;
var pollTimer=null;
var lastIR=0;
var autoAdvance=false;

var allKeys=[
{code:218,name:'Up'},{code:217,name:'Down'},{code:216,name:'Left'},{code:215,name:'Right'},
{code:176,name:'Enter'},{code:178,name:'Backspace'},{code:32,name:'Space'},{code:177,name:'Escape'},{code:9,name:'Tab'},
{code:212,name:'PageUp'},{code:211,name:'PageDown'},{code:193,name:'F8 (Mute)'},
{code:45,name:'- (Minus)'},{code:43,name:'+ (Plus)'}
];
for(var i=97;i<=122;i++)allKeys.push({code:i,name:String.fromCharCode(i-32)});
for(var i=48;i<=57;i++)allKeys.push({code:i,name:String.fromCharCode(i)});

function init(){
var sel=document.getElementById('key-select');
allKeys.forEach(function(k){
var opt=document.createElement('option');
opt.value=k.code;opt.textContent=k.name;
sel.appendChild(opt);
});
loadMappings();
document.querySelectorAll('.rbtn').forEach(function(btn){
btn.onclick=function(){autoAdvance=false;programButton(btn.dataset.id)};
});
}

function selectTemplate(t){
template=t;
document.getElementById('btn-kodi').classList.toggle('active',t==='kodi');
document.getElementById('btn-custom').classList.toggle('active',t==='custom');
document.getElementById('mode-label').textContent='Mode: '+(t==='kodi'?'Kodi':'Custom');
document.getElementById('custom-key-select').classList.toggle('hidden',t!=='custom');
updateStatus();
}

function startWizard(){
document.getElementById('home').classList.add('hidden');
document.getElementById('wizard').classList.remove('hidden');
updateButtons();
autoAdvance=true;
programNext();
}

function programNext(){
var next=buttons[template].find(function(b){return !mappings[b.id]});
if(next){
programButton(next.id);
}else{
document.getElementById('prog-text').textContent='All buttons configured!';
}
}

function finishWizard(){
autoAdvance=false;
document.getElementById('wizard').classList.add('hidden');
document.getElementById('home').classList.remove('hidden');
updateStatus();
}

function showMappings(){
document.getElementById('home').classList.add('hidden');
document.getElementById('mappings-view').classList.remove('hidden');
renderMappingsList();
}

function hideMappings(){
document.getElementById('mappings-view').classList.add('hidden');
document.getElementById('home').classList.remove('hidden');
}

function renderMappingsList(){
var list=document.getElementById('mappings-list');
var items=buttons[template];
var html='';
items.forEach(function(b){
var m=mappings[b.id];
var ir=m?'0x'+m.ir.toString(16).toUpperCase():'Not set';
var kn=allKeys.find(function(k){return k.code===(m?m.key:b.key)});
html+='<div style="display:flex;justify-content:space-between;padding:8px 0;border-bottom:1px solid #333">';
html+='<span>'+b.name+'</span>';
html+='<span style="color:'+(m?'#0f0':'#666')+'">'+ir+'</span>';
if(m)html+='<button class="btn-danger" style="padding:4px 8px" onclick="deleteMapping(\''+b.id+'\')">X</button>';
html+='</div>';
});
list.innerHTML=html||'<p style="color:#666">No mappings configured</p>';
}

function programButton(id){
var btn=buttons[template].find(function(b){return b.id===id});
if(!btn)return;
programming=id;
lastIR=0;
document.getElementById('modal-btn-name').textContent=btn.name;
document.getElementById('modal-ir').textContent='Waiting...';
document.getElementById('modal').classList.remove('hidden');
document.querySelectorAll('.rbtn').forEach(function(el){el.classList.remove('programming')});
document.querySelector('[data-id="'+id+'"]').classList.add('programming');
fetch('/api/clearir').then(function(){startPolling();});
}

function startPolling(){
if(pollTimer)clearInterval(pollTimer);
pollTimer=setInterval(function(){
fetch('/api/lastir').then(function(r){return r.json()}).then(function(d){
if(d.code&&d.code!==lastIR){
lastIR=d.code;
document.getElementById('modal-ir').textContent='0x'+d.code.toString(16).toUpperCase();
saveCurrentButton();
}
}).catch(function(){});
},300);
}

function stopPolling(){
if(pollTimer){clearInterval(pollTimer);pollTimer=null;}
}

function saveCurrentButton(){
if(!programming||!lastIR)return;
var btn=buttons[template].find(function(b){return b.id===programming});
var key=btn.key;
if(template==='custom'){
key=parseInt(document.getElementById('key-select').value);
}
fetch('/api/add?ir='+lastIR+'&key='+key+'&name='+encodeURIComponent(btn.name)).then(function(r){
if(r.ok){
mappings[programming]={ir:lastIR,key:key};
closeModal();
updateButtons();
updateStatus();
if(autoAdvance)setTimeout(programNext,300);
}
});
}

function skipButton(){
closeModal();
if(autoAdvance)setTimeout(programNext,300);
}

function cancelModal(){
closeModal();
}

function closeModal(){
stopPolling();
programming=null;
document.getElementById('modal').classList.add('hidden');
document.querySelectorAll('.rbtn').forEach(function(el){el.classList.remove('programming')});
}

function deleteMapping(id){
var m=mappings[id];
if(!m)return;
fetch('/api/delete?ir='+m.ir).then(function(){
delete mappings[id];
updateButtons();
updateStatus();
renderMappingsList();
});
}

function clearAll(){
if(!confirm('Delete all mappings?'))return;
fetch('/api/clear').then(function(){
mappings={};
updateButtons();
updateStatus();
});
}

function updateButtons(){
buttons[template].forEach(function(b){
var el=document.querySelector('[data-id="'+b.id+'"]');
if(el)el.classList.toggle('configured',!!mappings[b.id]);
});
var cfg=Object.keys(mappings).length;
var total=buttons[template].length;
document.getElementById('prog-text').textContent=cfg+' of '+total+' buttons configured';
}

function updateStatus(){
var cfg=Object.keys(mappings).length;
var total=buttons[template].length;
document.getElementById('status-bar').textContent=cfg+' of '+total+' buttons configured';
}

function loadMappings(){
fetch('/api/mappings').then(function(r){return r.json()}).then(function(data){
mappings={};
data.forEach(function(m){
var btn=buttons[template].find(function(b){return b.key===m.key||(buttons.kodi.find(function(kb){return kb.id===b.id})&&buttons.kodi.find(function(kb){return kb.id===b.id}).key===m.key)});
if(btn){
mappings[btn.id]={ir:m.ir,key:m.key};
}else{
buttons[template].some(function(b){
if(!mappings[b.id]){
mappings[b.id]={ir:m.ir,key:m.key};
return true;
}
return false;
});
}
});
updateStatus();
updateButtons();
});
}

init();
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

static esp_err_t handleClearIR(httpd_req_t *req) {
    lastIRCode = 0;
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

        httpd_uri_t clearirUri = { .uri = "/api/clearir", .method = HTTP_GET, .handler = handleClearIR, .user_ctx = NULL };
        httpd_register_uri_handler(server, &clearirUri);

        Serial.println("Web server started on port 80");
    } else {
        Serial.println("Failed to start web server!");
    }
}

void handleWebServer() {
    // ESP-IDF HTTP server handles requests internally via tasks
    // No polling needed here
}
