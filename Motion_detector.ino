#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>


const char* ssid = "WiFi_ssid";          
const char* password = "password";           

#define BOTtoken "TOKEN" 
#define CHAT_ID "CHAT_ID" 
#define PHONE_NUMBER "+98..." 

#define PIR_PIN 27       
#define RX_PIN 32        
#define TX_PIN 33        


bool alarmActive = true;         
unsigned long lastTimeBotRan;
int botRequestDelay = 2000;     

WiFiClientSecure client;
UniversalTelegramBot bot(BOTtoken, client);
HardwareSerial sim800(2); 

void setup() {
  Serial.begin(115200);
  sim800.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
  delay(1000);
  
  pinMode(PIR_PIN, INPUT);
  
  client.setInsecure(); 
  
  Serial.println("System Started...");
  connectToWiFi();
  
 
  sim800.println("AT+CNMI=2,2,0,0,0"); 
}

void loop() {

  if (millis() > lastTimeBotRan + botRequestDelay)  {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    while(numNewMessages) {
      handleNewMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    lastTimeBotRan = millis();
  }


  if (sim800.available()) {
    String smsData = sim800.readString();
    Serial.println("New SMS/Data received: " + smsData);
    if (smsData.indexOf("OFF") >= 0 || smsData.indexOf("off") >= 0) {
      alarmActive = false;
      Serial.println("Alarm Deactivated via SMS.");
      sendTelegramMessage("سیستم از طریق پیامک غیرفعال شد 🔓");
    } else if (smsData.indexOf("ON") >= 0 || smsData.indexOf("on") >= 0) {
      alarmActive = true;
      Serial.println("Alarm Activated via SMS.");
      sendTelegramMessage("سیستم از طریق پیامک فعال شد 🔐");
    }
  }


  if (alarmActive) {
    int motion = digitalRead(PIR_PIN);
    if (motion == HIGH) {
      Serial.println("!!! Motion Detected !!!");
      bool telegramSent = sendTelegramMessage("Motion Detected!");
      if (!telegramSent) {
        sendSMS("Warning: Motion Detected in Room!");
      }
      Serial.println("Waiting 20 seconds...");
      delay(20000); 
    }
  }
}

void handleNewMessages(int numNewMessages) {
  for (int i=0; i<numNewMessages; i++) {
    String chat_id = String(bot.messages[i].chat_id);
    if (chat_id != CHAT_ID) continue; 
    
    String text = bot.messages[i].text;
    if (text == "/off") {
      alarmActive = false;
      bot.sendMessage(CHAT_ID, "دزدگیر غیرفعال شد 🔓", "");
    } else if (text == "/on") {
      alarmActive = true;
      bot.sendMessage(CHAT_ID, "دزدگیر فعال شد 🔐", "");
    } else if (text == "/status") {
      String status = alarmActive ? "فعال 🔐" : "غیرفعال 🔓";
      bot.sendMessage(CHAT_ID, "وضعیت سیستم: " + status, "");
    }
  }
}

void connectToWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500);
    Serial.print(".");
    tries++;
  }
  if(WiFi.status() == WL_CONNECTED) Serial.println("\nWiFi Connected.");
  else Serial.println("\nWiFi Connection Failed.");
}

bool sendTelegramMessage(String message) {
  if (WiFi.status() != WL_CONNECTED) connectToWiFi();
  if (WiFi.status() != WL_CONNECTED) return false;
  return bot.sendMessage(CHAT_ID, message, "");
}

void sendSMS(String text) {
  Serial.println("Sending SMS...");
  sim800.println("AT+CMGF=1");
  delay(500);
  sim800.print("AT+CMGS=\"");
  sim800.print(PHONE_NUMBER);
  sim800.println("\"");
  delay(500);
  sim800.print(text);
  delay(100);
  sim800.write(26);
  delay(5000);
  Serial.println("SMS Process Finished.");
}
