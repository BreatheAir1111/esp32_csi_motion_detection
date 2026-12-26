#include <WiFi.h>
#include <esp_wifi.h>
#include <ping/ping_sock.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 display(128, 64, &Wire, -1);

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin("", "");
  delay(10000);
  wifi_csi_config_t csiConfig = {};        // make the settings variable
  csiConfig.lltf_en = true;                
  csiConfig.htltf_en = true;              
  csiConfig.stbc_htltf2_en = true;       
  csiConfig.ltf_merge_en = true;          
  csiConfig.channel_filter_en = true;      
  csiConfig.manu_scale = false;           
  esp_wifi_set_csi_config(&csiConfig);     // apply the settings
  esp_wifi_set_csi_rx_cb(GetcsiNum, NULL);  // each time a packet receiceved by esp32, this function is run
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C); // start the screen 
  esp_wifi_set_csi(true); //start measuring packet
  WiFi.setSleep(false);

  esp_ping_config_t pingConfig = ESP_PING_DEFAULT_CONFIG();
  ipaddr_aton(WiFi.gatewayIP().toString().c_str(), &pingConfig.target_addr);
  pingConfig.count = ESP_PING_COUNT_INFINITE;
  pingConfig.interval_ms = 100;
  esp_ping_callbacks_t pingCallbacks = {};
  esp_ping_handle_t ping;
  esp_ping_new_session(&pingConfig, &pingCallbacks, &ping);
  esp_ping_start(ping);
}

void loop() {
}

float Storage = 0; // store last packet average 
float filtered_value = 0; // stores last packet filtered average 
float last_strength[128] = {0};
unsigned long last_motion_time = 0;


void GetcsiNum(void *ctx, wifi_csi_info_t *info){ // ctx, storage to store extra data
  int n = info -> len; // num of csi in this packet
  if (n != 256){
    return;
  }
  int i= 0;
  float total = 0;
  while (i != n){
    // Serial.print(info->buf[i]); // print csi number in that packet
    // Serial.print(" ");
    int csi1 = info->buf[i];
    int csi2 = info->buf[i+1];
    float strength = sqrt(csi1*csi1 + csi2*csi2); // strength of a pair sci number 
    total = total + strength;
    i = i+2; //each pair in a packet is one frequency,
  }
  float average_of_one_packet = total / (n/2);
  if (average_of_one_packet == 0){
    return;
  }

  float total_change = 0;
  i = 0;
  while (i != n){
    int csi1 = info->buf[i];
    int csi2 = info->buf[i+1];
    float strength = sqrt(csi1*csi1 + csi2*csi2) / average_of_one_packet;
    total_change = total_change + abs(strength - last_strength[i/2]);
    last_strength[i/2] = strength;
    i = i+2;
  }
  float different = total_change / (n/2);
  if (different > 0.2){
    different = 0.2;
  }
  filtered_value = 0.8 * filtered_value + 0.2 * different;
  Serial.println(filtered_value, 3);
  Serial.println(different, 3);

  if (filtered_value >= 0.15){
    last_motion_time = millis();
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);


  if (millis() - last_motion_time < 1000){
    display.print("motion detected");
  }
  else {
    display.print("no motion");
  }
  display.display();
}
