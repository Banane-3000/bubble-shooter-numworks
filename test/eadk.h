#ifndef EADK_STUB_H
#define EADK_STUB_H
/* STUB local (verification de syntaxe uniquement) - le vrai eadk.h vient du SDK NumWorks */
#include <stdint.h>
#include <stdbool.h>
typedef uint16_t eadk_color_t;
typedef struct { uint16_t x, y; } eadk_point_t;
typedef struct { uint16_t x, y, width, height; } eadk_rect_t;
typedef uint64_t eadk_keyboard_state_t;
typedef enum { eadk_key_left, eadk_key_up, eadk_key_down, eadk_key_right, eadk_key_ok, eadk_key_back, eadk_key_home, eadk_key_exe, eadk_key_four, eadk_key_five, eadk_key_six } eadk_key_t;
eadk_keyboard_state_t eadk_keyboard_scan(void);
static inline bool eadk_keyboard_key_down(eadk_keyboard_state_t s, eadk_key_t k) { return (s >> k) & 1; }
void eadk_display_push_rect_uniform(eadk_rect_t r, eadk_color_t c);
void eadk_display_push_rect(eadk_rect_t r, const eadk_color_t *p);
void eadk_display_draw_string(const char *s, eadk_point_t p, bool large, eadk_color_t fg, eadk_color_t bg);
void eadk_display_wait_for_vblank(void);
uint64_t eadk_timing_millis(void);
void eadk_timing_msleep(uint32_t ms);
#endif
