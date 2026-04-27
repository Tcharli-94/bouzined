#include <Arduino.h>
#include "LilyGo_AMOLED.h"
#include "LV_Helper.h"
#include <lvgl.h>

LilyGo_Class amoled;

static lv_obj_t *labelTitle;
static lv_obj_t *labelStatus;
static lv_obj_t *labelCh1;
static lv_obj_t *labelCh2;
static lv_obj_t *labelCh3;
static lv_obj_t *labelCh4;

static uint32_t lastUpdate = 0;
static float phase = 0.0f;

void updateValues()
{
    float v1 = 245.0f + 20.0f * sinf(phase);
    float v2 = 252.0f + 18.0f * sinf(phase + 0.7f);
    float v3 = 238.0f + 22.0f * sinf(phase + 1.4f);
    float v4 = 249.0f + 16.0f * sinf(phase + 2.1f);

    lv_label_set_text_fmt(labelCh1, "CH1 : %.1f mbar", v1);
    lv_label_set_text_fmt(labelCh2, "CH2 : %.1f mbar", v2);
    lv_label_set_text_fmt(labelCh3, "CH3 : %.1f mbar", v3);
    lv_label_set_text_fmt(labelCh4, "CH4 : %.1f mbar", v4);

    float spread = max(max(v1, v2), max(v3, v4)) - min(min(v1, v2), min(v3, v4));

    if (spread < 8.0f) {
        lv_label_set_text(labelStatus, "Etat : EQUILIBRE");
        lv_obj_set_style_text_color(labelStatus, lv_palette_main(LV_PALETTE_GREEN), 0);
    } else if (spread < 20.0f) {
        lv_label_set_text(labelStatus, "Etat : ECART MODERE");
        lv_obj_set_style_text_color(labelStatus, lv_palette_main(LV_PALETTE_ORANGE), 0);
    } else {
        lv_label_set_text(labelStatus, "Etat : ECART IMPORTANT");
        lv_obj_set_style_text_color(labelStatus, lv_palette_main(LV_PALETTE_RED), 0);
    }

    phase += 0.25f;
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n\n=== BOUZINED ETAPE 0 - DEMARRAGE ===");

    bool ok = amoled.begin();
    if (!ok) {
        Serial.println("ERREUR : amoled.begin() a échoué !");
        while (1) {
            delay(1000);
        }
    }

    Serial.println("✓ Écran AMOLED initialisé");

    amoled.setBrightness(180);
    beginLvglHelper(amoled);

    Serial.println("✓ LVGL Helper démarré");

    // === CONFIG ÉCRAN ===
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
    lv_obj_set_style_bg_opa(lv_scr_act(), LV_OPA_COVER, 0);

    // === TITRE ===
    labelTitle = lv_label_create(lv_scr_act());
    lv_label_set_text(labelTitle, "BOUZINED");
    lv_obj_set_style_text_color(labelTitle, lv_color_white(), 0);
    lv_obj_set_style_text_font(labelTitle, &lv_font_montserrat_24, 0);
    lv_obj_align(labelTitle, LV_ALIGN_TOP_MID, 0, 18);

    // === STATUS ===
    labelStatus = lv_label_create(lv_scr_act());
    lv_label_set_text(labelStatus, "Etat : INIT");
    lv_obj_set_style_text_color(labelStatus, lv_color_white(), 0);
    lv_obj_set_style_text_font(labelStatus, &lv_font_montserrat_16, 0);
    lv_obj_align(labelStatus, LV_ALIGN_TOP_MID, 0, 50);

    // === LABELS CAPTEURS ===
    labelCh1 = lv_label_create(lv_scr_act());
    labelCh2 = lv_label_create(lv_scr_act());
    labelCh3 = lv_label_create(lv_scr_act());
    labelCh4 = lv_label_create(lv_scr_act());

    lv_obj_set_style_text_color(labelCh1, lv_color_white(), 0);
    lv_obj_set_style_text_color(labelCh2, lv_color_white(), 0);
    lv_obj_set_style_text_color(labelCh3, lv_color_white(), 0);
    lv_obj_set_style_text_color(labelCh4, lv_color_white(), 0);

    lv_obj_set_style_text_font(labelCh1, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_font(labelCh2, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_font(labelCh3, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_font(labelCh4, &lv_font_montserrat_14, 0);

    lv_obj_align(labelCh1, LV_ALIGN_LEFT_MID, 20, -40);
    lv_obj_align(labelCh2, LV_ALIGN_LEFT_MID, 20, -10);
    lv_obj_align(labelCh3, LV_ALIGN_LEFT_MID, 20, 20);
    lv_obj_align(labelCh4, LV_ALIGN_LEFT_MID, 20, 50);

    updateValues();
    Serial.println("✓ Interface LVGL créée");
    Serial.println("=== BOUZINED PRÊT ===\n");
}

void loop()
{
    lv_timer_handler();

    if (millis() - lastUpdate > 500) {
        lastUpdate = millis();
        updateValues();
    }

    delay(5);
}
