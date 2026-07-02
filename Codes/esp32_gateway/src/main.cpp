#include <Arduino.h>
#include <string>

#include "SoftwareSerial.h"
#include "Sim800l.h"
#include "define.h"
#define BLYNK_TEMPLATE_ID "TMPLeGH7yTuK"
#define BLYNK_DEVICE_NAME "FIRE ALARM"

#define BLYNK_FIRMWARE_VERSION "0.1.0"
#define BLYNK_PRINT Serial
// #define BLYNK_DEBUG
#define APP_DEBUG
#include "BlynkEdgent.h"

Sim800l sim800l;
String s = "";
bool alarm_state = false;
bool alarm_fake = false;
unsigned long time_out;
unsigned long time_button = millis();
unsigned long timesBlinkLed = millis();
unsigned long time_sensor;
int battery_gw;

int sensor1_value;
int sensor2_value;
float temp_value;
int id_value;
int battery_value;

TaskHandle_t Task1;
TaskHandle_t Task2;

WidgetLED ledConnect(V0);

bool check_pass(String data);
void send_data(bool alarm);
void alarm(int id, int sensor1, int sensor2, float temp);
void blynk_write(int id, int sensor1, int sensor2, float temp, int b_node, bool alarm);
void update_value();
void IRAM_ATTR ISR();
// int check_battery(int b);
void check_battery(int b_gw, int b_n, int id);

void task1Code(void *parameter);
void task2Code(void *parameter);

void setup()
{
  pinMode(BUZZER, OUTPUT);
  pinMode(BUTTON, INPUT);
  attachInterrupt(BUTTON, ISR, FALLING);

  Serial.begin(9600);
  Serial2.begin(115200);
  sim800l.begin();

  BlynkEdgent.begin();
  xTaskCreatePinnedToCore(task1Code, "Task1", 10000, NULL, 1, &Task1, 0);
  xTaskCreatePinnedToCore(task2Code, "Task2", 10000, NULL, 1, &Task2, 1);
}

void loop()
{
}

void task1Code(void *parameter)
{
  for (;;)
  {
    if (millis() - timesBlinkLed > 1000)
    {
      if (ledConnect.getValue())
      {
        ledConnect.off();
      }
      else
      {
        ledConnect.on();
      }

      timesBlinkLed = millis();
    }
    // if (!ledConnect.getValue())
    // {
    //   ledConnect.on();
    // }

    battery_gw = analogRead(BATTERY);
    delay(200);
    while (Serial2.available())
    {
      char inchar = (char)Serial2.read();
      if (inchar != '\n')
      {
        s += inchar;
      }
      else
      {
        if (check_pass(s))
        {
          Serial.println(s);
          Serial.println(alarm_state);

          if (s.charAt(27) == '1')
          {
            alarm_fake = false;
            alarm_state = true;
            digitalWrite(BUZZER, alarm_state);
          }

          char sensor1[64];
          char sensor2[64];
          char temp[64];
          char id[64];
          char battery[64];

          strncpy(sensor1, s.c_str() + 13, 4);
          strncpy(sensor2, s.c_str() + 17, 4);
          strncpy(temp, s.c_str() + 21, 5);
          strncpy(id, s.c_str() + 1, 4);
          strncpy(battery, s.c_str() + 28, 4);

          // Serial.println(battery);

          sensor1_value = atoi(sensor1);
          sensor2_value = atoi(sensor2);
          temp_value = atof(temp);
          id_value = atoi(id);
          battery_value = atoi(battery);

          blynk_write(id_value, sensor1_value, sensor2_value, temp_value, battery_value, alarm_state);

          if (!alarm_state)
          {
            if (millis() - time_out > 300000 || alarm_fake == false)
            {
              alarm_fake = false;
              alarm(id_value, sensor1_value, sensor2_value, temp_value);
            }
          }
        }
        s = "";
      }
    }
    digitalWrite(BUZZER, alarm_state);
  }
}

void task2Code(void *parameter)
{
  for (;;)
  {
    Blynk.run();
    vTaskDelay(200);
  }
}

void IRAM_ATTR ISR()
{
  if (millis() - time_button > 600)
  {
    alarm_state = !alarm_state;
    if (alarm_state)
    {
      alarm_fake = false;
    }
    digitalWrite(BUZZER, alarm_state);
    send_data(alarm_state);
    time_out = millis();
    Serial.println(alarm_state);
  }
  time_button = millis();
}

bool check_pass(String data)
{
  bool verify = true;
  for (int i = 0; i < 8; i++)
  {
    if (PASS[i] != data[i + 5])
    {
      verify = false;
      break;
    }
  }
  return verify;
}

void send_data(bool alarm)
{
  Serial2.write(TYPE);
  Serial2.write("0000");
  Serial2.write(PASS);
  Serial2.write("00000000000000");
  Serial2.write(alarm);
  Serial2.write("0000");
  Serial2.write("\n");
}

