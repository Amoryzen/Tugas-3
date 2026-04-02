#include <Arduino.h>

#define BTN_TOGGLE_PIN 14
#define LED_TOGGLE_PIN 25

typedef enum { OFF_IDLE, OFF_PRESSED, ON_WAIT_RELEASE, ON_IDLE, ON_PRESSED, OFF_WAIT_RELEASE } ToggleState;

ToggleState t_state = OFF_IDLE;
int t_timer = 0;
int led_toggle_status = 0; 

unsigned long last_time = 0;
const int TICK_INTERVAL_MS = 10; 

void fsm_toggle_update(int btn_raw) {
    switch(t_state) {
        case OFF_IDLE:
            if (btn_raw == 1) { t_state = OFF_PRESSED; t_timer = 0; }
            break;
        case OFF_PRESSED:
            t_timer++;
            if (btn_raw == 0 && t_timer < 100) { t_state = ON_IDLE; led_toggle_status = 1; } 
            else if (t_timer >= 100) { t_state = ON_WAIT_RELEASE; led_toggle_status = 1; }
            break;
        case ON_WAIT_RELEASE:
            if (btn_raw == 0) t_state = ON_IDLE;
            break;
        case ON_IDLE:
            if (btn_raw == 1) { t_state = ON_PRESSED; t_timer = 0; }
            break;
        case ON_PRESSED:
            t_timer++;
            if (btn_raw == 0 && t_timer < 100) { t_state = ON_IDLE; } 
            else if (t_timer >= 100) { t_state = OFF_WAIT_RELEASE; led_toggle_status = 0; }
            break;
        case OFF_WAIT_RELEASE:
            if (btn_raw == 0) t_state = OFF_IDLE;
            break;
    }
}

void setup() {
    pinMode(BTN_TOGGLE_PIN, INPUT_PULLUP);
    pinMode(LED_TOGGLE_PIN, OUTPUT);
    last_time = millis();
}

void loop() {
    if (millis() - last_time >= TICK_INTERVAL_MS) {
        last_time = millis();
        
        // Logika PULLUP: terbaca 0 saat ditekan. Kita invert menjadi 1.
        int raw_toggle = !digitalRead(BTN_TOGGLE_PIN);
        
        fsm_toggle_update(raw_toggle);
        
        digitalWrite(LED_TOGGLE_PIN, led_toggle_status ? HIGH : LOW);
    }
}