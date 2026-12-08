#pragma once

#include <Arduino.h>
#include <FastLED.h>

// Select with FASTLED_AUTORESEARCH_RGBW=1. Uses the platform's default
// clockless pin, 0/1/2/10/64 LEDs, all white placements, and RGBW toggling.
// Runtime-only smoke test. Serial success does not establish wire timing or
// strip behavior; those require an independent capture or a connected strip.
#ifndef FL_PIN_CLOCKLESS_1
#define FL_PIN_CLOCKLESS_1 3
#endif

namespace {

CRGB gRgbwSmokeLeds[64];
bool gRgbwSmokePassed = false;
unsigned long gRgbwSmokeFrames = 0;

CLEDController& rgbwSmokeController() {
    static CLEDController& controller =
        FastLED.addLeds<SK6812, FL_PIN_CLOCKLESS_1, GRB>(gRgbwSmokeLeds, 64);
    return controller;
}

bool rgbwSmokeConversion(EOrderW placement) {
    const CRGB sample(90, 160, 230);
    PixelController<GRB> pixel(sample, 1, ColorAdjustment::noAdjustment(), DISABLE_DITHER);
    const Rgbw rgbw(6000, fl::RGBW_MODE::kRGBWExactColors, placement);
    uint8_t actual[4];
    pixel.loadAndScaleRGBW(rgbw, &actual[0], &actual[1], &actual[2], &actual[3]);
    const uint8_t expected[4][4] = {
        {90, 70, 0, 140}, {70, 90, 0, 140},
        {70, 0, 90, 140}, {70, 0, 140, 90}
    };
    const int slot = static_cast<int>(placement);
    for (int i = 0; i < 4; ++i) {
        if (actual[i] != expected[slot][i]) {
            return false;
        }
    }
    return true;
}

bool rgbwSmokeFrames() {
    CLEDController& controller = rgbwSmokeController();
    const int lengths[] = {0, 1, 2, 10, 64};
    const EOrderW placements[] = {W0, W1, W2, W3};
    for (EOrderW placement : placements) {
        if (!rgbwSmokeConversion(placement)) {
            return false;
        }
        controller.setRgbw(Rgbw(6000, fl::RGBW_MODE::kRGBWExactColors, placement));
        for (int length : lengths) {
            controller.setLeds(fl::span<CRGB>(gRgbwSmokeLeds, length));
            FastLED.show();
            ++gRgbwSmokeFrames;
        }
    }
    controller.setLeds(gRgbwSmokeLeds);
    controller.setRgbw(RgbwInvalid::value());
    if (controller.getRgbw().active()) {
        return false;
    }
    FastLED.show();
    controller.setRgbw();
    if (!controller.getRgbw().active()) {
        return false;
    }
    FastLED.show();
    gRgbwSmokeFrames += 2;
    return true;
}

} // namespace

void autoResearchRgbwSetup() {
    Serial.begin(115200);
    Serial.println("RGBW_RUNTIME_START");
    Serial.flush();
    FastLED.setBrightness(32);
    FastLED.setDither(DISABLE_DITHER);
    for (int i = 0; i < 64; ++i) {
        gRgbwSmokeLeds[i] = (i % 3 == 0) ? CRGB::White :
                           (i % 3 == 1) ? CRGB(90, 160, 230) : CRGB::Black;
    }
    rgbwSmokeController().setRgbw();
    gRgbwSmokePassed = rgbwSmokeFrames();
    Serial.println(gRgbwSmokePassed ? "RGBW_RUNTIME_PASS" : "RGBW_RUNTIME_FAIL");
}

void autoResearchRgbwLoop() {
    if (gRgbwSmokePassed) {
        Serial.flush();
        gRgbwSmokePassed = rgbwSmokeFrames();
        Serial.print(gRgbwSmokePassed ? "RGBW_SOAK_PASS frames=" : "RGBW_SOAK_FAIL frames=");
        Serial.println(gRgbwSmokeFrames);
    }
    delay(1000);
}
