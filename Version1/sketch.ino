#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHTesp.h>
#include <WiFi.h>

#define height 64
#define width  128
#define OLED_reset -1
#define screen_address 0x3c

#define buzzer 2
#define LED_1  14
#define PB_CANCEL 34
#define PB_OK 32
#define PB_UP 33
#define PB_DOWN 35
#define DHTPIN 13

#define NTP_SERVER     "pool.ntp.org"
#define MAX_ALARMS 2

//Declare objects
Adafruit_SSD1306 display(width, height, &Wire, OLED_reset);
DHTesp dhtSensor;

///Global variables
int days = 0;
int hours = 0;
int minutes = 0;
int seconds = 0;

// Time zone offset for Sri Lanka (UTC+5:30)
int utc_offset = 19800;

unsigned long timeNow = 0;
unsigned long timeLast = 0;

bool alarm_enabled = true;
int n_alarms = 2;
int alarm_hours[] = {0, 0};
int alarm_minutes[] = {0, 0};
bool alarm_triggered[] = {false, false};
bool alarm_active[] = {true, true};

int C = 262, D = 294, E = 330, F = 349, G = 392, A = 440, B = 494, C_H = 523;
int notes[] = {C, D, E, F, G, A, B, C_H};
int n_notes = 8;

int current_mode = 0;
int max_modes = 6;
String modes[] = {
  "1-Set Time Zone", 
  "2-Set Alarm 1", 
  "3-Set Alarm 2", 
  "4-View Alarms", 
  "5-Delete Alarm",
};

