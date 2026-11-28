#include "watch_face.h"
#include "display_driver.h"
#include "power_manager.h"

#define COLOR_BLACK 0x0000
#define COLOR_GREEN 0x07E0
#define COLOR_DARK_GREEN 0x03E0

#define MAIN_SIZE   6
#define MAIN_Y      90
#define H1_X        40
#define H2_X        78
#define COLON_X     117
#define M1_X        132
#define M2_X        170

#define SEC_SIZE    3
#define SEC_Y       170
#define S1_X        102
#define S2_X        123

static const uint8_t DIGITS[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};

static int s_last_hour = -1;
static int s_last_min = -1;
static int s_last_sec = -1;

static int s_last_day   = -1;
static int s_last_month = -1;
static int s_last_year  = -1;

static uint16_t s_fg_color = COLOR_GREEN;

void watch_face_set_color(uint16_t color)
{
    s_fg_color = color;
}

static void draw_digit(int x, int y, int size, int digit)
{
    if(digit < 0 || digit > 9) return;

    int len = size * 3;
    uint8_t mask = DIGITS[digit];
    
    const int bars[7][4] = {
        { x + size,       y,                  len,  size }, // 0: a
        { x + size + len, y + size,           size, len  }, // 1: b
        { x + size + len, y + 2 * size + len, size, len  }, // 2: c
        { x + size,       y + 2 * size + 2 * len, len, size }, // 3: d
        { x,              y + 2 * size + len, size, len  }, // 4: e
        { x,              y + size,           size, len  }, // 5: f
        { x + size,       y + size + len,     len,  size }  // 6: g
    };

    for(int i = 0; i < 7; i++)
    {
        uint16_t color = ((mask >> i) & 1) ? s_fg_color : COLOR_BLACK;
        display_fill_rect(bars[i][0], bars[i][1], bars[i][2], bars[i][3], color);
    }
}

static void draw_separators(void)
{
    display_fill_rect(COLON_X, MAIN_Y + 14, MAIN_SIZE, MAIN_SIZE, s_fg_color);
    display_fill_rect(COLON_X, MAIN_Y + 34, MAIN_SIZE, MAIN_SIZE, s_fg_color);

    display_fill_rect(86,  239, SEC_SIZE, SEC_SIZE, s_fg_color);
    display_fill_rect(122, 239, SEC_SIZE, SEC_SIZE, s_fg_color); 
}

void watch_face_redraw(void)
{
    s_last_hour  = -1;
    s_last_min   = -1;
    s_last_sec   = -1;
    s_last_day   = -1;
    s_last_month = -1;
    s_last_year  = -1;
    draw_separators();
}

void watch_face_init(void)
{
    display_fill_rect(0, 0, display_width(), display_height(), COLOR_BLACK);
    watch_face_redraw();
}
void watch_face_update(const struct tm* t)
{
    if(t == NULL) return;

    if(t->tm_hour != s_last_hour)
    {
        draw_digit(H1_X, MAIN_Y, MAIN_SIZE, t->tm_hour / 10);
        draw_digit(H2_X, MAIN_Y, MAIN_SIZE, t->tm_hour % 10);
        s_last_hour = t->tm_hour;
    }

    if(t->tm_min != s_last_min)
    {
        draw_digit(M1_X, MAIN_Y, MAIN_SIZE, t->tm_min / 10);
        draw_digit(M2_X, MAIN_Y, MAIN_SIZE, t->tm_min % 10);
        s_last_min = t->tm_min;
    }

    if(t->tm_sec != s_last_sec)
    {
        draw_digit(S1_X, SEC_Y, SEC_SIZE, t->tm_sec / 10);
        draw_digit(S2_X, SEC_Y, SEC_SIZE, t->tm_sec % 10);
        s_last_sec = t->tm_sec;
    }

    if (t->tm_mday != s_last_day)
    {
        draw_digit(43, 215, SEC_SIZE, t->tm_mday / 10);
        draw_digit(61, 215, SEC_SIZE, t->tm_mday % 10);
        s_last_day = t->tm_mday;
    }

    int month = t->tm_mon + 1;
    if (month != s_last_month)
    {
        draw_digit(85,  215, SEC_SIZE, month / 10);
        draw_digit(103, 215, SEC_SIZE, month % 10);
        s_last_month = month;
    }

    int year = t->tm_year + 1900;
    if (year != s_last_year) 
    {
        draw_digit(127, 215, SEC_SIZE, (year / 1000) % 10); 
        draw_digit(145, 215, SEC_SIZE, (year / 100) % 10);  
        draw_digit(163, 215, SEC_SIZE, (year / 10) % 10);   
        draw_digit(181, 215, SEC_SIZE, year % 10);
        s_last_year = year;
    }
}