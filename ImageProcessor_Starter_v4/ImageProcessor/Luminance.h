#pragma once

#include <cstdint>

namespace ip {

inline std::uint8_t luminance(const std::uint8_t* bgr) noexcept {
    // BT.601 가중치를 적용하고 가장 가까운 정수로 반올림한다.
    return static_cast<std::uint8_t>(
        (114 * bgr[0] + 587 * bgr[1] + 299 * bgr[2] + 500) / 1000);
}

} // namespace ip