void alarm(int id, int sensor1, int sensor2, float temp)
{
  if (sensor1 > 600 || sensor2 > 600 || temp > 40)
  {
    // delay(5000);
    time_sensor = millis();
    while (millis() - time_sensor < 5000 && alarm_state == false)
    {
      update_value();
      // Serial.println(alarm_state);
      delay(200);
      if (millis() - timesBlinkLed > 1000)
      {
        if (ledConnect.getValue())
        {
          ledConnect.off();
        }
        else
        {
          ledConnect.on();
        }

        timesBlinkLed = millis();
      }
    }

    if (sensor1 > 600 || sensor2 > 600 || temp > 50)
    {
      String message;
      bool error;
      error = sim800l.delAllSms();

      sim800l.sendSms(PHONE, MESSAGE);
      time_out = millis();
      sim800l.RecieveMessage();
      while (millis() - time_out < 60000 && alarm_state == false && alarm_fake == false)
      {
        if (millis() - timesBlinkLed > 1000)
        {
          if (ledConnect.getValue())
          {
            ledConnect.off();
          }
          else
          {
            ledConnect.on();
          }

          timesBlinkLed = millis();
        }
        Blynk.virtualWrite(V7, alarm_state);
        update_value();
        message = sim800l.read();
        Serial.println(message);
        if (message.charAt(message.length() - 3) == 'R')
        {
          alarm_state = true;
          digitalWrite(BUZZER, alarm_state);
          send_data(alarm_state);
          send_data(alarm_state);
          break;
        }
        else if (message.charAt(message.length() - 3) == 'F')
        {
          alarm_fake = true;
          break;
        }
      }
      time_out = millis();
      if (alarm_state == false && alarm_fake == false)
      {
        alarm_state = true;
        send_data(alarm_state);
        sim800l.callNumber(PHONE);
      }
      // time_out = millis();
    }
  }
}

void blynk_write(int id, int sensor1, int sensor2, float temp, int b_node, bool alarm)
{
  Blynk.virtualWrite(V7, alarm);
  check_battery(battery_gw, b_node, id);
  // Blynk.virtualWrite(V8, check_battery(battery_gw));
  if (id == 1)
  {
    Blynk.virtualWrite(V1, sensor1);
    Blynk.virtualWrite(V2, sensor2);
    Blynk.virtualWrite(V3, String(temp));
    // Blynk.virtualWrite(V9, check_battery(b_node));
  }
  else
  {
    Blynk.virtualWrite(V4, sensor1);
    Blynk.virtualWrite(V5, sensor2);
    Blynk.virtualWrite(V6, String(temp));
    // Blynk.virtualWrite(V10, check_battery(b_node));
  }
}

BLYNK_CONNECTED()
{
  Blynk.syncAll();
}
BLYNK_WRITE(V7)
{
  // bool check_alarm = param.asInt();
  // // alarm_state = param.asInt();
  // if (alarm_state != check_alarm)
  // {
  //   alarm_state = check_alarm;
  //   digitalWrite(BUZZER, alarm_state);
  //   send_data(alarm_state);
  //   time_out = millis();
  // }
  alarm_state = param.asInt();
  if (alarm_state)
  {
    alarm_fake = false;
  }
  digitalWrite(BUZZER, alarm_state);
  send_data(alarm_state);
}

void update_value()
{
  // Serial.println(alarm_state);
  String sub_string = "";
  while (Serial2.available())
  {
    // String sub_string = "";
    char nchar = (char)Serial2.read();
    if (nchar != '\n')
    {
      sub_string += nchar;
    }
    else
    {
      if (check_pass(sub_string))
      {
        Serial.println(sub_string);
        Serial.println(alarm_state);

        if (sub_string.charAt(27) == '1')
        {
          alarm_fake = false;
          alarm_state = true;
        }

        char sensor1[64];
        char sensor2[64];
        char temp[64];
        char id[64];
        char battery[64];

        strncpy(sensor1, sub_string.c_str() + 13, 4);
        strncpy(sensor2, sub_string.c_str() + 17, 4);
        strncpy(temp, sub_string.c_str() + 21, 5);
        strncpy(id, sub_string.c_str() + 1, 4);
        strncpy(battery, sub_string.c_str() + 28, 4);

        sensor1_value = atoi(sensor1);
        sensor2_value = atoi(sensor2);
        temp_value = atof(temp);
        id_value = atoi(id);
        battery_value = atoi(battery);

        blynk_write(id_value, sensor1_value, sensor2_value, temp_value, battery_value, alarm_state);
      }
      sub_string = "";
    }
  }
}

// int check_battery(int b)
// {
//   if (b < 2500)
//   {
//     return 1;
//   }
//   if (b > 3700)
//   {
//     return 0;
//   }
// }

void check_battery(int b_gw, int b_n, int id)
{
  // Serial.println(b_n);
  if (b_gw < 2650)
  {
    Blynk.virtualWrite(V8, 1);
  }
  if (b_gw > 2700)
  {
    Blynk.virtualWrite(V8, 0);
  }
  if (b_n < 2650)
  {
    if (id == 1)
      Blynk.virtualWrite(V9, 1);
    else
      Blynk.virtualWrite(V10, 1);
  }
  if (b_n > 2700)
  {
    if (id == 1)
      Blynk.virtualWrite(V9, 0);
    else
      Blynk.virtualWrite(V10, 0);
  }
}