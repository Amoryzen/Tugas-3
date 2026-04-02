#include <stdio.h>
#include <stdlib.h>

// ==========================================
// BAGIAN A: FSM FLAT (LAMPU TOGGLE)
// ==========================================
typedef enum { 
    OFF_IDLE, 
    OFF_PRESSED, 
    ON_WAIT_RELEASE, 
    ON_IDLE, 
    ON_PRESSED, 
    OFF_WAIT_RELEASE 
} ToggleState;

ToggleState t_state = OFF_IDLE;
int t_timer = 0;
int led_toggle = 0; // 0 = Mati, 1 = Nyala

void fsm_toggle_update(int btn_raw) {
    switch(t_state) {
        case OFF_IDLE:
            if (btn_raw == 1) { 
                t_state = OFF_PRESSED; 
                t_timer = 0; 
            }
            break;
        case OFF_PRESSED:
            t_timer++;
            // 100 ticks = 1 detik (asumsi 1 tick = 10ms)
            if (btn_raw == 0 && t_timer < 100) { 
                t_state = ON_IDLE; 
                led_toggle = 1; 
            } else if (t_timer >= 100) { 
                t_state = ON_WAIT_RELEASE; 
                led_toggle = 1; 
            }
            break;
        case ON_WAIT_RELEASE:
            if (btn_raw == 0) t_state = ON_IDLE;
            break;
        case ON_IDLE:
            if (btn_raw == 1) { 
                t_state = ON_PRESSED; 
                t_timer = 0; 
            }
            break;
        case ON_PRESSED:
            t_timer++;
            if (btn_raw == 0 && t_timer < 100) { 
                t_state = ON_IDLE; 
            } else if (t_timer >= 100) { 
                t_state = OFF_WAIT_RELEASE; 
                led_toggle = 0; 
            }
            break;
        case OFF_WAIT_RELEASE:
            if (btn_raw == 0) t_state = OFF_IDLE;
            break;
    }
}

// ==========================================
// BAGIAN B: FSM COMPOSITION (LAMPU GESER)
// ==========================================

// --- FSM 1: Debouncer ---
typedef enum { RELEASED, MAYBE_PRESSED, PRESSED, MAYBE_RELEASED } DebounceState;
typedef struct {
    DebounceState state;
    int timer;
    int clean_out;
} Debouncer;

void fsm_debouncer_update(Debouncer *d, int raw_in) {
    switch(d->state) {
        case RELEASED:
            if (raw_in == 1) { d->state = MAYBE_PRESSED; d->timer = 0; }
            break;
        case MAYBE_PRESSED:
            d->timer++;
            if (raw_in == 0) d->state = RELEASED;
            else if (d->timer >= 2) { d->state = PRESSED; d->clean_out = 1; } // 20ms debounce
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

// --- FSM 2: Edge Detector ---
typedef enum { WAIT_HIGH, PULSE_OUT, WAIT_LOW } EdgeState;
typedef struct {
    EdgeState state;
    int tick_out;
} EdgeDetector;

void fsm_edge_update(EdgeDetector *e, int clean_in) {
    switch(e->state) {
        case WAIT_HIGH:
            e->tick_out = 0;
            if (clean_in == 1) { e->state = PULSE_OUT; e->tick_out = 1; }
            break;
        case PULSE_OUT:
            e->tick_out = 0;
            e->state = WAIT_LOW; // Langsung pindah agar tick hanya 1 siklus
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

// ==========================================
// SIMULASI UTAMA (DESKTOP)
// ==========================================
int main() {
    // Instansiasi FSM untuk tombol kiri dan kanan
    Debouncer deb_kiri = {RELEASED, 0, 0};
    Debouncer deb_kanan = {RELEASED, 0, 0};
    EdgeDetector edge_kiri = {WAIT_HIGH, 0};
    EdgeDetector edge_kanan = {WAIT_HIGH, 0};

    int time_ticks = 0;
    char input;
    
    // Status awal tombol (0 = dilepas, 1 = ditekan)
    int btn_toggle_raw = 0;
    int btn_kiri_raw = 0;
    int btn_kanan_raw = 0;

    printf("--- Simulasi FSM Tugas 3 ---\n");
    printf("Kontrol: 't' (Toggle on/off), 'l' (Kiri on/off), 'r' (Kanan on/off)\n");
    printf("Tekan ENTER kosong untuk maju 10ms (1 tick).\n");
    printf("Ketik 'q' untuk keluar.\n\n");

    while (1) {
        // 1. Eksekusi FSM Toggle
        fsm_toggle_update(btn_toggle_raw);

        // 2. Eksekusi FSM Composition (Sesuai urutan cascade)
        fsm_debouncer_update(&deb_kiri, btn_kiri_raw);
        fsm_edge_update(&edge_kiri, deb_kiri.clean_out);

        fsm_debouncer_update(&deb_kanan, btn_kanan_raw);
        fsm_edge_update(&edge_kanan, deb_kanan.clean_out);

        fsm_geser_main_update(edge_kiri.tick_out, edge_kanan.tick_out);

        // 3. Print Status Terkini
        printf("[Waktu: %4d ms] ", time_ticks * 10);
        printf("Toggle LED: [%c] | ", led_toggle ? 'O' : 'X');
        
        printf("Geser LED: [");
        for(int i=1; i<=5; i++) {
            if (i == led_geser) printf("O"); else printf("-");
        }
        printf("]\n");

        // 4. Baca Input Keyboard untuk Loop Selanjutnya
        printf("> ");
        input = getchar();
        
        // Membersihkan buffer stdin
        while (input != '\n' && getchar() != '\n'); 

        if (input == 'q') break;
        if (input == 't') btn_toggle_raw = !btn_toggle_raw; // Ubah status tombol toggle
        if (input == 'l') btn_kiri_raw = !btn_kiri_raw;     // Ubah status tombol kiri
        if (input == 'r') btn_kanan_raw = !btn_kanan_raw;   // Ubah status tombol kanan
        
        time_ticks++;
    }

    return 0;
}