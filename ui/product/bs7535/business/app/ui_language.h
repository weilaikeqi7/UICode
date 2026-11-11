#ifndef BS7535_UI_LANGUAGE_H
#define BS7535_UI_LANGUAGE_H

#include "ui/core/language_manager.h"
#include <stddef.h>
#include <string.h>

static inline const char * bs7535_language_key(const char * source)
{
    static const struct { const char * source; const char * key; } map[] = {
    { "Yes",                 "yes" },
    { "No",                  "no" },
    { "Confirm",             "confirm" },
    { "Cancel",              "cancel" },
    { "Return",              "exit" },
    { "Information",         "information" },
    { "Warning",             "warning" },
    { "On",                  "on" },
    { "ON",                  "on" },
    { "Off",                 "off" },
    { "OFF",                 "off" },
    { "Save",                "save" },
    { "Mode",                "mode" },
    { "Status",              "status" },
    { "Type",                "type" },
    { "Color",               "color" },
    { "Threshold",           "threshold" },
    { "Duration",            "duration" },
    { "Distance",            "distance" },
    { "Altitude",            "altitude" },
    { "Adjustment",          "adjust" },
    { "Extend",              "extend" },
    { "PIP",                 "pip" },
    { "Image Mode",          "imageMode" },
    { "Brightness",          "luma" },
    { "Contrast",            "contrast" },
    { "Zoom",                "zoom" },
    { "Pseudocolor",         "pseudoColor" },
    { "White Hot",           "pseudoColor1" },
    { "Black Hot",           "pseudoColor2" },
    { "Iron Red",            "pseudoColor3" },
    { "Desert Yellow",       "pseudoColor4" },
    { "Green Hot",           "pseudoColor5" },
    { "Red Hot",             "pseudoColor6" },
    { "Sky",                 "pseudoColor7" },
    { "Contour",             "pseudoColor8" },
    { "Reticle",             "reticlePara" },
    { "Reticle Style",       "reticleStyle" },
    { "Reticle Color",       "reticleColor" },
    { "Reticle Rotation",    "reticleRotate" },
    { "LRF",                 "rangefinder" },
    { "Compass",             "compass" },
    { "Compass Calibration", "calibration" },
    { "Calibration",         "calibration" },
    { "Magnetic Declination","magneticDeclination" },
    { "Dead Pixel Repair",   "badPixelRemoval" },
    { "Playback",            "playBack" },
    { "Setting",             "setup" },
    { "Settings",            "setup" },
    { "Language",            "languageMenu" },
    { "Langauge",            "languageMenu" },
    { "Factory Reset",       "restoreFactorySetting" },
    { "System Info",         "version" },
    { "Format SD",           "formatDisk" },
    { "Formatting SD",       "formatDisk" },
    { "Date",                "dateTime" },
    { "Time",                "dateTime" },
    { "Wi-Fi",               "wifi" },
    { "WIFI",                "wifi" },
    { "GNSS",                "gnss" },
    { "Highlight", "highlight" },
    { "Sharpness", "sharpness" },
    { "Bluetooth", "bluetooth" },
    { "Tilt", "tilt" },
    { "Add Distance", "addDistance" },
    { "Ballistic", "ballistic" },
    { "Continuous Measure", "continuousMeasure" },
    { "Delete Distance", "deleteDistance" },
    { "Digtal Zoom", "digitalZoom" },
    { "Display switch", "displaySwitch" },
    { "Freeze", "freeze" },
    { "Microphone", "microphone" },
    { "Modify Distance", "modifyDistance" },
    { "Profile", "profile" },
    { "RAV Recording", "ravRecording" },
    { "Reticle Reset", "reticleReset" },
    { "Rotary switch", "rotarySwitch" },
    { "Set Primacy Distance", "primaryDistance" },
    { "Single Measure", "singleMeasure" },
    { "Standby Timer", "standbyTimer" },
    { "Status Bar", "statusBar" },
    { "Switch", "switch" },
    { "Unit", "unit" },
    { "Zero Clear/Reset", "zeroClearReset" },
    { "Zero Modify(X)", "zeroModifyX" },
    { "Zero Modify(Y)", "zeroModifyY" },
    { "Zeroing profile", "zeroingProfile" },
    { "Clear or Reset zero?", "zeroClearQuestion" },
    { "Clear", "clear" },
    { "Reset", "reset" },
    { "Confirm saving the result?", "saveCalibrationQuestion" },
    { "Are you sure you want to restore\nfactory settings ?", "factoryResetQuestion" },
    { "Save all the modifications related \nto the dividing lines ?", "saveReticleQuestion" },
    { "It has been detected that there \nare modification prompts to ask\nthe user whether to save ?", "saveChangesQuestion" },
    { "Is the device powered off?", "powerOffQuestion" },
    { "When performing Hot Pixel Repair, \nplease close objective lens cap", "pixelRepairInstruction" },
    { "Confirm formatting the SD card?", "formatQuestion" },
    { "Device name", "deviceName" },
    { "Password", "password" },
    { "Video URL", "videoUrl" },
    { "Version", "appVersion" },
    { "Outline", "pseudoColor8" },
    { "Declination", "magneticDeclination" },
    { "Start", "start" },
    { "Stop", "stop" },
    { "OK", "confirm" },
    { "Ok", "confirm" },
    { "Rotate 360° around the three \naxes(X, Y, Z) for three times each.", "tipCalibrationOperate4" },
    { "Name", "File Name" },
    { "Size", "File Size" },
    };
    if(source == NULL) return NULL;
    for(size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
        if(strcmp(source, map[i].source) == 0) return map[i].key;
    }
    return source;
}

static inline int bs7535_language_is_english(void)
{
    const char * name = LanguageManager_PackName(LanguageManager_Current());
    return name != NULL && strcmp(name, "English") == 0;
}

static inline const char * bs7535_translate_ui(const char * source)
{
    if(source == NULL) return NULL;
    return LanguageManager_TextOr(bs7535_language_key(source), source);
}

static inline const char * bs7535_translate_literal(const char * source)
{
    if(bs7535_language_is_english()) return source;
    return bs7535_translate_ui(source);
}

static inline const char * bs7535_minutes_format(void)
{
    return LanguageManager_TextOr("standbyMinutesFormat", "%d minutes");
}

#endif
