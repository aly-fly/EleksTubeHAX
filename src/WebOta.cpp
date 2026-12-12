/*
 * Firmware update over WiFi: http://<clock IP>/update
 *
 * Upload the application .bin (e.g. MarvelTubesMini_v1.3.17.bin, not the combined FW_*.bin) in the browser.
 * Needs a partition table with two app slots (ota_0/ota_1), e.g. partition_4MB_ota.csv.
 * Protected with HTTP basic auth: user "admin", password = MQTT password from the web setup
 * (no password set -> no protection). After a successful upload the clock restarts.
 */

#include "GLOBAL_DEFINES.h"

#ifdef WEB_SETUP_PORTAL

#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include "SetupPortal.h"
#include "WebOta.h"
#include "TFTs.h"

static WebServer *otaServer = nullptr;
static bool otaAuthorized = false;
static String otaError;

static const char OTA_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Firmware update</title>
<style>body{font-family:sans-serif;background:#111;color:#eee;max-width:480px;margin:40px auto;padding:0 16px}
input,button{font-size:16px;margin:8px 0}button{padding:8px 20px}#p{width:100%;height:18px}</style></head><body>
<h2>Firmware update</h2><p>%DEV% &middot; version %VER%</p>
<p>Choose the application image <b>&lt;clock&gt;_v*.bin</b> (not the combined FW_*.bin).</p>
<input type="file" id="f" accept=".bin"><br><button onclick="go()">Upload</button><br>
<progress id="p" value="0" max="100"></progress><p id="s"></p>
<script>function go(){var f=document.getElementById('f').files[0];if(!f){return;}
var fd=new FormData();fd.append('firmware',f,f.name);var x=new XMLHttpRequest();
x.upload.onprogress=function(e){if(e.lengthComputable)document.getElementById('p').value=e.loaded*100/e.total;};
x.onload=function(){document.getElementById('s').innerHTML=x.responseText;};
x.onerror=function(){document.getElementById('s').innerHTML='Connection error';};
x.open('POST','/update');x.send(fd);document.getElementById('s').innerHTML='Uploading…';}</script>
</body></html>)HTML";

static bool otaCheckAuth()
{
  if (hax.mqtt_pass[0] == '\0')
    return true;
  return otaServer->authenticate("admin", hax.mqtt_pass);
}

static void otaShowStatus(const char *line1, const char *line2)
{
  if (!tfts.isEnabled())
    return;
  tfts.chip_select.setHoursTens();
  tfts.fillScreen(TFT_BLACK);
  tfts.setTextColor(TFT_WHITE, TFT_BLACK);
  tfts.setCursor(0, 60, 2);
  tfts.println(line1);
  tfts.println(line2);
}

static void otaHandlePage()
{
  if (!otaCheckAuth())
    return otaServer->requestAuthentication();
  String page = FPSTR(OTA_PAGE);
  page.replace("%DEV%", DEVICE_MODEL);
  page.replace("%VER%", FIRMWARE_VERSION);
  otaServer->send(200, "text/html; charset=utf-8", page);
}

static void otaHandleUpload()
{
  HTTPUpload &upload = otaServer->upload();
  if (upload.status == UPLOAD_FILE_START)
  {
    otaAuthorized = otaCheckAuth();
    otaError = "";
    if (!otaAuthorized)
    {
      otaError = "Wrong password";
      return;
    }
    Serial.printf("OTA: start %s\n", upload.filename.c_str());
    otaShowStatus("Update...", "");
    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH))
      otaError = Update.errorString();
  }
  else if (upload.status == UPLOAD_FILE_WRITE)
  {
    if (otaAuthorized && otaError.length() == 0)
    {
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
        otaError = Update.errorString();
    }
  }
  else if (upload.status == UPLOAD_FILE_END)
  {
    if (otaAuthorized && otaError.length() == 0)
    {
      if (!Update.end(true))
        otaError = Update.errorString();
      else
        Serial.printf("OTA: done, %u bytes\n", upload.totalSize);
    }
  }
  else if (upload.status == UPLOAD_FILE_ABORTED)
  {
    Update.abort();
    otaError = "Aborted";
  }
}

static void otaHandleDone()
{
  if (!otaAuthorized)
  {
    otaServer->send(401, "text/plain; charset=utf-8", "Wrong password");
    return;
  }
  if (otaError.length() > 0 || !Update.isFinished())
  {
    if (Update.isRunning())
      Update.abort();
    otaServer->send(500, "text/plain; charset=utf-8", String("Error: ") + (otaError.length() ? otaError : "incomplete file"));
    otaShowStatus("Update", "failed");
    return;
  }
  otaServer->send(200, "text/plain; charset=utf-8", "Done, the clock restarts…");
  otaShowStatus("Update OK", "restart...");
  delay(1000);
  ESP.restart();
}

void webOtaStop()
{
  if (otaServer)
  {
    otaServer->stop();
    delete otaServer;
    otaServer = nullptr;
  }
}

void webOtaLoop()
{
  static int8_t otaPossible = -1; // -1 unknown, 0 no second app slot in the partition table, 1 ok
  if (otaPossible < 0)
    otaPossible = (esp_ota_get_next_update_partition(NULL) != NULL) ? 1 : 0;
  if (!otaPossible)
    return;
  if (WifiPortalActive || WiFi.status() != WL_CONNECTED)
  {
    webOtaStop();
    return;
  }
  if (!otaServer)
  {
    otaServer = new WebServer(80);
    otaServer->on("/", HTTP_GET, otaHandlePage);
    otaServer->on("/update", HTTP_GET, otaHandlePage);
    otaServer->on("/update", HTTP_POST, otaHandleDone, otaHandleUpload);
    otaServer->begin();
    Serial.printf("OTA page: http://%s/update\n", WiFi.localIP().toString().c_str());
  }
  otaServer->handleClient();
}

#endif // WEB_SETUP_PORTAL
