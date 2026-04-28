/**
 * BOUZINED - 04_MUX_PCA9546
 * Init multiplexeur PCA9546 a l'adresse 0x70
 * Test selection canaux 0, 1, 2, 3 au demarrage
 * Rien ne change a l'ecran - validation via Serial Monitor uniquement
 */

#include <Arduino.h>
#include <LilyGo_AMOLED.h>
#include <LV_Helper.h>
#include <Wire.h>

LilyGo_Class amoled;

lv_obj_t *label_ch1;
lv_obj_t *label_ch2;
lv_obj_t *label_ch3;
lv_obj_t *label_ch4;
lv_obj_t *label_batt;
lv_obj_t *bar_batt;

unsigned long lastUpdate = 0;
unsigned long lastBattUpdate = 0;
const unsigned long UPDATE_INTERVAL = 500;
const unsigned long BATT_INTERVAL = 5000;
float t = 0.0;

#define MUX_ADDR 0x70

// Selectionne un canal du PCA9546 (0-3), ou desactive tout (canal = 4)
bool selectMuxChannel(uint8_t channel) {
    Wire.beginTransmission(MUX_ADDR);
    if (channel < 4) {
        Wire.write(1 << channel); // Active le canal demande
    } else {
        Wire.write(0x00);         // Desactive tous les canaux
    }
    uint8_t error = Wire.endTransmission();
    if (error != 0) {
        Serial.printf("Erreur MUX canal %d - code: %d\n", channel, error);
        return false;
    }
    return true;
}

void testMux() {
    Serial.println("--- Test PCA9546 ---");

    // Verifie presence MUX sur le bus I2C
    Wire.beginTransmission(MUX_ADDR);
    uint8_t error = Wire.endTransmission();
    if (error != 0) {
        Serial.printf("ERREUR : PCA9546 non detecte a 0x%02X (code: %d)\n", MUX_ADDR, error);
        Serial.println("Verifier : VCC 3.3V, GND, SDA pin 21, SCL pin 20, port Qwiic DROIT");
        return;
    }
    Serial.printf("PCA9546 detecte a 0x%02X OK\n", MUX_ADDR);

    // Test selection de chaque canal
    for (uint8_t i = 0; i < 4; i++) {
        if (selectMuxChannel(i)) {
            Serial.printf("Canal %d selectionne OK\n", i);
            delay(10);
        }
    }

    // Desactive tous les canaux
    selectMuxChannel(4);
    Serial.println("Tous les canaux desactives");
    Serial.println("--- MUX PCA9546 OK ---");
}

void updateBattery() {
    uint16_t voltage_mv = amoled.getBattVoltage();
    bool vbus = amoled.isVbusIn();

    int percent = 0;
    if (voltage_mv >= 4200) {
        percent = 100;
    } else if (voltage_mv <= 3000) {
        percent = 0;
    } else {
        percent = (int)((voltage_mv - 3000) * 100 / (4200 - 3000));
    }

    lv_color_t color;
    if (percent > 50) {
        color = lv_color_white();
    } else if (percent > 20) {
        color = lv_color_make(255, 165, 0);
    } else {
        color = lv_color_make(255, 0, 0);
    }

    lv_bar_set_value(bar_batt, percent, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar_batt, color, LV_PART_INDICATOR);

    if (vbus) {
        lv_label_set_text_fmt(label_batt, "%d%% %s", percent, LV_SYMBOL_CHARGE);
    } else {
        lv_label_set_text_fmt(label_batt, "%d%%", percent);
    }
    lv_obj_set_style_text_color(label_batt, color, 0);
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== BOUZINED 04_MUX_PCA9546 - DEMARRAGE ===");

    if (!amoled.begin()) {
        Serial.println("Erreur: begin() a echoue");
        while (1) delay(1000);
    }
    amoled.setBrightness(200);
    amoled.enableBattDetection();
    amoled.enableVbusVoltageMeasure();
    amoled.enableBattVoltageMeasure();
    amoled.enableCharge();
    Serial.println("AMOLED OK");

    // Init I2C
    Wire.begin(21, 20);
    Serial.println("I2C OK - SDA:21 SCL:20");

    // Test MUX
    testMux();

    beginLvglHelper(amoled);
    Serial.println("LVGL OK");

    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

    // Titre
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_label_set_text(title, "BOUZINED v0.4");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);

    // Barre batterie
    bar_batt = lv_bar_create(lv_scr_act());
    lv_obj_set_size(bar_batt, 60, 12);
    lv_obj_align(bar_batt, LV_ALIGN_TOP_RIGHT, -10, 14);
    lv_bar_set_range(bar_batt, 0, 100);
    lv_bar_set_value(bar_batt, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar_batt, lv_color_white(), LV_PART_INDICATOR);

    label_batt = lv_label_create(lv_scr_act());
    lv_label_set_text(label_batt, "--%");
    lv_obj_align(label_batt, LV_ALIGN_TOP_RIGHT, -80, 10);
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

    updateBattery();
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
    }

    if (now - lastBattUpdate >= BATT_INTERVAL) {
        lastBattUpdate = now;
        updateBattery();
    }
}
