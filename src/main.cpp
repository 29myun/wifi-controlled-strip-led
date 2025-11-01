#include <Adafruit_NeoPixel.h>
#include <math.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include <env.h>
#include <map>
#include <string>


#define PIN 13
#define NUM_LEDS 96
#define BRIGHTNESS 50
#define PORT 80

const char *ssid = SSID;
const char *password = PASSWORD;

// Strip Init
Adafruit_NeoPixel strip = Adafruit_NeoPixel(NUM_LEDS, PIN, NEO_GRB + NEO_KHZ800);
// Server Init
WebServer server(PORT); 

std::map<String, uint32_t> colorMap = {
    {"red", strip.Color(255, 0, 0)},
    {"green", strip.Color(0, 255, 0)},
    {"blue", strip.Color(0, 0, 255)},
    {"white", strip.Color(255, 255, 255)},
    {"off", strip.Color(0, 0, 0)},
};

std::map<int, String> wifiStatusCodes = {
  {0, "Idle"},
  {1, "Network not found"},
  {3, "Success"},
  {4, "Wrong password"},
  {6, "Disconnected"},
};

// Function Declarations
String handleSetColor();
String readFile(String path);
void displayColor(String color);
void initWiFi();
void initHTTPServer();
void initLEDStrip();

void setup()
{
  Serial.begin(115200);

  delay(2500);

  initWiFi();
  initHTTPServer();
  initLEDStrip();
}

void loop()
{
  displayColor(handleSetColor());
  // Handle http requests
  server.handleClient(); 
}

// Change LED strip color
void displayColor(String color)
{
  for (int i = 0; i < strip.numPixels(); i++)
  {
    strip.setPixelColor(i, colorMap[color]);
  }

  strip.show();
}

// Get color from web browser client
String handleSetColor()
{
  if (server.hasArg("data"))
  {
    String color = server.arg("data");
    server.send(200, "text/plain", "Color set to " + color);

    return color;
  }
    
  server.send(400, "text/plain", "No color specified");
  return "off";
}

void initWiFi()
{
  Serial.println("Starting WiFi connection...");
  Serial.print("Connecting to: ");
  Serial.println(ssid);
  
  // Set WiFi mode and disconnect any previous connection
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  
  int attempts = 0;
  const int maxAttempts = 30; // 30 second timeout
  
  while (WiFi.status() != WL_CONNECTED && attempts < maxAttempts)
  {
    Serial.print(".");
    delay(1000);
    attempts++;
    
    // Print detailed status every 5 attempts
    if (attempts % 5 == 0) {
      Serial.println();
      Serial.print("WiFi Status: ");
      Serial.print(WiFi.status());
      Serial.print(" (");
      Serial.print(wifiStatusCodes[WiFi.status()]);
      Serial.print(") - Attempt ");
      Serial.print(attempts);
      Serial.print("/");
      Serial.println(maxAttempts);
      
      // If stuck in IDLE, try reconnecting
      if (WiFi.status() == WL_IDLE_STATUS && attempts > 10) {
        Serial.println("Stuck in IDLE - retrying connection...");
        WiFi.disconnect();
        delay(1000);
        WiFi.begin(ssid, password);
      }
    }
  }
  
  if (WiFi.status() == WL_CONNECTED) 
  {
    Serial.println();
    Serial.println("WiFi connected successfully!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("Signal strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } 
  else 
  {
    Serial.println();
    Serial.println("WiFi connection failed!");
    Serial.print("Final status: ");
    Serial.print(WiFi.status());
    Serial.print(" (");
    Serial.print(wifiStatusCodes[WiFi.status()]);
    Serial.println(")");
    Serial.println("Check your SSID and password, or restart the ESP32");
  }
}

void initHTTPServer()
{
  if (!SPIFFS.begin(true))
  {
    Serial.println("SPIFFS Mount Failed");
    return;
  }

  Serial.println("SPIFFS mounted successfully");

  // Router
  server.on("/", []()
            { server.send(200, "text/html", readFile("/index.html")); });

  // Routes
  server.on("/style.css", []()
            { server.send(200, "text/css", readFile("/style.css")); });

  server.on("/script.js", []()
            { server.send(200, "application/javascript", readFile("/script.js")); });

  server.on("/api/setColor", handleSetColor);

  server.begin();
}

void initLEDStrip()
{
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.show();
}

// Get files (html, css, js) from /data
String readFile(String path)
{
  if (!SPIFFS.exists(path))
  {
    return "File not found";
  }

  File file = SPIFFS.open(path, "r");
  String content = file.readString();
  file.close();
  return content;
}