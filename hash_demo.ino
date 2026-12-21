// Evidence integrity demonstration (SHA-256 hash chain) for ESP32-S3.
// Each record's hash covers the previous record's hash, so editing any record
// breaks the chain from that record onward.

#include "mbedtls/sha256.h"

String sha256Hex(const String &s) {
  uint8_t out[32];
  mbedtls_sha256_context ctx;
  mbedtls_sha256_init(&ctx);
  mbedtls_sha256_starts(&ctx, 0);
  mbedtls_sha256_update(&ctx, (const unsigned char *)s.c_str(), s.length());
  mbedtls_sha256_finish(&ctx, out);
  mbedtls_sha256_free(&ctx);
  char hex[65];
  for (int i = 0; i < 32; i++) sprintf(hex + 2 * i, "%02x", out[i]);
  return String(hex);
}

String rec[3] = {
  "1,678,DEAUTH_FLOOD,63,54,0,0,40,0,SIM",
  "2,686,DEAUTH_FLOOD,74,63,3,0,40,0,SIM",
  "3,30,PROBE_BURST,75,62,46,0,0,0,SIM"
};
String hashes[3];

bool verify(const char *label) {
  String prev = "0000000000000000000000000000000000000000000000000000000000000000";
  for (int i = 0; i < 3; i++) {
    String h = sha256Hex(prev + rec[i]);
    if (h != hashes[i]) {
      Serial.printf("%s: TAMPER DETECTED at record %d\n", label, i + 1);
      return false;
    }
    prev = h;
  }
  Serial.printf("%s: OK, all 3 records intact\n", label);
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("--- Building hash chain ---");
  String prev = "0000000000000000000000000000000000000000000000000000000000000000";
  for (int i = 0; i < 3; i++) {
    hashes[i] = sha256Hex(prev + rec[i]);
    Serial.printf("Record %d: %s\n", i + 1, rec[i].c_str());
    Serial.printf("  hash : %s\n", hashes[i].c_str());
    prev = hashes[i];
  }

  Serial.println("--- Check 1: untouched evidence ---");
  verify("CHECK 1");

  Serial.println("--- Tampering: record 2 deauth changed 40 -> 41 ---");
  rec[1] = "2,686,DEAUTH_FLOOD,74,63,3,0,41,0,SIM";

  Serial.println("--- Check 2: after tampering ---");
  verify("CHECK 2");
}

void loop() {}
