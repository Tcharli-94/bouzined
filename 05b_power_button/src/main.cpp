/**
 * BOUZINED - 05b_POWER_BUTTON
 * CORRECTION : ajout amoled.enableCharge() dans setup()
 *              Serial affiche etat charge via BQ25896
 * Appui long BOOT (2s) -> deep sleep | RST -> reveil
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

#define MUX_ADDR      0x70
#define BOOT_PIN      0
#define LONG_PRESS_MS 2000

unsigned long bootPressStart = 0;
bool bootPressed = false;

bool selectMuxChannel(uint8_t channel) {
    Wire.beginTransmission(MUX_ADDR);
    if (channel < 4) Wire.write(1 << channel);
    else Wire.write(0x00);
    return (Wire.endTransmission() == 0);
}

void updateBattery() {
    uint16_t voltage_mv = amoled.getBattVoltage();
    bool vbus = amoled.isVbusIn();
    bool charging = amoled.isCharging();

    int percent = 0;
    if (voltage_mv >= 4200) percent = 100;
    else if (voltage_mv <= 3000) percent = 0;
    else percent = (int)((voltage_mv - 3000) * 100 / (4200 - 3000));

    lv_color_t color;
    if (percent > 50) color = lv_color_white();
    else if (percent > 20) color = lv_color_make(255, 165, 0);
    else color = lv_color_make(255, 0, 0);

    lv_bar_set_value(bar_batt, percent, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar_batt, color, LV_PART_INDICATOR);

    if (vbus) lv_label_set_text_fmt(label_batt, "%d%% %s", percent, LV_SYMBOL_CHARGE);
    else lv_label_set_text_fmt(label_batt, "%d%%", percent);
    lv_obj_set_style_text_color(label_batt, color, 0);

    Serial.printf("Batterie : %d mV -> %d%% | USB : %s | Charge : %s | ChargeON : %s\n",
                  voltage_mv, percent,
                  vbus ? "OUI" : "NON",
                  charging ? "OUI" : "NON",
                  amoled.isCharging() ? "OUI" : "NON");
}

void goToSleep() {
    Serial.println("Deep sleep dans 1.5s... (appuie sur RST pour rallumer)");
    lv_obj_t *msg = lv_label_create(lv_scr_act());
    lv_label_set_text(msg, "Extinction...");
    lv_obj_align(msg, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_text_color(msg, lv_color_make(255, 100, 100), 0);
    lv_obj_set_style_text_font(msg, &lv_font_montserrat_16, 0);
    lv_task_handler();
    delay(1500);
    amoled.setBrightness(0);
    esp_deep_sleep_start();
}

void checkBootButton() {
    bool currentState = (digitalRead(BOOT_PIN) == LOW);
    if (currentState && !bootPressed) {
        bootPressed = true;
        bootPressStart = millis();
    } else if (!currentState && bootPressed) {
        bootPressed = false;
    } else if (currentState && bootPressed) {
        if (millis() - bootPressStart >= LONG_PRESS_MS) {
            goToSleep();
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== BOUZINED 05b_POWER_BUTTON - DEMARRAGE ===");
    Serial.println("Appui long BOOT (2s) = deep sleep | RST = reveil");

    pinMode(BOOT_PIN, INPUT_PULLUP);

    if (!amoled.begin()) {
        Serial.println("Erreur: begin() a echoue");
        while (1) delay(1000);
    }
    amoled.setBrightness(200);

    // Activation correcte du PMU
    amoled.enableBattDetection();
    amoled.enableVbusVoltageMeasure();
    amoled.enableBattVoltageMeasure();

    // Activation explicite du chargeur BQ25896
    amoled.enableCharge();
    Serial.printf("Charge activee : %s\n", amoled.isCharging() ? "OUI" : "NON");
    Serial.println("AMOLED + PMU + Charge OK");

    Wire.begin(21, 20);
    selectMuxChannel(4);
    Serial.println("I2C + MUX OK");

    beginLvglHelper(amoled);
    Serial.println("LVGL OK");

    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_label_set_text(title, "BOUZINED v0.5b");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);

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

    label_ch1 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch1, LV_ALIGN_LEFT_MID, 20, -60);
    lv_obj_set_style_text_color(label_ch1, lv_color_white(), 0);
    lv_obj_set_style_text_font(label_ch1, &lv_font_montserrat_16, 0);

    label_ch2 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch2, LV_ALIGN_LEFT_MID, 20, -20);
    lv_obj_set_style_text_color(label_ch2, lv_color_white(), 0);
    lv_obj_set_style_text_font(label_ch2, &lv_font_montserrat_16, 0);

    label_ch3 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch3, LV_ALIGN_LEFT_MID, 20, 20);
    lv_obj_set_style_text_color(label_ch3, lv_color_white(), 0);
    lv_obj_set_style_text_font(label_ch3, &lv_font_montserrat_16, 0);

    label_ch4 = lv_label_create(lv_scr_act());
    lv_obj_align(label_ch4, LV_ALIGN_LEFT_MID, 20, 60);
    lv_obj_set_style_text_color(label_ch4, lv_color_white(), 0);
    lv_obj_set_style_text_font(label_ch4, &lv_font_montserrat_16, 0);

    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_label_set_text(hint, "BOOT 2s = eteindre");
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_text_color(hint, lv_color_make(128, 128, 128), 0);
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_16, 0);

    updateBattery();
    Serial.println("UI OK - Boucle demarree");
}

void loop() {
    lv_task_handler();
    checkBootButton();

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
