# Smart MediBox

An ESP32-based IoT medication reminder and environmental monitoring system.  
Features scheduled alarms, temperature and humidity alerts via DHT11 sensor, OLED and LED feedback, and a remote monitoring dashboard built with Node-RED.  
The system is simulated using Wokwi.

## Features

- Medication reminders with audible and visual alarms  
- Environmental monitoring (temperature and humidity) with alerts  
- OLED display for time, date, and alarm info  
- LED indicators and buzzer feedback  
- Remote monitoring and control through a Node-RED dashboard  
- Time synchronization using NTP protocol  
- Wi-Fi communication with MQTT protocol  

## Tools and Technologies

- ESP32 (simulated in Wokwi)  
- DHT11 temperature & humidity sensor  
- OLED display and LEDs  
- MQTT for IoT communication  
- Node-RED for dashboard and remote control   

## Usage

1. Upload the firmware to the ESP32 (or run simulation in Wokwi).  
2. Connect the device to Wi-Fi and configure MQTT broker settings.  
3. Access the Node-RED dashboard to monitor medication schedules and environmental data.  
4. Use the push buttons to set or adjust the Medibox settings.  
