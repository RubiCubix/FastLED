#include "FastLED.h"
#include "platforms/avr/rgbw.h"
#include "test.h"

FL_TEST_FILE(FL_FILEPATH) {
using namespace fl;
namespace {

template <EOrder ORDER>
void checkFrame(EOrderW whiteOrder) {
    CRGB leds[] = {CRGB(100, 150, 200), CRGB(255, 255, 255),
                   CRGB(255, 0, 0)};
    ColorAdjustment adj = ColorAdjustment::noAdjustment();
    adj.premixed = CRGB(255, 128, 64);
    PixelController<ORDER> pixels(leds, 3, adj, DISABLE_DITHER);
    const Rgbw rgbw(6000, RGBW_MODE::kRGBWExactColors, whiteOrder);
    fl::vector<u8> frame;
    FL_REQUIRE(fl::detail::encodeRgbwForAvr(pixels, rgbw, frame));
    FL_REQUIRE_EQ(frame.size(), 16u);
    // At full scale white extraction removes the common RGB component.
    // Compare against the actual public conversion and wire ordering.
    PixelController<ORDER> reference(leds, 3, adj, DISABLE_DITHER);
    for (int i = 0; i < 3; ++i) {
        u8 wire[4];
        reference.loadAndScaleRGBW(rgbw, &wire[0], &wire[1], &wire[2], &wire[3]);
        FL_CHECK_EQ(frame[i * 4 + RGB_BYTE0(ORDER)], wire[0]);
        FL_CHECK_EQ(frame[i * 4 + RGB_BYTE1(ORDER)], wire[1]);
        FL_CHECK_EQ(frame[i * 4 + RGB_BYTE2(ORDER)], wire[2]);
        FL_CHECK_EQ(frame[i * 4 + 3], wire[3]);
        reference.advanceData();
    }
    for (int i = 12; i < 16; ++i) {
        FL_CHECK_EQ(frame[i], 0);
    }
}

} // namespace

FL_TEST_CASE("AVR RGBW frame preserves wire order and white placement") {
    for (EOrderW w : {W0, W1, W2, W3}) {
        checkFrame<RGB>(w);
        checkFrame<RBG>(w);
        checkFrame<GRB>(w);
        checkFrame<GBR>(w);
        checkFrame<BRG>(w);
        checkFrame<BGR>(w);
    }
}

FL_TEST_CASE("AVR RGBW frame extracts white and handles repeated pixels") {
    const CRGB white(255, 255, 255);
    PixelController<RGB> pixels(white, 2, ColorAdjustment::noAdjustment(), DISABLE_DITHER);
    fl::vector<u8> frame;
    FL_REQUIRE(fl::detail::encodeRgbwForAvr(pixels, RgbwDefault::value(), frame));
    FL_REQUIRE_EQ(frame.size(), 12u);
    for (int i = 0; i < 2; ++i) {
        FL_CHECK_EQ(frame[i * 4], 0);
        FL_CHECK_EQ(frame[i * 4 + 1], 0);
        FL_CHECK_EQ(frame[i * 4 + 2], 0);
        FL_CHECK_EQ(frame[i * 4 + 3], 255);
    }
}

FL_TEST_CASE("AVR RGBW empty frame needs no allocation") {
    PixelController<RGB> pixels(static_cast<const CRGB*>(nullptr), 0,
                                 ColorAdjustment::noAdjustment(), DISABLE_DITHER);
    fl::vector<u8> frame;
    FL_REQUIRE(fl::detail::encodeRgbwForAvr(pixels, RgbwDefault::value(), frame));
    FL_CHECK(frame.empty());
}

FL_TEST_CASE("AVR RGBW frame rejects sizes that overflow AVR size_t") {
    const CRGB white(255, 255, 255);
    PixelController<RGB> pixels(white, 16383, ColorAdjustment::noAdjustment(), DISABLE_DITHER);
    fl::vector<u8> frame;
    FL_CHECK_FALSE(fl::detail::encodeRgbwForAvr(pixels, RgbwDefault::value(), frame));
    FL_CHECK(frame.empty());
}
} // FL_TEST_FILE
