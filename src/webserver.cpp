#include "webserver.h"
#include "statuses.h"
#include "storage.h"
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>

static AsyncWebServer server(80);
static volatile int pendingStatusChange = -1;

String getDeviceIP() {
  return WiFi.localIP().toString();
}

void startWebServer() {
  // --- Status control page (for your phone/app) ---
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
    String html = "<html><body style='font-family:sans-serif'><h2>Door Sign</h2>";
    for (int i = 0; i < STATUS_COUNT; i++) {
      html += "<form style='display:inline' method='POST' action='/set-status'>";
      html += "<input type='hidden' name='idx' value='" + String(i) + "'>";
      html += "<button style='margin:4px;padding:10px'>" + String(STATUS_LIST[i].headline) + "</button>";
      html += "</form>";
    }
    html += "<p><a href='/messages'>View messages</a></p></body></html>";
    request->send(200, "text/html", html);
  });

  server.on("/set-status", HTTP_POST, [](AsyncWebServerRequest* request) {
    if (request->hasParam("idx", true)) {
      int idx = request->getParam("idx", true)->value().toInt();
      if (idx >= 0 && idx < STATUS_COUNT) pendingStatusChange = idx;
    }
    request->redirect("/");
  });

  // --- Visitor-facing message form (reached via QR code) ---
  server.on("/leave-message", HTTP_GET, [](AsyncWebServerRequest* request) {
    String html = "<html><body style='font-family:sans-serif;max-width:400px;margin:auto'>"
                   "<h3>Leave a message</h3>"
                   "<form method='POST' action='/leave-message'>"
                   "Name: <input name='name' style='width:100%'><br><br>"
                   "Message: <textarea name='msg' style='width:100%' rows=4></textarea><br><br>"
                   "<button style='padding:10px 20px'>Send</button>"
                   "</form></body></html>";
    request->send(200, "text/html", html);
  });

  server.on("/leave-message", HTTP_POST, [](AsyncWebServerRequest* request) {
    String name = request->hasParam("name", true) ? request->getParam("name", true)->value() : "Anonymous";
    String msg  = request->hasParam("msg", true)  ? request->getParam("msg", true)->value()  : "";
    storageSaveMessage(name, msg);
    request->send(200, "text/html", "<html><body style='font-family:sans-serif'>"
                                     "<h3>Thanks! Your message was left.</h3></body></html>");
  });

  // --- View stored messages (you, later) ---
  server.on("/messages", HTTP_GET, [](AsyncWebServerRequest* request) {
    String html = "<html><body style='font-family:sans-serif'><h3>Messages</h3><ul>";
    for (auto& m : storageGetMessages()) {
      html += "<li><b>" + m.name + "</b> (" + m.timestamp + "): " + m.text + "</li>";
    }
    html += "</ul></body></html>";
    request->send(200, "text/html", html);
  });

  server.begin();
}

void stopWebServer() {
  server.end();
}

bool webserverHasStatusChange() {
  return pendingStatusChange != -1;
}

int webserverConsumeStatusChange() {
  int v = pendingStatusChange;
  pendingStatusChange = -1;
  return v;
}
