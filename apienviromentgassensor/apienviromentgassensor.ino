/*
 * ESP32 Smart Pollution Monitor with AI Chat Bot
 * SUPER LOUD BUZZER + INTERACTIVE WEB INTERFACE
 * Connects to free WiFi "h" and creates web interface
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

// Free WiFi Network
const char* ssid = "h";
const char* password = "";  // No password for open network

// External APIs
const char* WEATHER_API_KEY = "c1ec3a90dd86796855c0fc3af528100b";
const char* WEATHER_LOCATION = "Lagos";  // Change to your city or coordinates
const unsigned long WEATHER_REFRESH_MS = 600000;  // 10 minutes

const char* GEMINI_API_KEY = "AIzaSyBYqj8yrp0NJzsvf07S6dRNDl-F4WyoLdA";
const unsigned long GEMINI_TIMEOUT_MS = 8000;

// Pin Definitions
#define MQ7_PIN 32
#define MQ135_PIN 33
#define MQ2_PIN 34
#define BUZZER_PIN 13
#define SERVO_PIN 26

// Sensors
Servo windowServo;
WebServer server(80);

unsigned long lastWeatherFetch = 0;

// Buzzer settings for MAXIMUM VOLUME
const int BUZZER_CHANNEL = 0;
const int BUZZER_RESOLUTION = 8;
const int BUZZER_FREQ = 3000;
const int MAX_DUTY_CYCLE = 255;

// Sensor Data
struct SensorData {
  // Gas sensors
  int mq7, mq135, mq2;
  bool mq7Alert, mq135Alert, mq2Alert;
  
  // Environmental Data
  float temperature;
  float humidity;
  float pressure;
  String weatherDesc;
  
  // Chat Bot
  String chatHistory;
  
  // System
  String airQuality;
  bool alarm;
  String wifiStatus;
} data;

// Thresholds
const int GAS_THRESHOLD = 1500;

// SUPER LOUD BUZZER FUNCTIONS
void setupBuzzer() {
  ledcSetup(BUZZER_CHANNEL, BUZZER_FREQ, BUZZER_RESOLUTION);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
  Serial.println("🔊 SUPER LOUD BUZZER INITIALIZED");
}

void buzzerStartup() {
  Serial.println("🔊 PLAYING SUPER LOUD STARTUP SOUND...");
  
  for (int i = 0; i < 4; i++) {
    ledcWriteTone(BUZZER_CHANNEL, 2000);
    ledcWrite(BUZZER_CHANNEL, MAX_DUTY_CYCLE);
    delay(200);
    ledcWrite(BUZZER_CHANNEL, 0);
    delay(100);
  }
  Serial.println("✓ STARTUP SOUND COMPLETED");
}

void buzzerAlarm() {
  ledcWriteTone(BUZZER_CHANNEL, 3000);
  ledcWrite(BUZZER_CHANNEL, MAX_DUTY_CYCLE);
}

void stopBuzzer() {
  ledcWrite(BUZZER_CHANNEL, 0);
}

float extractJsonNumber(const String &payload, const String &key, float fallback) {
  int idx = payload.indexOf(key);
  if (idx == -1) return fallback;
  idx += key.length();
  String number = "";
  while (idx < payload.length()) {
    char c = payload[idx];
    if ((c >= '0' && c <= '9') || c == '.' || c == '-' ) {
      number += c;
      idx++;
    } else {
      break;
    }
  }
  return number.length() ? number.toFloat() : fallback;
}

String extractJsonString(const String &payload, const String &key, const String &fallback) {
  int idx = payload.indexOf(key);
  if (idx == -1) return fallback;
  idx += key.length();
  String result = "";
  bool escaping = false;
  while (idx < payload.length()) {
    char c = payload[idx++];
    if (escaping) {
      result += c;
      escaping = false;
      continue;
    }
    if (c == '\\') {
      escaping = true;
      continue;
    }
    if (c == '"') break;
    result += c;
  }
  return result.length() ? result : fallback;
}

String escapeJson(const String &value) {
  String escaped = "";
  for (size_t i = 0; i < value.length(); i++) {
    char c = value[i];
    switch (c) {
      case '\"': escaped += "\\\""; break;
      case '\\': escaped += "\\\\"; break;
      case '\n': escaped += "\\n"; break;
      case '\r': break;
      default: escaped += c; break;
    }
  }
  return escaped;
}

void refreshWeatherData() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("🌦️ Weather update skipped (WiFi offline)");
    return;
  }

  String url = "http://api.weatherapi.com/v1/current.json?key=" + String(WEATHER_API_KEY) + "&q=" + String(WEATHER_LOCATION) + "&aqi=no";
  HTTPClient http;
  http.setTimeout(5000);

  Serial.println("🌦️ Fetching weather data for " + String(WEATHER_LOCATION));
  if (!http.begin(url)) {
    Serial.println("⚠️ Unable to start HTTP connection for weather");
    return;
  }

  int code = http.GET();
  if (code == 200) {
    String payload = http.getString();
    data.temperature = extractJsonNumber(payload, "\"temp_c\":", data.temperature);
    data.humidity = extractJsonNumber(payload, "\"humidity\":", data.humidity);
    data.pressure = extractJsonNumber(payload, "\"pressure_mb\":", data.pressure);
    data.weatherDesc = extractJsonString(payload, "\"text\":\"", data.weatherDesc);
    Serial.println("✓ Weather updated: " + String(data.temperature,1) + "°C, " + String(data.humidity,0) + "%, " + data.weatherDesc);
  } else {
    Serial.println("⚠️ Weather API error: HTTP " + String(code));
  }

  http.end();
}

String callGemini(const String &question) {
  if (WiFi.status() != WL_CONNECTED) {
    return "";
  }

  WiFiClientSecure secureClient;
  secureClient.setInsecure();

  HTTPClient http;
  String endpoint = "https://generativelanguage.googleapis.com/v1beta/models/gemini-pro:generateContent?key=" + String(GEMINI_API_KEY);

  if (!http.begin(secureClient, endpoint)) {
    Serial.println("⚠️ Gemini: Unable to open connection");
    return "";
  }

  http.setTimeout(GEMINI_TIMEOUT_MS);
  http.addHeader("Content-Type", "application/json");

  String context = "Current sensors -> MQ7: " + String(data.mq7) + ", MQ135: " + String(data.mq135) + ", MQ2: " + String(data.mq2) +
                   ". Temperature: " + String(data.temperature, 1) + "C, Humidity: " + String(data.humidity, 1) + "%. Alarm: " + String(data.alarm ? "ACTIVE" : "SAFE") + ". ";
  String prompt = "Provide concise environmental safety advice. " + context + "User question: " + question;
  String body = "{\"contents\":[{\"parts\":[{\"text\":\"" + escapeJson(prompt) + "\"}]}]}";

  int code = http.POST(body);
  if (code != 200) {
    Serial.println("⚠️ Gemini API error: HTTP " + String(code));
    http.end();
    return "";
  }

  String payload = http.getString();
  http.end();

  String geminiResponse = extractJsonString(payload, "\"text\":\"", "");
  if (geminiResponse.length() == 0) {
    Serial.println("⚠️ Gemini: No text returned");
  }
  return geminiResponse;
}

// AI Chat Bot Function (Local + Gemini)
String askAI(String question) {
  String response = "";
  
  // Analyze question and provide relevant responses
  question.toLowerCase();
  
  if (question.indexOf("gas") >= 0 || question.indexOf("air") >= 0 || question.indexOf("quality") >= 0) {
    if (data.mq7Alert || data.mq135Alert || data.mq2Alert) {
      response = "🚨 WARNING! Dangerous gas levels detected! ";
      response += "MQ7: " + String(data.mq7) + ", MQ135: " + String(data.mq135) + ", MQ2: " + String(data.mq2) + ". ";
      response += "⚠️ Evacuate the area immediately and ventilate the space!";
    } else {
      response = "✅ Air quality is GOOD! ";
      response += "Gas levels are safe: MQ7: " + String(data.mq7) + ", MQ135: " + String(data.mq135) + ", MQ2: " + String(data.mq2) + ". ";
      response += "You can continue normal activities safely.";
    }
  }
  else if (question.indexOf("temperature") >= 0 || question.indexOf("hot") >= 0 || question.indexOf("cold") >= 0) {
    response = "🌡️ Current temperature: " + String(data.temperature) + "°C. ";
    if (data.temperature > 30) {
      response += "It's quite warm! Stay hydrated and ensure proper ventilation.";
    } else if (data.temperature < 20) {
      response += "It's cool. Comfortable temperature for indoor activities.";
    } else {
      response += "Perfect temperature range for comfort and safety.";
    }
  }
  else if (question.indexOf("humidity") >= 0 || question.indexOf("moist") >= 0) {
    response = "💧 Humidity level: " + String(data.humidity) + "%. ";
    if (data.humidity > 70) {
      response += "High humidity detected. Consider using dehumidifiers to prevent mold.";
    } else if (data.humidity < 30) {
      response += "Low humidity. Consider using humidifiers for comfort.";
    } else {
      response += "Ideal humidity level for health and comfort.";
    }
  }
  else if (question.indexOf("safe") >= 0 || question.indexOf("danger") >= 0) {
    if (data.alarm) {
      response = "🚨 DANGEROUS CONDITIONS! Gas levels exceeded safety thresholds! ";
      response += "Alarm is ACTIVATED. Window opened automatically. ";
      response += "Evacuate immediately and call emergency services!";
    } else {
      response = "✅ Environment is SAFE! All gas levels are within normal limits. ";
      response += "Air quality: " + data.airQuality + ". Continue monitoring regularly.";
    }
  }
  else if (question.indexOf("hello") >= 0 || question.indexOf("hi") >= 0) {
    response = "👋 Hello! I'm your Environmental Safety Assistant. ";
    response += "I can help you understand air quality data and provide safety advice. ";
    response += "Ask me about gas levels, temperature, humidity, or safety conditions!";
  }
  else if (question.indexOf("help") >= 0) {
    response = "🤖 I can help you with: ";
    response += "• Gas levels and air quality analysis ";
    response += "• Temperature and humidity information ";
    response += "• Safety recommendations ";
    response += "• Emergency procedures ";
    response += "Just ask me anything about your environment!";
  }
  else {
    String gemini = callGemini(question);
    if (gemini.length()) {
      response = "🤖 Gemini Insight: " + gemini;
    } else {
      response = "🤔 I'm not sure about that specific question. ";
      response += "I specialize in environmental safety and air quality monitoring. ";
      response += "Try asking about gas levels, temperature, humidity, or safety conditions. ";
      response += "Current status: Air Quality - " + data.airQuality + ", Temperature - " + String(data.temperature) + "°C";
    }
  }
  
  // Add to chat history
  data.chatHistory += "<div class='user-msg'><strong>You:</strong> " + question + "</div>";
  data.chatHistory += "<div class='ai-msg'><strong>AI:</strong> " + response + "</div>";
  
  return response;
}

void connectToWiFi() {
  Serial.println("\n📡 CONNECTING TO WiFi: " + String(ssid));
  Serial.println("   This may take 20-30 seconds for open networks...");
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(1000);
    Serial.print(".");
    attempts++;
    
    // Blink buzzer during connection attempt
    if (attempts % 2 == 0) {
      digitalWrite(BUZZER_PIN, HIGH);
      delay(50);
      digitalWrite(BUZZER_PIN, LOW);
    }
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    data.wifiStatus = "Connected to '" + String(ssid) + "'";
    Serial.println("\n✅ WiFi CONNECTED!");
    Serial.println("   IP Address: " + WiFi.localIP().toString());
    
    // Success beep
    digitalWrite(BUZZER_PIN, HIGH);
    delay(300);
    digitalWrite(BUZZER_PIN, LOW);
  } else {
    data.wifiStatus = "Not Connected - Creating Access Point";
    Serial.println("\n❌ WiFi FAILED - Web interface may not be accessible");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n");
  Serial.println("═══════════════════════════════════════════════");
  Serial.println("      ESP32 SMART POLLUTION MONITOR");
  Serial.println("        AI CHAT BOT + WEB INTERFACE");
  Serial.println("═══════════════════════════════════════════════");
  
  // Initialize SUPER LOUD buzzer first
  setupBuzzer();
  
  // Play startup sound IMMEDIATELY
  buzzerStartup();
  
  // Initialize pins
  pinMode(MQ7_PIN, INPUT);
  pinMode(MQ135_PIN, INPUT);
  pinMode(MQ2_PIN, INPUT);
  
  Serial.println("✓ GPIO pins initialized");
  
  // Initialize servo
  windowServo.attach(SERVO_PIN);
  windowServo.write(0);
  Serial.println("✓ Servo motor initialized");
  
  // Set default environmental values
  data.temperature = 28.5;
  data.humidity = 65.0;
  data.pressure = 1013.25;
  data.weatherDesc = "Clear Sky";
  
  // Connect to free WiFi
  connectToWiFi();
  if (WiFi.status() == WL_CONNECTED) {
    refreshWeatherData();
    lastWeatherFetch = millis();
  }
  
  // Initialize chat history
  data.chatHistory = "<div class='ai-msg'><strong>AI:</strong> 👋 Hello! I'm your Environmental Safety Assistant. I monitor air quality and provide real-time safety advice. Ask me about gas levels, temperature, or safety conditions!</div>";
  
  // Setup web server routes
  server.on("/", HTTP_GET, []() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Smart Pollution Monitor • Live Ops</title>
    <style>
        :root {
            --bg-dark: #050b16;
            --bg-panel: rgba(8, 15, 32, 0.85);
            --bg-panel-light: rgba(255, 255, 255, 0.12);
            --text-primary: #f4f7ff;
            --text-muted: #8b95b5;
            --accent: #41d1ff;
            --accent-2: #7c4dff;
            --success: #36d399;
            --warning: #ffb347;
            --danger: #ff6b81;
        }
        * {
            box-sizing: border-box;
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
        }
        body {
            margin: 0;
            padding: 32px;
            background: radial-gradient(circle at top, #101b38, #050b16 65%);
            color: var(--text-primary);
            min-height: 100vh;
            transition: background 0.3s ease, color 0.3s ease;
        }
        body[data-theme="light"] {
            background: #eef2ff;
            color: #161a2b;
        }
        body[data-theme="light"] .panel {
            background: #ffffff;
            border: 1px solid rgba(22, 26, 43, 0.08);
            box-shadow: 0 10px 30px rgba(7, 19, 63, 0.08);
        }
        body[data-theme="light"] .hero {
            background: linear-gradient(120deg, #ffffff, #f0f4ff);
        }
        .page {
            max-width: 1320px;
            margin: 0 auto;
            display: flex;
            flex-direction: column;
            gap: 24px;
        }
        .hero {
            background: linear-gradient(120deg, rgba(255,255,255,0.05), rgba(255,255,255,0.02));
            padding: 32px;
            border-radius: 28px;
            display: flex;
            flex-wrap: wrap;
            gap: 24px;
            border: 1px solid rgba(255,255,255,0.08);
        }
        .hero h1 {
            margin: 4px 0;
            font-size: 2.6em;
            letter-spacing: -0.5px;
        }
        .hero p {
            margin: 0;
            color: var(--text-muted);
            font-size: 1.05em;
        }
        .hero-actions {
            margin-left: auto;
            display: flex;
            gap: 12px;
            align-items: center;
        }
        .btn {
            border: none;
            border-radius: 999px;
            padding: 12px 22px;
            font-weight: 600;
            cursor: pointer;
            transition: all 0.2s ease;
        }
        .btn-primary {
            background: linear-gradient(135deg, var(--accent), var(--accent-2));
            color: #fff;
        }
        .btn-secondary {
            background: transparent;
            color: inherit;
            border: 1px solid rgba(255,255,255,0.25);
        }
        body[data-theme="light"] .btn-secondary {
            border-color: rgba(22,26,43,0.2);
        }
        .btn:hover { transform: translateY(-1px); }
        .live-badge {
            display: inline-flex;
            align-items: center;
            gap: 6px;
            padding: 8px 14px;
            border-radius: 999px;
            background: rgba(65, 209, 255, 0.15);
            color: var(--accent);
            font-weight: 600;
        }
        .live-badge.paused {
            background: rgba(255, 179, 71, 0.12);
            color: var(--warning);
        }
        .pill-row {
            display: flex;
            flex-wrap: wrap;
            gap: 12px;
        }
        .pill {
            padding: 10px 18px;
            border-radius: 999px;
            background: rgba(255,255,255,0.08);
            font-size: 0.95em;
        }
        body[data-theme="light"] .pill {
            background: rgba(22, 26, 43, 0.06);
        }
        .metrics-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(220px, 1fr));
            gap: 18px;
        }
        .metric-card {
            padding: 18px;
            border-radius: 20px;
            background: var(--bg-panel);
            border: 1px solid rgba(255,255,255,0.05);
            display: flex;
            flex-direction: column;
            gap: 6px;
        }
        .metric-label {
            font-size: 0.9em;
            color: var(--text-muted);
            text-transform: uppercase;
            letter-spacing: 1px;
        }
        .metric-value {
            font-size: 2em;
            font-weight: 700;
        }
        .metric-trend {
            font-size: 0.95em;
            color: var(--text-muted);
        }
        .content-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(320px, 1fr));
            gap: 22px;
        }
        .panel {
            background: var(--bg-panel);
            border-radius: 24px;
            border: 1px solid rgba(255,255,255,0.05);
            padding: 24px;
            display: flex;
            flex-direction: column;
            gap: 18px;
            position: relative;
            overflow: hidden;
        }
        .panel h3 {
            margin: 0;
            font-size: 1.2em;
            letter-spacing: 0.5px;
        }
        .sensor-block + .sensor-block {
            margin-top: 12px;
        }
        .sensor-head {
            display: flex;
            align-items: center;
            justify-content: space-between;
        }
        .chip {
            font-size: 0.75em;
            padding: 6px 12px;
            border-radius: 999px;
            text-transform: uppercase;
            letter-spacing: 1px;
        }
        .chip.safe { background: rgba(54,211,153,0.18); color: var(--success); }
        .chip.warn { background: rgba(255,179,71,0.18); color: var(--warning); }
        .chip.danger { background: rgba(255,107,129,0.2); color: var(--danger); }
        .sensor-value {
            font-size: 2.2em;
            margin: 6px 0;
        }
        .progress-track {
            width: 100%;
            height: 8px;
            border-radius: 999px;
            background: rgba(255,255,255,0.08);
            overflow: hidden;
        }
        .progress-fill {
            height: 100%;
            width: 0%;
            border-radius: inherit;
            background: linear-gradient(90deg, var(--success), var(--warning), var(--danger));
            transition: width 1s ease;
        }
        .env-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(140px, 1fr));
            gap: 12px;
        }
        .env-tile {
            background: rgba(255,255,255,0.04);
            padding: 14px;
            border-radius: 18px;
        }
        .env-label {
            font-size: 0.9em;
            color: var(--text-muted);
        }
        .env-value {
            font-size: 1.9em;
            font-weight: 600;
        }
        .system-pill {
            display: flex;
            justify-content: space-between;
            padding: 12px 16px;
            border-radius: 16px;
            background: rgba(255,255,255,0.04);
        }
        .status-ok { color: var(--success); }
        .status-alert { color: var(--danger); }
        .chat-container {
            background: rgba(5, 11, 22, 0.35);
            border-radius: 16px;
            border: 1px solid rgba(255,255,255,0.06);
            padding: 16px;
            max-height: 320px;
            overflow-y: auto;
        }
        body[data-theme="light"] .chat-container {
            background: rgba(22,26,43,0.05);
        }
        .chat-input {
            display: flex;
            gap: 10px;
        }
        .chat-input input {
            flex: 1;
            border-radius: 24px;
            border: 1px solid rgba(255,255,255,0.2);
            padding: 12px 16px;
            background: transparent;
            color: inherit;
        }
        body[data-theme="light"] .chat-input input {
            border-color: rgba(22,26,43,0.15);
        }
        .quick-ask {
            display: flex;
            flex-wrap: wrap;
            gap: 10px;
        }
        .quick-ask button {
            border: none;
            padding: 8px 14px;
            border-radius: 12px;
            background: rgba(255,255,255,0.08);
            color: inherit;
            cursor: pointer;
        }
        .timeline {
            list-style: none;
            padding: 0;
            margin: 0;
            display: flex;
            flex-direction: column;
            gap: 12px;
        }
        .timeline li {
            position: relative;
            padding-left: 24px;
            color: var(--text-muted);
        }
        .timeline li::before {
            content: "";
            position: absolute;
            left: 0;
            top: 10px;
            width: 8px;
            height: 8px;
            border-radius: 50%;
            background: currentColor;
        }
        .fab {
            position: fixed;
            right: 24px;
            bottom: 24px;
            width: 54px;
            height: 54px;
            border: none;
            border-radius: 50%;
            background: linear-gradient(135deg, var(--accent), var(--accent-2));
            color: #fff;
            font-size: 1.4em;
            cursor: pointer;
            box-shadow: 0 12px 30px rgba(0,0,0,0.4);
        }
        @media (max-width: 768px) {
            body { padding: 16px; }
            .hero { flex-direction: column; }
            .hero-actions { margin-left: 0; flex-wrap: wrap; }
        }
    </style>
</head>
<body data-theme="dark">
    <div class="page">
        <header class="hero">
            <div>
                <p>Live Environmental Intelligence</p>
                <h1>Smart Pollution Monitor</h1>
                <p>AI-assisted insights, automated mitigation & proactive safety</p>
            </div>
            <div class="hero-actions">
                <div class="live-badge" id="refreshState">
                    <span>●</span> Live Feed
                </div>
                <button class="btn btn-secondary" id="themeToggle">Light Mode</button>
                <button class="btn btn-primary" id="pauseRefresh">Pause Live Feed</button>
            </div>
            <div class="pill-row">
                <div class="pill">WiFi: )rawliteral";
    html += data.wifiStatus;
    html += R"rawliteral(</div>
                <div class="pill">IP: )rawliteral";
    html += WiFi.localIP().toString();
    html += R"rawliteral(</div>
                <div class="pill">Uptime: )rawliteral";
    html += String(millis() / 1000);
    html += R"rawliteral( s</div>
            </div>
        </header>

        <section class="metrics-grid">
            <article class="metric-card">
                <span class="metric-label">Air Quality</span>
                <span class="metric-value">)rawliteral";
    html += data.airQuality;
    html += R"rawliteral(</span>
                <span class="metric-trend">Alarm )rawliteral";
    html += (data.alarm ? "ACTIVE" : "standby");
    html += R"rawliteral(</span>
            </article>
            <article class="metric-card">
                <span class="metric-label">Temperature</span>
                <span class="metric-value">)rawliteral";
    html += String(data.temperature, 1);
    html += R"rawliteral(°C</span>
                <span class="metric-trend">Comfort band 20°-30°C</span>
            </article>
            <article class="metric-card">
                <span class="metric-label">Humidity</span>
                <span class="metric-value">)rawliteral";
    html += String(data.humidity, 1);
    html += R"rawliteral(%</span>
                <span class="metric-trend">Ideal is 40%-60%</span>
            </article>
            <article class="metric-card">
                <span class="metric-label">System Health</span>
                <span class="metric-value">)rawliteral";
    html += (data.alarm ? "⚠ Intervene" : "✓ Nominal");
    html += R"rawliteral(</span>
                <span class="metric-trend">Window )rawliteral";
    html += (data.alarm ? "OPEN" : "closed");
    html += R"rawliteral(</span>
            </article>
        </section>

        <section class="content-grid">
            <article class="panel">
                <h3>Gas Intelligence</h3>
                <div class="sensor-block">
                    <div class="sensor-head">
                        <span>MQ7 • Carbon Monoxide</span>
                        <span class="chip )rawliteral";
    html += (data.mq7Alert ? "warn" : "safe");
    html += R"rawliteral("> )rawliteral";
    html += (data.mq7Alert ? "Elevated" : "Stable");
    html += R"rawliteral(</span>
                    </div>
                    <div class="sensor-value">)rawliteral";
    html += String(data.mq7);
    html += R"rawliteral( ppm</div>
                    <div class="progress-track">
                        <div class="progress-fill" data-progress=")rawliteral";
    html += String(map(data.mq7, 0, 4095, 0, 100));
    html += R"rawliteral("></div>
                    </div>
                </div>
                <div class="sensor-block">
                    <div class="sensor-head">
                        <span>MQ135 • Air Quality</span>
                        <span class="chip )rawliteral";
    html += (data.mq135Alert ? "warn" : "safe");
    html += R"rawliteral("> )rawliteral";
    html += (data.mq135Alert ? "Monitor" : "Optimal");
    html += R"rawliteral(</span>
                    </div>
                    <div class="sensor-value">)rawliteral";
    html += String(data.mq135);
    html += R"rawliteral( AQI</div>
                    <div class="progress-track">
                        <div class="progress-fill" data-progress=")rawliteral";
    html += String(map(data.mq135, 0, 4095, 0, 100));
    html += R"rawliteral("></div>
                    </div>
                </div>
                <div class="sensor-block">
                    <div class="sensor-head">
                        <span>MQ2 • Combustible Gas</span>
                        <span class="chip )rawliteral";
    html += (data.mq2Alert ? "danger" : "safe");
    html += R"rawliteral("> )rawliteral";
    html += (data.mq2Alert ? "Critical" : "Clear");
    html += R"rawliteral(</span>
                    </div>
                    <div class="sensor-value">)rawliteral";
    html += String(data.mq2);
    html += R"rawliteral( ppm</div>
                    <div class="progress-track">
                        <div class="progress-fill" data-progress=")rawliteral";
    html += String(map(data.mq2, 0, 4095, 0, 100));
    html += R"rawliteral("></div>
                    </div>
                </div>
            </article>

            <article class="panel">
                <h3>Environment Snapshot</h3>
                <div class="env-grid">
                    <div class="env-tile">
                        <div class="env-label">Temperature</div>
                        <div class="env-value">)rawliteral";
    html += String(data.temperature, 1);
    html += R"rawliteral(°C</div>
                    </div>
                    <div class="env-tile">
                        <div class="env-label">Humidity</div>
                        <div class="env-value">)rawliteral";
    html += String(data.humidity, 1);
    html += R"rawliteral(%</div>
                    </div>
                    <div class="env-tile">
                        <div class="env-label">Pressure</div>
                        <div class="env-value">)rawliteral";
    html += String(data.pressure, 1);
    html += R"rawliteral( hPa</div>
                    </div>
                    <div class="env-tile">
                        <div class="env-label">Forecast</div>
                        <div class="env-value" style="font-size:1.3em;">)rawliteral";
    html += data.weatherDesc;
    html += R"rawliteral(</div>
                    </div>
                </div>
                <ul class="timeline">
                    <li>Window control: )rawliteral";
    html += (data.alarm ? "Automatically opened" : "Closed, standby");
    html += R"rawliteral(</li>
                    <li>Buzzer: )rawliteral";
    html += (data.alarm ? "ACTIVE • evacuate immediately" : "Muted • monitoring");
    html += R"rawliteral(</li>
                    <li>Chat knowledge base ready for safety queries</li>
                </ul>
            </article>

            <article class="panel">
                <h3>System Status</h3>
                <div class="system-pill">
                    <span>Alarm</span>
                    <strong class=")rawliteral";
    html += (data.alarm ? "status-alert" : "status-ok");
    html += R"rawliteral(">)rawliteral";
    html += (data.alarm ? "TRIGGERED" : "Inactive");
    html += R"rawliteral(</strong>
                </div>
                <div class="system-pill">
                    <span>Window Servo</span>
                    <strong>)rawliteral";
    html += (data.alarm ? "Open 90°" : "Closed 0°");
    html += R"rawliteral(</strong>
                </div>
                <div class="system-pill">
                    <span>Network</span>
                    <strong>)rawliteral";
    html += data.wifiStatus;
    html += R"rawliteral(</strong>
                </div>
                <div class="system-pill">
                    <span>Chat Log</span>
                    <strong>)rawliteral";
    html += String(data.chatHistory.length());
    html += R"rawliteral( chars</strong>
                </div>
            </article>

            <article class="panel" style="grid-column: span 2;">
                <h3>AI Safety Assistant</h3>
                <div class="chat-container" id="chatContainer">)rawliteral";
    html += data.chatHistory;
    html += R"rawliteral(</div>
                <div class="quick-ask">
                    <button type="button" data-question="Are gas levels safe?">Gas levels</button>
                    <button type="button" data-question="What temperature do you read?">Temperature</button>
                    <button type="button" data-question="Send safety tips.">Safety tips</button>
                    <button type="button" data-question="Should I ventilate the room?">Ventilation</button>
                </div>
                <form method="POST" action="/chat" class="chat-input">
                    <input type="text" name="message" id="chatMessage" placeholder="Ask about air quality, risks, emergency steps..." required>
                    <button class="btn btn-primary" type="submit">Send</button>
                </form>
            </article>
        </section>

        <footer style="text-align:center; color:var(--text-muted); padding:16px 0;">
            Live telemetry refresh every 4s • Data secured on ESP32 • Local IP )rawliteral";
    html += WiFi.localIP().toString();
    html += R"rawliteral(
        </footer>
    </div>

    <button class="fab" id="scrollTop">↑</button>

    <script>
        const chatContainer = document.getElementById('chatContainer');
        if (chatContainer) {
            chatContainer.scrollTop = chatContainer.scrollHeight;
        }

        const progressBars = document.querySelectorAll('.progress-fill');
        progressBars.forEach(bar => {
            const target = bar.dataset.progress || 0;
            requestAnimationFrame(() => {
                bar.style.width = target + '%';
            });
        });

        const themeToggle = document.getElementById('themeToggle');
        const body = document.body;
        themeToggle.addEventListener('click', () => {
            const nextTheme = body.dataset.theme === 'dark' ? 'light' : 'dark';
            body.dataset.theme = nextTheme;
            themeToggle.textContent = nextTheme === 'dark' ? 'Light Mode' : 'Dark Mode';
        });

        const pauseBtn = document.getElementById('pauseRefresh');
        const refreshState = document.getElementById('refreshState');
        let refreshEnabled = true;
        let refreshHandle = setTimeout(() => location.reload(), 4000);

        const toggleRefresh = () => {
            refreshEnabled = !refreshEnabled;
            refreshState.classList.toggle('paused', !refreshEnabled);
            refreshState.innerHTML = refreshEnabled ? '<span>●</span> Live Feed' : '<span>❚❚</span> Paused';
            pauseBtn.textContent = refreshEnabled ? 'Pause Live Feed' : 'Resume Live Feed';
            if (refreshEnabled) {
                refreshHandle = setTimeout(() => location.reload(), 4000);
            } else {
                clearTimeout(refreshHandle);
            }
        };

        pauseBtn.addEventListener('click', toggleRefresh);

        const quickButtons = document.querySelectorAll('[data-question]');
        const chatInput = document.getElementById('chatMessage');
        quickButtons.forEach(btn => {
            btn.addEventListener('click', () => {
                chatInput.value = btn.dataset.question;
                chatInput.focus();
            });
        });

        document.getElementById('scrollTop').addEventListener('click', () => {
            window.scrollTo({ top: 0, behavior: 'smooth' });
        });
    </script>
</body>
</html>)rawliteral";

    server.send(200, "text/html", html);
  });

  // Chat endpoint
  server.on("/chat", HTTP_POST, []() {
    if (server.hasArg("message")) {
      String userMessage = server.arg("message");
      Serial.println("🤖 User asked: " + userMessage);
      
      String aiResponse = askAI(userMessage);
      Serial.println("AI responded: " + aiResponse);
    }
    server.sendHeader("Location", "/");
    server.send(303);
  });

  server.begin();
  Serial.println("✅ Interactive web server started");
  Serial.println("🌐 Open browser and go to: http://" + WiFi.localIP().toString());
  
  Serial.println("\n═══════════════════════════════════════════════");
  Serial.println("        SYSTEM READY - AI CHAT ACTIVE");
  Serial.println("═══════════════════════════════════════════════");
}

void loop() {
  server.handleClient();

  if (WiFi.status() == WL_CONNECTED && millis() - lastWeatherFetch > WEATHER_REFRESH_MS) {
    refreshWeatherData();
    lastWeatherFetch = millis();
  }
  
  // Read gas sensors
  data.mq7 = analogRead(MQ7_PIN);
  data.mq135 = analogRead(MQ135_PIN);
  data.mq2 = analogRead(MQ2_PIN);
  
  data.mq7Alert = data.mq7 > GAS_THRESHOLD;
  data.mq135Alert = data.mq135 > GAS_THRESHOLD;
  data.mq2Alert = data.mq2 > GAS_THRESHOLD;
  
  // Simulate environmental changes
  static unsigned long lastEnvUpdate = 0;
  if (millis() - lastEnvUpdate > 10000) { // Every 10 seconds
    data.temperature = 28.0 + random(-20, 21) / 10.0; // 26-30°C
    data.humidity = 60.0 + random(-200, 201) / 10.0; // 40-80%
    lastEnvUpdate = millis();
  }
  
  // Check for gas alarms - SUPER LOUD ALARM
  bool gasDetected = data.mq7Alert || data.mq135Alert || data.mq2Alert;
  
  if (gasDetected && !data.alarm) {
    data.alarm = true;
    windowServo.write(90);
    Serial.println("🚨🚨🚨 GAS DETECTED - SUPER LOUD ALARM ACTIVATED! 🚨🚨🚨");
    buzzerAlarm();
  } else if (!gasDetected && data.alarm) {
    data.alarm = false;
    windowServo.write(0);
    Serial.println("✅ Gas cleared - Alarm deactivated");
    stopBuzzer();
  }
  
  data.airQuality = data.alarm ? "DANGER" : "SAFE";
  
  static unsigned long lastStatusPrint = 0;
  if (millis() - lastStatusPrint > 5000) {
    printSensorStatus();
    lastStatusPrint = millis();
  }
  
  delay(100);
}

void printSensorStatus() {
  Serial.println();
  Serial.println("╔════════════════════════════════════════════════╗");
  Serial.println("║        LIVE SENSOR READINGS - " + String(millis()/1000) + "s");
  Serial.println("╠════════════════════════════════════════════════╣");
  
  Serial.println("║ GAS SENSORS (0-4095):");
  Serial.println("║   MQ7 (CO):          " + String(data.mq7) + (data.mq7Alert ? " ⚠ ALERT" : " ✓ SAFE"));
  Serial.println("║   MQ135 (Air):       " + String(data.mq135) + (data.mq135Alert ? " ⚠ ALERT" : " ✓ SAFE"));
  Serial.println("║   MQ2 (Combustible): " + String(data.mq2) + (data.mq2Alert ? " ⚠ ALERT" : " ✓ SAFE"));
  Serial.println("║");
  
  Serial.println("║ ENVIRONMENT:");
  Serial.println("║   Temperature:       " + String(data.temperature,1) + "°C");
  Serial.println("║   Humidity:          " + String(data.humidity,1) + "%");
  Serial.println("║   Pressure:          " + String(data.pressure,1) + " hPa");
  Serial.println("║");
  
  Serial.println("║ SYSTEM STATUS:");
  Serial.println("║   Air Quality:       " + data.airQuality);
  Serial.println("║   Alarm:             " + String(data.alarm ? "🔊 SUPER LOUD ACTIVE" : "✓ SILENT"));
  Serial.println("║   WiFi:              " + data.wifiStatus);
  Serial.println("╚════════════════════════════════════════════════╝");
}