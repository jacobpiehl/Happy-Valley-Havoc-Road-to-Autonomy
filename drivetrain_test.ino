#include <XboxSeriesXControllerESP32_asukiaaa.hpp>
#include <ESP32Servo.h>

#define STEER_PIN    13   // steering servo
#define THROTTLE_PIN 14   // ESC PWM_in

XboxSeriesXControllerESP32_asukiaaa::Core xboxController;
Servo steer, esc;

const int   DEADZONE        = 2000;   // stick deadzone (out of 32768)
const float THROTTLE_MAX    = 0.3;    // 0.0-1.0, max forward/reverse power
const float STEER_MAX       = 0.5;    // 0.0-1.0, how far the servo can turn
const int   NEUTRAL_US      = 1500;
const bool  INVERT_STEER    = true;  // set true if left/right is backwards
const bool  INVERT_THROTTLE = false;  // set true if forward/reverse is backwards

void setNeutral() {
  steer.writeMicroseconds(NEUTRAL_US);
  esc.writeMicroseconds(NEUTRAL_US);
}

void setup() {
  Serial.begin(115200);

  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  steer.setPeriodHertz(50);
  esc.setPeriodHertz(50);
  steer.attach(STEER_PIN, 1000, 2000);
  esc.attach(THROTTLE_PIN, 1000, 2000);

  setNeutral();
  delay(3000);              // let the ESC arm at neutral

  xboxController.begin();
}

void loop() {
  xboxController.onLoop();

  if (xboxController.isConnected() &&
      !xboxController.isWaitingForFirstNotification()) {

    // Steering: left stick horizontal, 0-65535, center ~32768
    int lx = (int)xboxController.xboxNotif.joyLHori - 32768;
    if (abs(lx) < DEADZONE) lx = 0;
    float s = constrain(lx / 32768.0, -1.0, 1.0);   // -1.0 to 1.0
    if (INVERT_STEER) s = -s;
    int steerUs = NEUTRAL_US + (int)(s * STEER_MAX * 500);

    // Throttle: RT forward, LT reverse, each 0-1023
    int rt = xboxController.xboxNotif.trigRT;
    int lt = xboxController.xboxNotif.trigLT;
    float t = (rt - lt) / 1023.0;                   // -1.0 to 1.0
    t = t * fabs(t);                                // gentle curve near center
    if (INVERT_THROTTLE) t = -t;
    int throttleUs = NEUTRAL_US + (int)(t * THROTTLE_MAX * 500);

    steer.writeMicroseconds(constrain(steerUs, 1000, 2000));
    esc.writeMicroseconds(constrain(throttleUs, 1000, 2000));

  } else {
    setNeutral();   // failsafe: stop and center on disconnect

    static unsigned long lastMsg = 0;
    if (millis() - lastMsg > 1000) {
      Serial.println("Not connected");
      lastMsg = millis();
    }
    if (xboxController.getCountFailedConnection() > 2) {
      ESP.restart();
    }
  }

  delay(20);
}