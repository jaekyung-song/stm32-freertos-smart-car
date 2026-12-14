/*
 * lcd_task.c
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 */

#include "lcd_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "../../message.h"
#include "i2c.h"
#include "../../../driver/lcd/lcd.h"
#include <stdio.h>
#include <string.h>

#define LCD_UPDATE_MS 100U

static const char *const drive_state_text[] = {
    "STOP", "FWD", "CHECK", "LEFT", "RIGHT", "BACK"
};

void lcd_task(void const *argument)
{
    (void)argument;
    char previous_top_line[17] = "";
    char previous_bottom_line[17] = "";
    char top_line[17];
    char bottom_line[17];

    Lcd_init(&hi2c1);

    for (;;)
    {
        uint32_t lcd_drive_mode;
        uint32_t lcd_drive_state;
        uint32_t lcd_auto_pwm;

        taskENTER_CRITICAL();
        lcd_drive_mode = shared_drive_mode;
        lcd_drive_state = shared_drive_state;
        lcd_auto_pwm = shared_auto_pwm;
        taskEXIT_CRITICAL();

        if (lcd_drive_state >= sizeof(drive_state_text) / sizeof(drive_state_text[0]))
        {
            lcd_drive_state = DRIVE_STOP;
        }

        if (lcd_drive_mode == DRIVE_MODE_AUTO)
        {
            snprintf(top_line, sizeof(top_line), "AUTO  PWM:%03u   ",
                     (unsigned int)(lcd_auto_pwm % 1000U));
        }
        else
        {
            snprintf(top_line, sizeof(top_line), "MANUAL PWM:APP  ");
        }
        snprintf(bottom_line, sizeof(bottom_line), "STATE:%-10.10s",
                 drive_state_text[lcd_drive_state]);

        if (strcmp(top_line, previous_top_line) != 0)
        {
            Lcd_writeStringXY(0, 0, top_line);
            strcpy(previous_top_line, top_line);
        }
        if (strcmp(bottom_line, previous_bottom_line) != 0)
        {
            Lcd_writeStringXY(1, 0, bottom_line);
            strcpy(previous_bottom_line, bottom_line);
        }

        osDelay(LCD_UPDATE_MS);
    }
}
