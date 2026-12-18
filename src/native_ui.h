#ifndef NATIVE_UI_H
#define NATIVE_UI_H
#include <stdint.h>
#define NATIVE_WIDTH 1920
#define NATIVE_HEIGHT 1080
/* Public pad masks, matched to OpenOrbis in native_display.c. */
enum
{
    UI_UP = 0x10,
    UI_RIGHT = 0x20,
    UI_DOWN = 0x40,
    UI_LEFT = 0x80,
    UI_L2 = 0x100,
    UI_L1 = 0x400,
    UI_R1 = 0x800,
    UI_TRIANGLE = 0x1000,
    UI_CIRCLE = 0x2000,
    UI_CROSS = 0x4000,
    UI_SQUARE = 0x8000,
    UI_OPTIONS = 8
};
int native_ui_init(const char *root, const char *address);
/* Buttons are edges, not held states. Main thread only. */
void native_ui_input(uint32_t buttons);
void native_ui_draw(uint32_t *pixels);
int native_ui_page(void);
#ifdef PS4DM_TEST_NATIVE_UI
void native_ui_test_files(int *slot,int *folder,int *count,int *selected_id,int *detail);
void native_ui_test_apps(int *storage,int *status,int *count,int *selected_index,int *detail);
#endif
#endif
