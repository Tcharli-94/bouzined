/**
 * BOUZINED - 02_BATTERIE_AFFICHAGE
 * Barre de batterie fixe a 75% (blanc si >50%, orange si 20-50%, rouge si <20%)
 * Polices montserrat_28 (titre) + montserrat_16 (labels)
 * Brightness 200
 */

#include <Arduino.h>
#include <LilyGo_AMOLED.h>
#include <LV_Helper.h>

LilyGo_Class amoled;

lv_obj_t *label_ch1;
lv_obj_t *label_ch2;
lv_obj_t *label_ch3;
lv_obj_t *label_ch4;
lv_obj_t *label_batt;
lv_obj_t *bar_batt;

unsigned long lastUpdate = 0;
const unsigned long UPDATE_INTERVAL = 500;
float t = 0.0;

// Batterie fixe a 75% pour cette etape
const int BATT_PERCENT = 75;

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== BOUZINED 02_BATTERIE_AFFICHAGE - DEMARRAGE ===");

    if (!amoled.begin()) {
        Serial.println("Erreur: begin() a echoue");
        while (1) delay(1000);
    }
    amoled.setBrightness(200);
    Serial.println("AMOLED OK - Brightness 200");

    beginLvglHelper(amoled);
    Serial.println("LVGL OK");

    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

    // Titre
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_label_set_text(title, "BOUZINED v0.2");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);

    // Barre de batterie (en haut a droite)
    bar_batt = lv_bar_create(lv_scr_act());
    lv_obj_set_size(bar_batt, 60, 12);
    lv_obj_align(bar_batt, LV_ALIGN_TOP_RIGHT, -10, 14);
    lv_bar_set_range(bar_batt, 0, 100);
    lv_bar_set_value(bar_batt, BATT_PERCENT, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar_batt, lv_color_white(), LV_PART_INDICATOR);

    // Label pourcentage batterie
    label_batt = lv_label_create(lv_scr_act());
    lv_label_set_text_fmt(label_batt, "%d%%", BATT_PERCENT);
    lv_obj_align(label_batt, LV_ALIGN_TOP_RIGHT, -75, 10);
    lv_obj_set_style_text_color(label_batt, lv_color_white(), 0);
    lv_obj_set_style_text_font(label_batt, &lv_font_montserrat_16, 0);

    // CH1
    label_ch1 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch1, LV_ALIGN_LEFT_MID, 20, -60);
    lv_obj_set_style_text_color(label_ch1, lv_color_white(), 0);
    lv_obj_set_style_text_font(label_ch1, &lv_font_montserrat_16, 0);

    // CH2
    label_ch2 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch2, LV_ALIGN_LEFT_MID, 20, -20);
    lv_obj_set_style_text_color(label_ch2, lv_color_white(), 0);
    lv_obj_set_style_text_font(label_ch2, &lv_font_montserrat_16, 0);

    // CH3
    label_ch3 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch3, LV_ALIGN_LEFT_MID, 20, 20);
    lv_obj_set_style_text_color(label_ch3, lv_color_white(), 0);
    lv_obj_set_style_text_font(label_ch3, &lv_font_montserrat_16, 0);

    // CH4
    label_ch4 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch4, LV_ALIGN_LEFT_MID, 20, 60);
    lv_obj_set_style_text_color(label_ch4, lv_color_white(), 0);
    lv_obj_set_style_text_font(label_ch4, &lv_font_montserrat_16, 0);

    Serial.printf("Batterie : %d%% (fixe)\n", BATT_PERCENT);
    Serial.println("UI OK - Boucle demarree");
}

void loop() {
    lv_task_handler();

    unsigned long now = millis();
    if (now - lastUpdate >= UPDATE_INTERVAL) {
        lastUpdate = now;
        t += 0.1;

        float ch1 = 1013.0 + 5.0 * sin(t);
        float ch2 = 1013.0 + 5.0 * sin(t + 1.0);
        float ch3 = 1013.0 + 5.0 * sin(t + 2.0);
        float ch4 = 1013.0 + 5.0 * sin(t + 3.0);

        lv_label_set_text_fmt(label_ch1, "CH1 : %.1f hPa", ch1);
        lv_label_set_text_fmt(label_ch2, "CH2 : %.1f hPa", ch2);
        lv_label_set_text_fmt(label_ch3, "CH3 : %.1f hPa", ch3);
        lv_label_set_text_fmt(label_ch4, "CH4 : %.1f hPa", ch4);

        Serial.printf("Update -> CH1:%.1f CH2:%.1f CH3:%.1f CH4:%.1f\n", ch1, ch2, ch3, ch4);
    }
}
