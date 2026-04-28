cat > 00_base/src/main.cpp << 'EOF'
/**
 * BOUZINED - 00_BASE
 * Affichage LVGL : 4 labels CH1-CH4 avec données simulées (sinusoïde)
 * Pas de batterie, pas de capteurs réels
 */

#include <Arduino.h>
#include <LilyGo_AMOLED.h>
#include <LV_Helper.h>

LilyGo_Class amoled;

// Labels LVGL
lv_obj_t *label_ch1;
lv_obj_t *label_ch2;
lv_obj_t *label_ch3;
lv_obj_t *label_ch4;

// Timer de mise à jour
unsigned long lastUpdate = 0;
const unsigned long UPDATE_INTERVAL = 500; // ms
float t = 0.0;

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== BOUZINED 00_BASE - DEMARRAGE ===");

    // Init AMOLED
    if (!amoled.begin()) {
        Serial.println("Erreur: begin() a echoue");
        while (1) delay(1000);
    }
    amoled.setBrightness(180);
    Serial.println("AMOLED OK");

    // Init LVGL
    beginLvglHelper(amoled);
    Serial.println("LVGL OK");

    // Fond noir
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

    // Titre
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_label_set_text(title, "BOUZINED v0.0");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);

    // CH1
    label_ch1 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch1, LV_ALIGN_LEFT_MID, 20, -60);
    lv_obj_set_style_text_color(label_ch1, lv_color_white(), 0);

    // CH2
    label_ch2 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch2, LV_ALIGN_LEFT_MID, 20, -20);
    lv_obj_set_style_text_color(label_ch2, lv_color_white(), 0);

    // CH3
    label_ch3 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch3, LV_ALIGN_LEFT_MID, 20, 20);
    lv_obj_set_style_text_color(label_ch3, lv_color_white(), 0);

    // CH4
    label_ch4 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch4, LV_ALIGN_LEFT_MID, 20, 60);
    lv_obj_set_style_text_color(label_ch4, lv_color_white(), 0);

    Serial.println("UI OK - Boucle demarree");
}

void loop() {
    lv_task_handler();

    unsigned long now = millis();
    if (now - lastUpdate >= UPDATE_INTERVAL) {
        lastUpdate = now;
        t += 0.1;

        // Données simulées : sinusoïdes décalées
        float ch1 = 1013.0 + 5.0 * sin(t);
        float ch2 = 1013.0 + 5.0 * sin(t + 1.0);
        float ch3 = 1013.0 + 5.0 * sin(t + 2.0);
        float ch4 = 1013.0 + 5.0 * sin(t + 3.0);

        lv_label_set_text_fmt(label_ch1, "CH1 : %.1f hPa", ch1);
        lv_label_set_text_fmt(label_ch2, "CH2 : %.1f hPa", ch2);
        lv_label_set_text_fmt(label_ch3, "CH3 : %.1f hPa", ch3);
        lv_label_set_text_fmt(label_ch4, "CH4 : %.1f hPa", ch4);

        Serial.printf("Update -> CH1:%.1f CH2:%.1f CH3:%.1f CH4:%.1f\n",
                      ch1, ch2, ch3, ch4);
    }
}
EOF