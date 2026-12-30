// ALICI KART: Wi-Fi CSI ile hareket algilama (sensor baglanmaz)
#include <WiFi.h>
#include <WiFiUdp.h>
#include "esp_wifi.h"

WiFiUDP udp;
uint8_t vericiMac[6];
float onceki[64];
volatile float toplam = 0;
volatile int adet = 0;
unsigned long sonPing = 0, sonYaz = 0;

void csiGeldi(void *ctx, wifi_csi_info_t *info) {
  if (memcmp(info->mac, vericiMac, 6) != 0 || info->len < 128) return;
  float g[64], ort = 0, fark = 0;
  for (int i = 2; i < 64; i++) {
    float a = info->buf[2 * i], b = info->buf[2 * i + 1];
    g[i] = sqrtf(a * a + b * b);
    ort += g[i] / 62;
  }
  if (ort <= 0) return;
  for (int i = 2; i < 64; i++) {
    g[i] /= ort;
    fark += fabsf(g[i] - onceki[i]) / 62;
    onceki[i] = g[i];
  }
  toplam += fark;
  adet++;
}

void setup() {
  Serial.begin(115200);
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin("CSI_TX", "12345678");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println(" Baglandi");
  WiFi.setSleep(false);
  memcpy(vericiMac, WiFi.BSSID(), 6);
  udp.begin(3334);

  wifi_csi_config_t c = {};
  c.lltf_en = true;
  c.htltf_en = true;
  c.stbc_htltf2_en = true;
  c.ltf_merge_en = true;
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_csi_config(&c);
  esp_wifi_set_csi_rx_cb(csiGeldi, NULL);
  esp_wifi_set_csi(true);
}

void loop() {
  if (millis() - sonPing >= 20) {
    sonPing = millis();
    udp.beginPacket(WiFi.gatewayIP(), 3333);
    udp.write('p');
    udp.endPacket();
  }
  while (udp.parsePacket()) udp.read();

  if (millis() - sonYaz < 500) return;
  sonYaz = millis();

  int n = adet;
  float deger = n ? toplam / n : 0;
  toplam = 0;
  adet = 0;
  if (n < 5) { Serial.println("VERI AZ"); return; }

  static int sayac = 0;
  static float t = 0, t2 = 0, esik = 0;
  static bool gecmis[3];

  // once bos ortami ogren
  if (sayac < 34) {
    if (sayac >= 4) { t += deger; t2 += deger * deger; }
    sayac++;
    Serial.println("Kalibrasyon... kimse kimildamasin");
    if (sayac == 34) {
      float ort = t / 30;
      float sapma = sqrtf(fmaxf(t2 / 30 - ort * ort, 0));
      esik = ort + fmaxf(3 * sapma, 0.4f * ort);
      Serial.printf("Hazir. esik=%.4f\n", esik);
    }
    return;
  }

  gecmis[sayac++ % 3] = deger > esik;
  bool hareket = gecmis[0] + gecmis[1] + gecmis[2] >= 2;
  Serial.printf("deger=%.4f esik=%.4f  %s\n", deger, esik,
                hareket ? "HAREKET VAR" : "hareket yok");

  // sonucu vericiye gonder
  udp.beginPacket(WiFi.gatewayIP(), 3333);
  udp.printf("D,%d,%.4f", hareket, deger);
  udp.endPacket();
}