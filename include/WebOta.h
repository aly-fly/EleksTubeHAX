#ifndef WEB_OTA_H
#define WEB_OTA_H

// Firmware update page http://<clock>/update (WEB_SETUP_PORTAL builds), implemented in WebOta.cpp.
void webOtaLoop(); // call from the main loop; starts the web server once WiFi is connected
void webOtaStop(); // frees port 80, e.g. before the setup portal starts

#endif // WEB_OTA_H
