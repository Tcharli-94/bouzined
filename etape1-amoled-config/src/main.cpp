// -*- coding: utf-8 -*-
#include <Arduino.h>
#include "LilyGo_AMOLED.h"
#include "LV_Helper.h"
#include <lvgl.h>
#include <XPowersLib.h>

// Adresses I2C
#define PCA9546_ADDR 0x70    // Multiplexeur
#define MPRLS_ADDR 0x18      // Capteur pression

LilyGo_Class amoled;
XPowersAXP2101 power;

static lv_obj_t *labelTitle;
static lv_obj_t *labelStatus;
static lv_obj_t *labelCh1;
static lv_obj_t *labelCh2;
static lv_obj_t *labelCh3;
static lv_obj_t *labelCh4;
static lv_obj_t *labelBattery;

static uint32_t lastUpdate = 0;
static uint32_t lastBatteryUpdate = 0;
static float phase = 0.0f;

void updateBatteryDisplay()
{
    if (millis() - lastBatteryUpdate < 2000) {
        return; // Mise à jour batterie tous les 2s
    }
    lastBatteryUpdate = millis();

    float voltage = amoled.getBattVoltage() / 1000.0f;
    // Calculer le pourcentage depuis la tension (3.0V = 0%, 4.2V = 100%)
    int percentage = (int)((voltage - 3.0f) / (4.2f - 3.0f) * 100.0f);
    if (percentage < 0) percentage = 0;
    if (percentage > 100) percentage = 100;
    bool isCharging = amoled.isCharging();

    // Créer la barre de progression visuelle
    String barreProgression = "";
    int barreLength = percentage / 10; // 0-10 caractères
    
    for (int i = 0; i < 10; i++) {
        if (i < barreLength) {
            barreProgression += "█";
        } else {
            barreProgression += "░";
        }
    }

    // Construire le texte
    String batteryText = "Batt: ";
    batteryText += percentage;
    batteryText += "% ";
    batteryText += barreProgression;
    batteryText += " ";
    batteryText += voltage;
    batteryText += "V";

    if (isCharging) {
        batteryText += " ⚡";
    }

    // Changer la couleur selon le niveau
    lv_color_t textColor;
    if (isCharging) {
        textColor = lv_color_make(0, 255, 0);  // Vert si charge
    } else if (percentage > 50) {
        textColor = lv_color_white();           // Blanc si > 50%
    } else if (percentage > 25) {
        textColor = lv_color_make(255, 200, 0); // Orange si 25-50%
    } else {
        textColor = lv_color_make(255, 0, 0);   // Rouge si < 25%
    }

    lv_obj_set_style_text_color(labelBattery, textColor, 0);
    lv_label_set_text(labelBattery, batteryText.c_str());
}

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

// === FONCTION MUX ===
void initMultiplexer()
{
    Serial.println("[MUX] Initialisation PCA9546...");
    
    // Tenter de sélectionner le canal 0
    Wire.beginTransmission(PCA9546_ADDR);
    Wire.write(0x01);  // Sélectionner canal 0 (bit 0)
    int result = Wire.endTransmission();
    
    if (result == 0) {
        Serial.println("✓ MUX canal 0 sélectionné");
    } else {
        Serial.println("✗ Erreur MUX - code: " + String(result));
    }
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    // === INITIALISER AMOLED ===
    bool ok = amoled.begin();
    if (!ok) {
        Serial.println("Erreur: begin() a echoue");
        while (1) {
            delay(1000);
        }
    }

    amoled.setBrightness(200); // Augmente la luminosité pour AMOLED
    beginLvglHelper(amoled);

    // === INITIALISER BATTERIE (AXP2101) ===
    Wire.begin(21, 20);
    delay(100);

    // Lire la tension initiale
    float voltage = amoled.getBattVoltage() / 1000.0f;
    int percent = amoled.getBatteryPercent();

    Serial.print("✓ Batterie AXP2101 initialisée - Tension: ");
    Serial.print(voltage);
    Serial.print("V - Niveau: ");
    Serial.print(percent);
    Serial.println("%");

    // === CRÉER INTERFACE LVGL ===
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
    lv_obj_set_style_bg_opa(lv_scr_act(), LV_OPA_COVER, 0);

    labelTitle = lv_label_create(lv_scr_act());
    lv_label_set_text(labelTitle, "BOUZINED");
    lv_obj_set_style_text_color(labelTitle, lv_color_white(), 0);
    lv_obj_set_style_text_font(labelTitle, &lv_font_montserrat_28, 0);
    lv_obj_align(labelTitle, LV_ALIGN_TOP_MID, 0, 10);

    labelStatus = lv_label_create(lv_scr_act());
    lv_label_set_text(labelStatus, "Etat : INIT");
    lv_obj_set_style_text_color(labelStatus, lv_color_white(), 0);
    lv_obj_set_style_text_font(labelStatus, &lv_font_montserrat_16, 0);
    lv_obj_align(labelStatus, LV_ALIGN_TOP_MID, 0, 45);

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

    lv_obj_align(labelCh1, LV_ALIGN_LEFT_MID, 15, -50);
    lv_obj_align(labelCh2, LV_ALIGN_LEFT_MID, 15, -20);
    lv_obj_align(labelCh3, LV_ALIGN_LEFT_MID, 15, 10);
    lv_obj_align(labelCh4, LV_ALIGN_LEFT_MID, 15, 40);

    labelBattery = lv_label_create(lv_scr_act());
    lv_label_set_text(labelBattery, "Batterie: 100%");
    lv_obj_set_style_text_color(labelBattery, lv_color_white(), 0);
    lv_obj_set_style_text_font(labelBattery, &lv_font_montserrat_12, 0);
    lv_obj_align(labelBattery, LV_ALIGN_BOTTOM_MID, 0, -10);

    initMultiplexer();
    
    Serial.println("=== BOUZINED ETAPE 1 - DEMARRAGE ===");
    Serial.println("✓ Écran AMOLED initialisé");
    Serial.println("✓ LVGL Helper démarré");
    Serial.println("✓ Interface LVGL créée");
    Serial.println("✓ Batterie initialisée");
    Serial.println("=== BOUZINED PRÊT ===");

    updateValues();
    updateBatteryDisplay();
}

void loop()
{
    lv_timer_handler();

    if (millis() - lastUpdate > 500) {
        lastUpdate = millis();
        updateValues();
    }

    updateBatteryDisplay();

    delay(5);
}