#pragma once
#include <time.h>
#include <stdint.h>
#include <time.h>

#define WATCH_COLOR_BLACK      0x0000
#define WATCH_COLOR_GREEN      0x07E0
#define WATCH_COLOR_DARK_GREEN 0x03E0

void watch_face_init(void);
void watch_face_invalidate(void);
void watch_face_update(const struct tm* t);
void watch_face_set_color(uint16_t color);