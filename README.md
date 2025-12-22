![the envirovent house](https://raw.githubusercontent.com/godragun/enviroment-detection-house-/0e0ceb2acffff3d4e66a01afbbaf66c8a9736265/enviromenthouse.jpeg)

# ESP32 Smart Pollution Monitor with AI Chat Bot

A comprehensive IoT-based environmental monitoring system that tracks air quality, detects dangerous gas levels, and provides real-time safety insights through an interactive web interface powered by [...] 

## 🌟 Features

### Core Functionality
- **Multi-Gas Detection**: Monitors three types of gas sensors (MQ7, MQ135, MQ2)
  - MQ7: Carbon Monoxide detection
  - MQ135: General air quality monitoring
  - MQ2: Combustible gas detection
- **Automated Safety Response**: 
  - Super loud buzzer alarm when dangerous levels detected
  - Automatic window opening via servo motor
  - Real-time threshold monitoring
- **Interactive Web Interface**:
  - Modern, responsive design with dark/light theme toggle
  - Live data refresh every 4 seconds
  - Real-time sensor readings with visual progress bars
  - System status dashboard
- **AI-Powered Chat Assistant**:
  - Local rule-based responses for common queries
  - Google Gemini AI integration for advanced questions
  - Context-aware safety recommendations
  - Chat history tracking
- **Weather Integration**:
  - Real-time temperature, humidity, and pressure data
  - Weather description from WeatherAPI
  - Automatic refresh every 10 minutes

## 📋 Hardware Requirements

### Components
- **ESP32 Development Board** (any variant with WiFi)
- **MQ7 Gas Sensor** (Carbon Monoxide)
- **MQ135 Gas Sensor** (Air Quality)
- **MQ2 Gas Sensor** (Combustible Gas)
- **Buzzer** (Piezo buzzer or active buzzer)
- **Servo Motor** (for window control)
- **Jumper wires** for connections
- **Breadboard** (optional)

### Pin Connections

| Component | ESP32 Pin | Notes |
|-----------|-----------|-------|
| MQ7 Sensor | GPIO 32 | Analog input |
| MQ135 Sensor | GPIO 33 | Analog input |
| MQ2 Sensor | GPIO 34 | Analog input |
| Buzzer | GPIO 13 | PWM output |
| Servo Motor | GPIO 26 | PWM output |

## 🔧 Software Requirements

### Arduino IDE Setup
1. Install **Arduino IDE** (version 1.8.x or later)
2. Add ESP32 board support:
   - Go to `File > Preferences`
   - Add to Additional Board Manager URLs:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - Go to `Tools > Board > Boards Manager`
   - Search for "ESP32" and install

### Required Libraries
Install the following libraries via Arduino IDE Library Manager:

- **ESP32Servo** by Kevin Harrington
- **WiFi** (included with ESP32)
- **WebServer** (included with ESP32)
- **HTTPClient** (included with ESP32)
- **WiFiClientSecure** (included with ESP32)

## ⚙️ Configuration

### WiFi Setup
Edit the WiFi credentials in the code:

```cpp
const char* ssid = "h";  // Your WiFi network name
const char* password = "";  // WiFi password (empty for open networks)
```

### API Keys Setup

#### Weather API
1. Sign up at [WeatherAPI.com](https://www.weatherapi.com/)
2. Get your free API key
3. Update in code:
```cpp
const char* WEATHER_API_KEY = "your_api_key_here";
const char* WEATHER_LOCATION = "Lagos";  // Change to your city
```

#### Google Gemini API
1. Get API key from [Google AI Studio](https://makersuite.google.com/app/apikey)
2. Update in code:
```cpp
const char* GEMINI_API_KEY = "your_gemini_api_key_here";
```

### Gas Threshold Configuration
Adjust the safety threshold for gas detection:

```cpp
const int GAS_THRESHOLD = 1500;  // Adjust based on your sensor calibration
```

## 🚀 Installation & Setup

1. **Clone or download** this repository
2. **Open** `apienviromentgassensor.ino` in Arduino IDE
3. **Select your board**:
   - Go to `Tools > Board > ESP32 Arduino`
   - Select your specific ESP32 board variant
4. **Select the port**:
   - Go to `Tools > Port`
   - Select the COM port where your ESP32 is connected
5. **Configure** WiFi credentials and API keys (see Configuration section)
6. **Upload** the code to your ESP32
7. **Open Serial Monitor** (115200 baud) to view initialization and status

## 📱 Usage

### Initial Setup
1. Power on the ESP32
2. Wait for startup sound (4 beeps)
3. Monitor Serial output for WiFi connection status
4. Note the IP address displayed in Serial Monitor

### Accessing Web Interface
1. Connect to the same WiFi network as the ESP32
2. Open a web browser
3. Navigate to the IP address shown in Serial Monitor (e.g., `http://192.168.1.100`)
4. The dashboard will automatically refresh every 4 seconds

### Web Interface Features

#### Dashboard Overview
- **Live Metrics**: Air quality, temperature, humidity, system health
- **Gas Intelligence Panel**: Real-time readings from all three sensors with status indicators
- **Environment Snapshot**: Weather data and system status
- **System Status**: Alarm state, window position, network status

#### AI Chat Assistant
- Ask questions about:
  - Gas levels and air quality
  - Temperature and humidity
  - Safety conditions
  - Emergency procedures
- Use quick action buttons for common queries
- Chat history is maintained during session

#### Controls
- **Pause/Resume Live Feed**: Stop automatic page refresh
- **Theme Toggle**: Switch between dark and light modes
- **Scroll to Top**: Quick navigation button

### Serial Monitor Output
The Serial Monitor provides:
- System initialization status
- WiFi connection progress
- Sensor readings every 5 seconds
- Alarm triggers and system responses
- API call status

## 🔔 Alarm System

### Automatic Responses
When gas levels exceed the threshold:
1. **Buzzer activates** at maximum volume (3000 Hz)
2. **Window servo opens** to 90 degrees
3. **Alarm status** updates on web interface
4. **AI chat** provides immediate safety advice

When gas levels return to safe:
1. **Buzzer stops**
2. **Window servo closes** to 0 degrees
3. **System returns** to monitoring mode

## 🛠️ Troubleshooting

### WiFi Connection Issues
- **Problem**: ESP32 not connecting to WiFi
  - **Solution**: Verify SSID and password are correct
  - Check if WiFi network is 2.4 GHz (ESP32 doesn't support 5 GHz)
  - Ensure network is within range

### Sensor Readings
- **Problem**: Sensors showing incorrect values
  - **Solution**: Allow 2-3 minutes for sensor warm-up
  - Check wiring connections
  - Verify analog pins are correctly connected
  - Calibrate threshold values based on your environment

### Web Interface Not Loading
- **Problem**: Cannot access web interface
  - **Solution**: Ensure device is on same WiFi network
  - Check IP address in Serial Monitor
  - Try accessing via IP address directly
  - Restart ESP32 if needed

### API Errors
- **Problem**: Weather or Gemini API not working
  - **Solution**: Verify API keys are correct
  - Check internet connectivity
  - Review API quota limits
  - Check Serial Monitor for specific error messages

### Buzzer Not Working
- **Problem**: No sound from buzzer
  - **Solution**: Verify buzzer is connected to GPIO 13
  - Check if buzzer requires external power
  - Test buzzer with simple digitalWrite test

## 📊 Sensor Specifications

### MQ7 (Carbon Monoxide)
- Detection Range: 20-2000 ppm
- Operating Voltage: 5V
- Analog Output: 0-5V

### MQ135 (Air Quality)
- Detection: NH3, NOx, alcohol, benzene, smoke, CO2
- Operating Voltage: 5V
- Analog Output: 0-5V

### MQ2 (Combustible Gas)
- Detection: LPG, propane, hydrogen, methane, alcohol, smoke
- Operating Voltage: 5V
- Analog Output: 0-5V

## 🔒 Security Notes

⚠️ **Important**: This code contains API keys in plain text. For production use:
- Store API keys securely
- Use environment variables or secure storage
- Never commit API keys to public repositories
- Rotate API keys regularly

## 📝 Code Structure

- **Setup Functions**: WiFi connection, sensor initialization, web server setup
- **Sensor Reading**: Continuous monitoring in main loop
- **Alarm Logic**: Threshold checking and automated responses
- **Web Interface**: HTML/CSS/JavaScript embedded in Arduino code
- **AI Integration**: Local rules + Gemini API fallback
- **Weather Updates**: Periodic API calls for environmental data

## 🤝 Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues for bugs and feature requests.

## 📄 License

This project is open source and available for educational and personal use.

## 🙏 Acknowledgments

- Weather data provided by [WeatherAPI.com](https://www.weatherapi.com/)
- AI responses powered by [Google Gemini](https://ai.google.dev/)
- Built with ESP32 and Arduino framework

## 📞 Support

For issues, questions, or contributions:
- Check Serial Monitor output for debugging information
- Review sensor calibration and threshold settings
- Verify all hardware connections
- Ensure all required libraries are installed

---

**Stay Safe!** This system is designed to help monitor air quality, but always follow proper safety procedures and consult professionals for critical safety applications.
