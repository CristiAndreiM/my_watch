#pragma once
#include <time.h>
#include <stdint.h>
#include <time.h>

void watch_face_init(void);
void watch_face_update(const struct tm* t);
void watch_face_set_color(uint16_t color);
void watch_face_redraw(void);