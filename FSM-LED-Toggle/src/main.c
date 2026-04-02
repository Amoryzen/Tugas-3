#include <stdio.h>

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
    switch (t_state) {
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

int main() {
    int time_ticks = 0;
    char input;
    int btn_toggle_raw = 0; // 0 = dilepas, 1 = ditekan

    printf("--- Simulasi FSM Toggle ---\n");
    printf("Kontrol: 't' untuk toggle status tombol\n");
    printf("Tekan ENTER kosong untuk maju 10ms (1 tick).\n");
    printf("Ketik 'q' untuk keluar.\n\n");

    while (1) {
        fsm_toggle_update(btn_toggle_raw);

        printf("[Waktu: %4d ms] Toggle LED: [%c]\n", time_ticks * 10, led_toggle ? 'O' : 'X');

        printf("> ");
        input = getchar();

        while (input != '\n' && getchar() != '\n');

        if (input == 'q') break;
        if (input == 't') btn_toggle_raw = !btn_toggle_raw;

        time_ticks++;
    }

    return 0;
}
