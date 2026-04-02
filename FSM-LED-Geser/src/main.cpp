#include <Arduino.h>

#define BTN_KIRI_PIN   26
#define BTN_KANAN_PIN  27

const int LED_GESER_PINS[5] = {32, 33, 4, 5, 18};

unsigned long last_time = 0;
const int TICK_INTERVAL_MS = 10; 

// Struct dan Enum untuk Debouncer
typedef enum { RELEASED, MAYBE_PRESSED, PRESSED, MAYBE_RELEASED } DebounceState;
typedef struct { DebounceState state; int timer; int clean_out; } Debouncer;

void fsm_debouncer_update(Debouncer *d, int raw_in) {
    switch(d->state) {
        case RELEASED:
            if (raw_in == 1) { d->state = MAYBE_PRESSED; d->timer = 0; }
            break;
        case MAYBE_PRESSED:
            d->timer++;
            if (raw_in == 0) d->state = RELEASED;
            else if (d->timer >= 2) { d->state = PRESSED; d->clean_out = 1; } 
            break;
        case PRESSED:
            if (raw_in == 0) { d->state = MAYBE_RELEASED; d->timer = 0; }
            break;
        case MAYBE_RELEASED:
            d->timer++;
            if (raw_in == 1) d->state = PRESSED;
            else if (d->timer >= 2) { d->state = RELEASED; d->clean_out = 0; }
            break;
    }
}

// Struct dan Enum untuk Edge Detector
typedef enum { WAIT_HIGH, PULSE_OUT, WAIT_LOW } EdgeState;
typedef struct { EdgeState state; int tick_out; } EdgeDetector;

void fsm_edge_update(EdgeDetector *e, int clean_in) {
    switch(e->state) {
        case WAIT_HIGH:
            e->tick_out = 0;
            if (clean_in == 1) { e->state = PULSE_OUT; e->tick_out = 1; }
            break;
        case PULSE_OUT:
            e->tick_out = 0; e->state = WAIT_LOW; 
            break;
        case WAIT_LOW:
            if (clean_in == 0) e->state = WAIT_HIGH;
            break;
    }
}

// Logika Utama Geser
int led_geser_posisi = 1;

void fsm_geser_main_update(int tick_kiri, int tick_kanan) {
    if (tick_kiri) {
        led_geser_posisi--;
        if (led_geser_posisi < 1) led_geser_posisi = 5; 
    }
    if (tick_kanan) {
        led_geser_posisi++;
        if (led_geser_posisi > 5) led_geser_posisi = 1; 
    }
}

// Instansiasi Variabel
Debouncer deb_kiri = {RELEASED, 0, 0};
Debouncer deb_kanan = {RELEASED, 0, 0};
EdgeDetector edge_kiri = {WAIT_HIGH, 0};
EdgeDetector edge_kanan = {WAIT_HIGH, 0};

void setup() {
    pinMode(BTN_KIRI_PIN, INPUT_PULLUP);
    pinMode(BTN_KANAN_PIN, INPUT_PULLUP);

    for (int i = 0; i < 5; i++) {
        pinMode(LED_GESER_PINS[i], OUTPUT);
    }
    last_time = millis();
}

void loop() {
    if (millis() - last_time >= TICK_INTERVAL_MS) {
        last_time = millis();

        int raw_kiri  = !digitalRead(BTN_KIRI_PIN);
        int raw_kanan = !digitalRead(BTN_KANAN_PIN);

        // Eksekusi berurutan (cascade)
        fsm_debouncer_update(&deb_kiri, raw_kiri);
        fsm_edge_update(&edge_kiri, deb_kiri.clean_out);

        fsm_debouncer_update(&deb_kanan, raw_kanan);
        fsm_edge_update(&edge_kanan, deb_kanan.clean_out);

        fsm_geser_main_update(edge_kiri.tick_out, edge_kanan.tick_out);

        // Tulis output ke LED
        for (int i = 0; i < 5; i++) {
            if ((i + 1) == led_geser_posisi) {
                digitalWrite(LED_GESER_PINS[i], HIGH);
            } else {
                digitalWrite(LED_GESER_PINS[i], LOW);
            }
        }
    }
}