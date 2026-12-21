// Wireless Incident Detection and Classification Terminal
// ESP32-S3: sniffs 802.11 management frames on one channel, counts them per second,
// and classifies incidents with persistence rules (threshold + consecutive seconds).
// Serial commands (d, p, a, b) inject SIMULATED counts for testing; rows are labelled SIM.

#include <WiFi.h>
#include "esp_wifi.h"

#define CHANNEL 11   // set to the channel of your authorised 2.4 GHz test network

volatile uint32_t beacons, probes, auths, deauths, disassocs, total;
uint32_t sec = 0;
int deauthRun = 0, probeRun = 0, authRun = 0, beaconRun = 0;
char simMode = 0;
int simLeft = 0;

void onFrame(void *buf, wifi_promiscuous_pkt_type_t type) {
  if (type != WIFI_PKT_MGMT) return;
  auto *p = (wifi_promiscuous_pkt_t *)buf;
  uint8_t fc = p->payload[0];          // frame control: type + subtype
  total++;
  switch (fc) {
    case 0x80: beacons++;   break;
    case 0x40: probes++;    break;
    case 0xB0: auths++;     break;
    case 0xC0: deauths++;   break;
    case 0xA0: disassocs++; break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  wifi_promiscuous_filter_t f = { .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT };
  esp_wifi_set_promiscuous_filter(&f);
  esp_wifi_set_promiscuous_rx_cb(onFrame);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(CHANNEL, WIFI_SECOND_CHAN_NONE);
  Serial.println("sec,total,beacon,probe,auth,deauth,disassoc,class,source");
}

void loop() {
  delay(1000);

  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'd' || c == 'p' || c == 'a' || c == 'b') { simMode = c; simLeft = 5; }
  }

  uint32_t t = total, b = beacons, p = probes, a = auths, d = deauths, s = disassocs;
  total = beacons = probes = auths = deauths = disassocs = 0;

  const char *src = "REAL";
  if (simLeft > 0) {
    src = "SIM";
    if (simMode == 'd') d += 40;
    if (simMode == 'p') p += 40;
    if (simMode == 'a') a += 40;
    if (simMode == 'b') b += 150;
    simLeft--;
  }

  deauthRun = (d >= 10)  ? deauthRun + 1 : 0;
  probeRun  = (p >= 15)  ? probeRun + 1  : 0;
  authRun   = (a >= 20)  ? authRun + 1   : 0;
  beaconRun = (b >= 120) ? beaconRun + 1 : 0;

  const char *cls = "NORMAL";
  if (deauthRun >= 3)       cls = "DEAUTH_FLOOD";
  else if (authRun >= 2)    cls = "AUTH_FLOOD";
  else if (beaconRun >= 2)  cls = "BEACON_FLOOD";
  else if (probeRun >= 3)   cls = "PROBE_BURST";

  Serial.printf("%u,%u,%u,%u,%u,%u,%u,%s,%s\n",
    sec++, (unsigned)t, (unsigned)b, (unsigned)p,
    (unsigned)a, (unsigned)d, (unsigned)s, cls, src);
}
