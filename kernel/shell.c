#include "shell.h"
#include "graphics.h"
#include "keyboard.h"
#include "fat32.h"
#include <string.h>

#define MAX_CMD_LEN 64
#define MAX_LINES 15
#define LINE_HEIGHT 16

static char current_cmd[MAX_CMD_LEN];
static int cmd_ptr = 0;

static char history[MAX_LINES][MAX_CMD_LEN];
static int history_count = 0;

void shell_init(void) {
    memset(current_cmd, 0, MAX_CMD_LEN);
    cmd_ptr = 0;
    
    // Welcome message
    strcpy(history[0], "MyCoolOS Shell v1.0");
    strcpy(history[1], "Komutlar: ls, cat <dosya>");
    strcpy(history[2], "> ");
    history_count = 3;
}

static void execute_command(const char* cmd) {
    if (history_count >= MAX_LINES - 2) {
        // Shift history up
        for (int i = 0; i < MAX_LINES - 1; i++) {
            strcpy(history[i], history[i+1]);
        }
        history_count--;
    }

    if (strncmp(cmd, "ls", 2) == 0) {
        fat32_list_files(history[history_count++]);
    } 
    else if (strncmp(cmd, "cat ", 4) == 0) {
        char content[512] = {0};
        fat32_read_file(cmd + 4, content);
        if (content[0] != 0) {
            // Sadece ilk 50 karakteri ekleyelim yer darligindan
            strncpy(history[history_count++], content, 60);
        } else {
            strcpy(history[history_count++], "Dosya bulunamadi.");
        }
    }
    else if (strlen(cmd) > 0) {
        strcpy(history[history_count++], "Bilinmeyen komut.");
    }

    strcpy(history[history_count++], "> ");
}

void shell_update(void) {
    char c = keyboard_get_key();
    if (c == 0) return;

    if (c == '\n') {
        execute_command(current_cmd);
        memset(current_cmd, 0, MAX_CMD_LEN);
        cmd_ptr = 0;
    } 
    else if (c == '\b') {
        if (cmd_ptr > 0) {
            current_cmd[--cmd_ptr] = '\0';
        }
    } 
    else if (cmd_ptr < MAX_CMD_LEN - 1) {
        current_cmd[cmd_ptr++] = c;
        current_cmd[cmd_ptr] = '\0';
    }
}

void shell_draw(int x, int y, int w, int h) {
    // Arka plan
    graphics_draw_rect(x, y, w, h, 0x111111);
    graphics_draw_rect(x, y, w, 20, 0x333333);
    graphics_put_string(x + 5, y + 2, "Terminal", COLOR_WHITE);

    // Satirlari ciz
    for (int i = 0; i < history_count; i++) {
        graphics_put_string(x + 5, y + 25 + (i * LINE_HEIGHT), history[i], COLOR_GREEN);
    }
    
    // Mevcut komutu en son satira ekle
    char full_line[MAX_CMD_LEN + 4] = "> ";
    strcat(full_line, current_cmd);
    graphics_put_string(x + 5, y + 25 + ((history_count - 1) * LINE_HEIGHT), full_line, COLOR_WHITE);
}

void shell_task(void) {
    shell_init();
    fat32_init();
    
    while(1) {
        shell_update();
        // Shell kendi icinde yield etmiyor çünkü kernel loop'u onu her saniye cagirabilir
        // Ama thread olarak calisacaksa:
        __asm__ volatile("pause");
    }
}