void setup() {
  // Initialize pins
  pinMode(buzzer, OUTPUT);
  pinMode(LED_1, OUTPUT);
  pinMode(PB_CANCEL, INPUT);
  pinMode(PB_DOWN, INPUT);
  pinMode(PB_OK, INPUT);
  pinMode(PB_UP, INPUT);

  dhtSensor.setup(DHTPIN, DHTesp::DHT22);

  Serial.begin(115200);
  if (!display.begin(SSD1306_SWITCHCAPVCC, screen_address)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  display.display();
  delay(2000);

  // WiFi Connection
  WiFi.begin("Wokwi-GUEST", "", 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    display.clearDisplay();
    print_line("Connecting to Wi-Fi", 0, 0, 2);
  }
  display.clearDisplay();
  print_line("Connected to Wi-Fi", 0, 0, 2);
  delay(1000);

  // Configure time with Sri Lankan time zone offset
  configTime(utc_offset, 0, NTP_SERVER);

  display.clearDisplay();
  print_line("Welcome to Medibox!", 10, 20, 2);
  delay(1000);
  display.clearDisplay();
}

void loop() {
  update_time_with_check_alarm();
  if (digitalRead(PB_OK) == LOW) {
    delay(200);
    go_to_menu();
  }
  check_temp_humidity();
}

void print_line(String text, int column, int row, int text_size) {
  display.setTextSize(text_size);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(column, row);
  display.println(text);
  display.display();
}

void print_time_now(void) {
  display.clearDisplay();
  print_line(String(days), 0, 0, 2);
  print_line(":", 20, 0, 2);
  print_line(String(hours), 30, 0, 2);
  print_line(":", 50, 0, 2);
  print_line(String(minutes), 60, 0, 2);
  print_line(":", 80, 0, 2);
  print_line(String(seconds), 90, 0, 2);
}

void update_time() {
  struct tm timeinfo;
  getLocalTime(&timeinfo);

  char timeHour[3];
  strftime(timeHour,3,"%H",&timeinfo);
  hours=atoi(timeHour);

  char timeMinute[3];
  strftime(timeMinute,3,"%M",&timeinfo);
  minutes=atoi(timeMinute);

  char timeSecond[3];
  strftime(timeSecond,3,"%S",&timeinfo);
  seconds=atoi(timeSecond);

  char timeDay[3];
  strftime(timeDay,3,"%d",&timeinfo);
  days=atoi(timeDay);
}

void update_time_with_check_alarm(void) {
  update_time();
  print_time_now();

  if (alarm_enabled == true) {
    for (int i = 0; i < n_alarms; i++) {
      if (alarm_active[i] && 
          alarm_triggered[i] == false && 
          alarm_hours[i] == hours && 
          alarm_minutes[i] == minutes) {
        ring_alarm(i);
      }
    }
  }
}

void ring_alarm(int alarm_index) {
  display.clearDisplay();
  print_line("MEDICINE TIME!", 0, 0, 1);
  print_line("Alarm " + String(alarm_index + 1), 0, 20, 2);

  digitalWrite(LED_1, HIGH);
  bool alarm_active_flag = true;

  while (alarm_active_flag) {
    // Buzzer melody
    for (int i = 0; i < n_notes; i++) {
      tone(buzzer, notes[i]);
      delay(300);
      noTone(buzzer);

      // Check for OK (Snooze) or CANCEL (Stop)
      if (digitalRead(PB_OK) == LOW) {
        delay(200);
        // Snooze: Add 5 minutes to alarm time
        int snooze_minutes = alarm_minutes[alarm_index] + 5;
        if (snooze_minutes >= 60) {
          snooze_minutes %= 60;
          alarm_hours[alarm_index] = (alarm_hours[alarm_index] + 1) % 24;
        }
        alarm_minutes[alarm_index] = snooze_minutes;
        alarm_triggered[alarm_index] = false;
        
        display.clearDisplay();
        print_line("Alarm Snoozed", 0, 0, 2);
        delay(1000);
        alarm_active_flag = false;
        break;
      }
      else if (digitalRead(PB_CANCEL) == LOW) {
        delay(200);
        display.clearDisplay();
        print_line("Alarm Stopped", 0, 0, 2);
        delay(1000);
        alarm_active_flag = false;
        alarm_triggered[alarm_index] = true;
        break;
      }
    }

    if (!alarm_active_flag) break;
  }

  digitalWrite(LED_1, LOW);
  display.clearDisplay();
}

int wait_for_button_press() {
  while (true) {
    if (digitalRead(PB_UP) == LOW) {
      delay(200);
      return PB_UP;
    }
    else if (digitalRead(PB_DOWN) == LOW) {
      delay(200);
      return PB_DOWN;
    }
    else if (digitalRead(PB_OK) == LOW) {
      delay(200);
      return PB_OK;
    }
    else if (digitalRead(PB_CANCEL) == LOW) {
      delay(200);
      return PB_CANCEL;
    }
    update_time();
  }
}

void go_to_menu() {
  while (digitalRead(PB_CANCEL) == HIGH) {
    display.clearDisplay();
    print_line(modes[current_mode], 0, 0, 2);

    int pressed = wait_for_button_press();

    if (pressed == PB_UP) {
      delay(200);
      current_mode = (current_mode + 1) % max_modes;
    }
    else if (pressed == PB_DOWN) {
      delay(200);
      current_mode = (current_mode - 1 + max_modes) % max_modes;
    }
    else if (pressed == PB_OK) {
      delay(200);
      run_mode(current_mode);
    }
    else if (pressed == PB_CANCEL) {
      delay(200);
      break;
    }
  }
}

void set_time_zone() {
  float temp_offset = utc_offset;

  while (true) {
    display.clearDisplay();
    print_line("UTC Offset: " + String(temp_offset), 0, 0, 2);
    int pressed = wait_for_button_press();
    
    if (pressed == PB_UP) {
      delay(200);
      temp_offset += 0.5;
      if (temp_offset > 14) temp_offset = -12;
    }
    else if (pressed == PB_DOWN) {
      delay(200);
      temp_offset -= 0.5;
      if (temp_offset < -12) temp_offset = 14;
    }
    else if (pressed == PB_OK) {
      delay(200);
      utc_offset = temp_offset;
      configTime(utc_offset * 3600, 0, NTP_SERVER);
      break;
    }
    else if (pressed == PB_CANCEL) {
      delay(200);
      break;
    }
  }

  display.clearDisplay();
  print_line("Time Zone Set", 0, 0, 2);
  delay(1000);
}

void view_alarms() {
  display.clearDisplay();
  for (int i = 0; i < n_alarms; i++) {
    String alarm_status = alarm_active[i] ? "ON " : "OFF";
    print_line("Alarm " + String(i+1) + ": " + 
               String(alarm_hours[i]) + ":" + 
               String(alarm_minutes[i]) + " " + 
               alarm_status, 0, i*10, 1);
  }
  
  delay(3000);  // Show for 3 seconds
}

void delete_alarm() {
  int selected_alarm = 0;

  while (true) {
    display.clearDisplay();
    print_line("Select Alarm to Delete", 0, 0, 1);
    print_line("Alarm " + String(selected_alarm + 1), 0, 20, 2);

    int pressed = wait_for_button_press();
    
    if (pressed == PB_UP || pressed == PB_DOWN) {
      selected_alarm = (selected_alarm + 1) % n_alarms;
    }
    else if (pressed == PB_OK) {
      alarm_active[selected_alarm] = false;
      display.clearDisplay();
      print_line("Alarm " + String(selected_alarm + 1) + " Deleted", 0, 0, 2);
      delay(1000);
      break;
    }
    else if (pressed == PB_CANCEL) {
      break;
    }
  }
}

void run_mode(int mode) {
  switch(mode) {
    case 0:  // Set Time Zone
      set_time_zone();
      break;
    case 1:  // Set Alarm 1
    case 2:  // Set Alarm 2
      set_alarm(mode - 1);
      break;
    case 3:  // View Alarms
      view_alarms();
      break;
    case 4:  // Delete Alarm
      delete_alarm();
      break;
  }
}

void set_alarm(int alarm) {
  int temp_hour = alarm_hours[alarm];
  int temp_minute = alarm_minutes[alarm];

  // Set Hours
  while (true) {
    display.clearDisplay();
    print_line("Enter hour: " + String(temp_hour), 0, 0, 2);
    int pressed = wait_for_button_press();
    
    if (pressed == PB_UP) {
      temp_hour = (temp_hour + 1) % 24;
    }
    else if (pressed == PB_DOWN) {
      temp_hour = (temp_hour - 1 + 24) % 24;
    }
    else if (pressed == PB_OK) {
      alarm_hours[alarm] = temp_hour;
      break;
    }
    else if (pressed == PB_CANCEL) {
      break;
    }
  }

  // Set Minutes
  while (true) {
    display.clearDisplay();
    print_line("Enter minute: " + String(temp_minute), 0, 0, 2);
    int pressed = wait_for_button_press();
    
    if (pressed == PB_UP) {
      temp_minute = (temp_minute + 1) % 60;
    }
    else if (pressed == PB_DOWN) {
      temp_minute = (temp_minute - 1 + 60) % 60;
    }
    else if (pressed == PB_OK) {
      alarm_minutes[alarm] = temp_minute;
      alarm_triggered[alarm] = false;
      alarm_active[alarm] = true;
      break;
    }
    else if (pressed == PB_CANCEL) {
      break;
    }
  }

  display.clearDisplay();
  print_line("Alarm is set", 0, 0, 2);
  delay(1000);
}

void check_temp_humidity() {
  TempAndHumidity data = dhtSensor.getTempAndHumidity();
  
  display.clearDisplay();
  
  // Temperature Warning
  if (data.temperature > 32) {
    print_line("HIGH TEMP: " + String(data.temperature, 1) + "C", 0, 40, 1);
    digitalWrite(LED_1, HIGH);
  }
  else if (data.temperature < 24) {
    print_line("LOW TEMP: " + String(data.temperature, 1) + "C", 0, 40, 1);
    digitalWrite(LED_1, HIGH);
  }
  else {
    digitalWrite(LED_1, LOW);
  }
  
  // Humidity Warning
  if (data.humidity > 80) {
    print_line("HIGH HUMIDITY: " + String(data.humidity, 1) + "%", 0, 50, 1);
    tone(buzzer, 1000, 500);  // Brief buzzer warning
  }
  else if (data.humidity < 65) {
    print_line("LOW HUMIDITY: " + String(data.humidity, 1) + "%", 0, 50, 1);
    tone(buzzer, 1000, 500);  // Brief buzzer warning
  }
}