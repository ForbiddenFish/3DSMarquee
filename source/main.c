#include <3ds.h>
#include <stdio.h>
#include <string.h>

#define MSG_COUNT 1
#define TICKER_WIN 34

typedef enum {
    MODE_SCROLL = 0,
    MODE_STATIC = 1
} DisplayMode;

typedef struct {
    const char *tag;
    char ticker_text[128];
    const char *subline;
} BoothMessage;

static const int SPEED_DELAYS[] = {12, 6, 3};
static const char *SPEED_NAMES[] = {"SLOW", "MED", "FAST"};

static void print_ticker_window(const char *text, int offset, int win_len) {
    char padded[256];
    snprintf(padded, sizeof(padded), "%s   ***   ", text);
    int len = (int)strlen(padded);
    if (len <= 0) return;

    int start = offset % len;
    for (int i = 0; i < win_len; i++) {
        putchar(padded[(start + i) % len]);
    }
}

static void print_static_line(const char *text, int win_len) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%-*.*s", win_len, win_len, text);
    printf("%s", buf);
}

static void draw_booth_ui(PrintConsole *top, PrintConsole *bottom,
                          const BoothMessage *msgs, int msg_idx,
                          DisplayMode mode, int scroll_pos,
                          bool paused, int speed_idx) {
    const BoothMessage *m = &msgs[msg_idx];
    const char *mode_label = (mode == MODE_SCROLL) ? "SCROLL" : "STATIC";

    consoleSelect(top);
    printf("\x1b[2;3H[%s]%s",
           mode_label,
           (mode == MODE_SCROLL && paused) ? " [PAUSED]   " : "            ");
    printf("\x1b[6;3H====================================");
    printf("\x1b[8;3H");
    if (mode == MODE_SCROLL) {
        print_ticker_window(m->ticker_text, scroll_pos, TICKER_WIN);
    } else {
        print_static_line(m->ticker_text, TICKER_WIN);
    }
    printf("\n\x1b[10;3H====================================");
    printf("\x1b[12;3H%s", m->subline);

    consoleSelect(bottom);
    consoleClear();
    printf("\x1b[2;4H3DSMarquee Controls:");
    for (int i = 0; i < MSG_COUNT; i++) {
        char marker = (i == msg_idx) ? '>' : ' ';
        printf("\x1b[%d;4H%c [%s]", i + 4, marker, msgs[i].tag);
    }
    printf("\x1b[9;4HMode: %-6s  Speed: %-4s",
           mode_label, SPEED_NAMES[speed_idx]);
    printf("\x1b[10;4HState: %s",
           (mode == MODE_STATIC) ? "FIXED" : (paused ? "PAUSED" : "SCROLLING"));
    printf("\x1b[12;4HUp/Dn: Msg  X: Mode  Y: Edit");
    printf("\x1b[13;4HL/R: Speed A: Pause START: Exit");

}

int main(int argc, char **argv) {
    gfxInitDefault();

    PrintConsole topScreen, bottomScreen;
    consoleInit(GFX_TOP, &topScreen);
    consoleInit(GFX_BOTTOM, &bottomScreen);

    BoothMessage msgs[MSG_COUNT] = {
        {
            "Sample Message",
            "This is sample text, feel free to change by pressing Y",
	    ""
        }
    };

    int msg_idx = 0;
    int speed_idx = 1;
    int scroll_pos = 0;
    int tick_counter = 0;
    bool paused = false;
    DisplayMode mode = MODE_SCROLL;

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();

        if (kDown & KEY_START) {
            break;
        }
        if (kDown & KEY_DUP) {
            msg_idx = (msg_idx - 1 + MSG_COUNT) % MSG_COUNT;
            scroll_pos = 0;
            tick_counter = 0;
        }
        if (kDown & KEY_DDOWN) {
            msg_idx = (msg_idx + 1) % MSG_COUNT;
            scroll_pos = 0;
            tick_counter = 0;
        }
        if (kDown & KEY_L) {
            speed_idx = (speed_idx - 1 + 3) % 3;
        }
        if (kDown & KEY_R) {
            speed_idx = (speed_idx + 1) % 3;
        }
        if (kDown & KEY_X) {
            mode = (mode == MODE_SCROLL) ? MODE_STATIC : MODE_SCROLL;
            scroll_pos = 0;
            tick_counter = 0;
        }
        if (kDown & KEY_A) {
            paused = !paused;
        }
	if (kDown & KEY_Y) {
    SwkbdState swkbd;
    char input_buf[128] = {0};

    swkbdInit(&swkbd, SWKBD_TYPE_NORMAL, 2, 100);
    swkbdSetHintText(&swkbd, "Enter ticker text");
    swkbdSetInitialText(&swkbd, msgs[msg_idx].ticker_text);

    SwkbdButton button = swkbdInputText(&swkbd, input_buf, sizeof(input_buf));
    if (button == SWKBD_BUTTON_RIGHT && input_buf[0] != '\0') {
        snprintf(msgs[msg_idx].ticker_text, sizeof(msgs[msg_idx].ticker_text), "%s", input_buf);
	msgs[msg_idx].tag = "Custom Message";
        scroll_pos = 0;
        tick_counter = 0;
    }
}

        if (mode == MODE_SCROLL && !paused) {
            tick_counter++;
            if (tick_counter >= SPEED_DELAYS[speed_idx]) {
                tick_counter = 0;
                scroll_pos++;
            }
        }

        draw_booth_ui(&topScreen, &bottomScreen, msgs, msg_idx,
                      mode, scroll_pos, paused, speed_idx);

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}
