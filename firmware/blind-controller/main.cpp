// Motorised blind with two limit switches, two buttons and Home Assistant.
//
// The motor has its own task, so a slow or lost network connection can never
// delay the limit switches. The two tasks only talk through queues.

#include <Arduino.h>
#include <BlindLogic.h>
#include <DeviceNetwork.h>

#include "network_config.h"

constexpr int RESET_BUTTON_PIN = 5;

// Motor driver
constexpr int MOTOR_IN3_PIN = 14;
constexpr int MOTOR_IN4_PIN = 27;
constexpr int MOTOR_ENABLE_PIN = 26;
constexpr int MOTOR_SPEED = 120;  // 0-255

// Buttons and limit switches connect to GND, so LOW means pressed
constexpr int UP_BUTTON_PIN = 22;
constexpr int DOWN_BUTTON_PIN = 21;
constexpr int TOP_LIMIT_PIN = 32;
constexpr int BOTTOM_LIMIT_PIN = 25;

constexpr uint32_t CONTROL_PERIOD_MS = 10;
constexpr UBaseType_t CONTROL_PRIORITY = 3;  // Above loop(), which runs at 1
constexpr uint32_t CONTROL_STACK_BYTES = 4096;

const char* const COMMAND_TOPIC = "esp32/blind/set";
const char* const STATE_TOPIC = "esp32/blind/state";

DeviceNetwork network(networkConfig());

// Each queue holds one item: only the newest command and position matter.
QueueHandle_t commands;
QueueHandle_t reports;

BlindInputs readInputs() {
  BlindInputs in;
  in.topLimit = digitalRead(TOP_LIMIT_PIN) == LOW;
  in.bottomLimit = digitalRead(BOTTOM_LIMIT_PIN) == LOW;
  in.upButton = digitalRead(UP_BUTTON_PIN) == LOW;
  in.downButton = digitalRead(DOWN_BUTTON_PIN) == LOW;
  return in;
}

void driveMotor(Motion motion) {
  if (motion == Motion::Stopped) analogWrite(MOTOR_ENABLE_PIN, 0);
  digitalWrite(MOTOR_IN3_PIN, motion == Motion::Up ? HIGH : LOW);
  digitalWrite(MOTOR_IN4_PIN, motion == Motion::Down ? HIGH : LOW);
  if (motion != Motion::Stopped) analogWrite(MOTOR_ENABLE_PIN, MOTOR_SPEED);
}

void controlTask(void*) {
  BlindLogic blind;
  Motion applied = Motion::Stopped;
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    const BlindInputs in = readInputs();
    BlindCommand command;
    if (xQueueReceive(commands, &command, 0) == pdTRUE) blind.command(command, in);

    const BlindReport report = blind.update(in);
    if (blind.motion() != applied) {
      applied = blind.motion();
      driveMotor(applied);
    }
    if (report != BlindReport::None) xQueueOverwrite(reports, &report);
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(CONTROL_PERIOD_MS));
  }
}

void handleCommand(const String& message) {
  BlindCommand command;
  if (message == "UP") {
    command = BlindCommand::Up;
  } else if (message == "DOWN") {
    command = BlindCommand::Down;
  } else if (message == "STOP") {
    command = BlindCommand::Stop;
  } else {
    Serial.println("Unknown command: " + message);
    return;
  }
  xQueueOverwrite(commands, &command);
}

void publishPosition() {
  BlindReport report;
  if (!network.connected() || xQueueReceive(reports, &report, 0) != pdTRUE) return;
  StaticJsonDocument<64> document;
  document["blind_state"] = report == BlindReport::Up ? "UP" : "DOWN";
  // Keep it for later if sending fails, unless a newer position has arrived.
  if (!network.publish(STATE_TOPIC, document)) xQueueSend(reports, &report, 0);
}

void setup() {
  Serial.begin(115200);

  pinMode(MOTOR_IN3_PIN, OUTPUT);
  pinMode(MOTOR_IN4_PIN, OUTPUT);
  pinMode(MOTOR_ENABLE_PIN, OUTPUT);
  driveMotor(Motion::Stopped);

  pinMode(UP_BUTTON_PIN, INPUT_PULLUP);
  pinMode(DOWN_BUTTON_PIN, INPUT_PULLUP);
  pinMode(TOP_LIMIT_PIN, INPUT_PULLUP);
  pinMode(BOTTOM_LIMIT_PIN, INPUT_PULLUP);

  commands = xQueueCreate(1, sizeof(BlindCommand));
  reports = xQueueCreate(1, sizeof(BlindReport));
  if (!commands || !reports ||
      xTaskCreate(controlTask, "blind", CONTROL_STACK_BYTES, nullptr, CONTROL_PRIORITY,
                  nullptr) != pdPASS) {
    Serial.println("Could not start the motor task, restarting");
    delay(1000);
    ESP.restart();
  }

  network.onCommand(COMMAND_TOPIC, handleCommand);
  network.begin(RESET_BUTTON_PIN);
}

void loop() {
  network.loop();
  publishPosition();
  delay(5);
}
