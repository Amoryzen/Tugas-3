#include <stdio.h>

// --- FSM 1: Debouncer ---
typedef enum { RELEASED, MAYBE_PRESSED, PRESSED, MAYBE_RELEASED } DebounceState;

typedef struct {
    DebounceState state;
    int timer;
    int clean_out;
} Debouncer;

void fsm_debouncer_update(Debouncer *d, int raw_in) {
    switch (d->state) {
        case RELEASED:
            if (raw_in == 1) {
                d->state = MAYBE_PRESSED;
                d->timer = 0;
            }
            break;
        case MAYBE_PRESSED:
            d->timer++;
            if (raw_in == 0) d->state = RELEASED;
            else if (d->timer >= 2) {
                d->state = PRESSED;
                d->clean_out = 1;
            }
            break;
        case PRESSED:
            if (raw_in == 0) {
                d->state = MAYBE_RELEASED;
                d->timer = 0;
            }
            break;
        case MAYBE_RELEASED:
            d->timer++;
            if (raw_in == 1) d->state = PRESSED;
            else if (d->timer >= 2) {
                d->state = RELEASED;
                d->clean_out = 0;
            }
            break;
    }
}

// --- FSM 2: Edge Detector ---
typedef enum { WAIT_HIGH, PULSE_OUT, WAIT_LOW } EdgeState;

typedef struct {
    EdgeState state;
    int tick_out;
} EdgeDetector;

void fsm_edge_update(EdgeDetector *e, int clean_in) {
    switch (e->state) {
        case WAIT_HIGH:
            e->tick_out = 0;
            if (clean_in == 1) {
                e->state = PULSE_OUT;
                e->tick_out = 1;
            }
            break;
        case PULSE_OUT:
            e->tick_out = 0;
            e->state = WAIT_LOW; // Tick hanya 1 siklus
            break;
        case WAIT_LOW:
            if (clean_in == 0) e->state = WAIT_HIGH;
            break;
    }
}

// --- FSM 3: Main Logic Lampu Geser ---
int led_geser = 1; // Posisi awal LED 1 menyala

void fsm_geser_main_update(int tick_kiri, int tick_kanan) {
    if (tick_kiri) {
        led_geser--;
        if (led_geser < 1) led_geser = 5; // Wrap ke kanan
    }
    if (tick_kanan) {
        led_geser++;
        if (led_geser > 5) led_geser = 1; // Wrap ke kiri
    }
}

int main() {
    Debouncer deb_kiri = {RELEASED, 0, 0};
    Debouncer deb_kanan = {RELEASED, 0, 0};
    EdgeDetector edge_kiri = {WAIT_HIGH, 0};
    EdgeDetector edge_kanan = {WAIT_HIGH, 0};

    int time_ticks = 0;
    char input;
    int btn_kiri_raw = 0;
    int btn_kanan_raw = 0;

    printf("--- Simulasi FSM Geser ---\n");
    printf("Kontrol: 'l' (Kiri on/off), 'r' (Kanan on/off)\n");
    printf("Tekan ENTER kosong untuk maju 10ms (1 tick).\n");
    printf("Ketik 'q' untuk keluar.\n\n");

    while (1) {
        fsm_debouncer_update(&deb_kiri, btn_kiri_raw);
        fsm_edge_update(&edge_kiri, deb_kiri.clean_out);

        fsm_debouncer_update(&deb_kanan, btn_kanan_raw);
        fsm_edge_update(&edge_kanan, deb_kanan.clean_out);

        fsm_geser_main_update(edge_kiri.tick_out, edge_kanan.tick_out);

        printf("[Waktu: %4d ms] Geser LED: [", time_ticks * 10);
        for (int i = 1; i <= 5; i++) {
            if (i == led_geser) printf("O");
            else printf("-");
        }
        printf("]\n");

        printf("> ");
        input = getchar();

        while (input != '\n' && getchar() != '\n');

        if (input == 'q') break;
        if (input == 'l') btn_kiri_raw = !btn_kiri_raw;
        if (input == 'r') btn_kanan_raw = !btn_kanan_raw;

        time_ticks++;
    }

    return 0;
}
