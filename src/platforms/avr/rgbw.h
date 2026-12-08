#pragma once

// IWYU pragma: private

#include "pixel_controller.h"
#include "fl/stl/vector.h"

namespace fl {
namespace detail {

/// Prepare four-channel pixels before entering AVR's cycle-counted transmitter.
template <EOrder ORDER>
bool encodeRgbwForAvr(PixelController<ORDER> pixels, const Rgbw& rgbw,
                      fl::vector<u8>& frame) FL_NO_EXCEPT {
    frame.clear();
    if (pixels.size() <= 0) {
        return true;
    }
    // AVR size_t is 16 bits. Reserve a readable lookahead pixel as the
    // assembly pipeline loads the next pixel while emitting the last one.
    if (static_cast<u32>(pixels.size()) > (65535UL - 4) / 4) {
        return false;
    }
    const fl::size size = static_cast<fl::size>(pixels.size()) * 4 + 4;
    frame.reserve(size);
    if (frame.capacity() < size) {
        return false;
    }
    frame.resize(size);
    fl::size offset = 0;
    while (pixels.has(1)) {
        u8 wire[4];
        pixels.stepDithering();
        pixels.loadAndScaleRGBW(rgbw, &wire[0], &wire[1], &wire[2], &wire[3]);
        // The transmitter retains its compile-time RGB permutation. Undo it
        // in storage so even W0/W1/W2 placements emerge in exact wire order.
        frame[offset + RGB_BYTE0(ORDER)] = wire[0];
        frame[offset + RGB_BYTE1(ORDER)] = wire[1];
        frame[offset + RGB_BYTE2(ORDER)] = wire[2];
        frame[offset + 3] = wire[3];
        offset += 4;
        pixels.advanceData();
    }
    return true;
}

} // namespace detail
} // namespace fl
