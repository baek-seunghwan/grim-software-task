#include "Filters.h"
#include "Exceptions.h"
#include "ImageBuffer.h"
#include "Luminance.h"

#include <algorithm>
#include <cmath>
#include <ostream>
#include <utility>

namespace ip {

ToneFilter::ToneFilter(int brightness, double contrast) {
    if (brightness < -255 || brightness > 255) {
        throw FilterError("Brightness must be between -255 and 255");
    }
    if (!std::isfinite(contrast) || contrast < 0.0) {
        throw FilterError("Contrast must be a finite, non-negative number");
    }

    constexpr double midpoint = 128.0;
    for (std::size_t value = 0; value < m_channelValues.size(); ++value) {
        const double adjusted = (static_cast<double>(value) - midpoint) * contrast
            + midpoint + brightness;
        m_channelValues[value] = static_cast<std::uint8_t>(
            std::round(std::clamp(adjusted, 0.0, 255.0)));
    }
}

void ToneFilter::apply(ImageBuffer& image) const {
    auto* pixels = image.data();
    for (std::size_t offset = 0; offset < image.dataSize(); ++offset) {
        pixels[offset] = m_channelValues[pixels[offset]];
    }
}

ThresholdFilter::ThresholdFilter(int threshold) : m_threshold(threshold) {
    if (threshold < 0 || threshold > 255) {
        throw FilterError("Threshold must be between 0 and 255");
    }
}

void ThresholdFilter::apply(ImageBuffer& image) const {
    auto* pixels = image.data();
    for (std::size_t offset = 0; offset < image.dataSize(); offset += ImageBuffer::CHANNELS) {
        auto* pixel = pixels + offset;
        const std::uint8_t value = luminance(pixel) >= m_threshold ? 255 : 0;
        std::fill_n(pixel, ImageBuffer::CHANNELS, value);
    }
}

ConvolutionFilter::ConvolutionFilter(ConvolutionKind kind) : m_kind(kind) {}

void ConvolutionFilter::apply(ImageBuffer& image) const {
    constexpr int channels = ImageBuffer::CHANNELS;
    constexpr std::array<int, 9> blur{1, 1, 1, 1, 1, 1, 1, 1, 1};
    constexpr std::array<int, 9> sharpen{0, -1, 0, -1, 5, -1, 0, -1, 0};
    const auto& kernel = m_kind == ConvolutionKind::Blur ? blur : sharpen;
    const int divisor = m_kind == ConvolutionKind::Blur ? 9 : 1;
    const int width = image.width();
    const int height = image.height();

    // 이웃 픽셀을 읽는 동안 원본을 유지하며, 경계에서는 가장 가까운 픽셀을 사용한다.
    ImageBuffer filtered(width, height);
    for (int y = 0; y < height; ++y) {
        const std::array<const std::uint8_t*, 3> rows{
            image.rowPtr(std::max(y - 1, 0)),
            image.rowPtr(y),
            image.rowPtr(std::min(y + 1, height - 1)),
        };
        auto* outputRow = filtered.rowPtr(y);
        for (int x = 0; x < width; ++x) {
            const std::array<int, 3> offsets{
                std::max(x - 1, 0) * channels,
                x * channels,
                std::min(x + 1, width - 1) * channels,
            };
            for (int channel = 0; channel < channels; ++channel) {
                int sum = 0;
                for (std::size_t row = 0; row < rows.size(); ++row) {
                    for (std::size_t column = 0; column < offsets.size(); ++column) {
                        sum += kernel[row * offsets.size() + column]
                            * rows[row][offsets[column] + channel];
                    }
                }
                outputRow[x * channels + channel] = static_cast<std::uint8_t>(
                    std::clamp((sum + divisor / 2) / divisor, 0, 255));
            }
        }
    }
    image = std::move(filtered);
}

HistogramFilter::HistogramFilter(std::ostream& output) : m_output(output) {}

void HistogramFilter::apply(ImageBuffer& image) const {
    std::array<std::size_t, 256> counts{};
    const auto* pixels = image.data();
    for (std::size_t offset = 0; offset < image.dataSize(); offset += ImageBuffer::CHANNELS) {
        ++counts[luminance(pixels + offset)];
    }

    m_output << "Luminance histogram (" << image.dataSize() / ImageBuffer::CHANNELS
             << " pixels)\nIntensity\tCount\n";
    for (std::size_t intensity = 0; intensity < counts.size(); ++intensity) {
        m_output << intensity << '\t' << counts[intensity] << '\n';
    }
}

CropFilter::CropFilter(int x, int y, int width, int height)
    : m_x(x), m_y(y), m_width(width), m_height(height)
{
    if (x < 0 || y < 0 || width <= 0 || height <= 0) {
        throw FilterError("Crop requires non-negative coordinates and positive dimensions");
    }
}

void CropFilter::apply(ImageBuffer& image) const {
    if (m_width > image.width() - m_x || m_height > image.height() - m_y) {
        throw FilterError("Crop rectangle lies outside the image");
    }

    ImageBuffer cropped(m_width, m_height);
    for (int y = 0; y < m_height; ++y) {
        const auto* source = image.rowPtr(m_y + y) + m_x * ImageBuffer::CHANNELS;
        std::copy_n(source, cropped.rowStride(), cropped.rowPtr(y));
    }
    image = std::move(cropped);
}

ResizeFilter::ResizeFilter(int width, int height) : m_width(width), m_height(height) {
    if (width <= 0 || height <= 0) {
        throw FilterError("Resize requires positive dimensions");
    }
}

void ResizeFilter::apply(ImageBuffer& image) const {
    constexpr int channels = ImageBuffer::CHANNELS;
    ImageBuffer resized;
    try {
        resized = ImageBuffer(m_width, m_height);
    }
    catch (const std::invalid_argument& error) {
        throw FilterError(error.what());
    }

    for (int y = 0; y < m_height; ++y) {
        const int sourceY = static_cast<int>(static_cast<std::int64_t>(y) * image.height() / m_height);
        const auto* sourceRow = image.rowPtr(sourceY);
        auto* outputRow = resized.rowPtr(y);
        for (int x = 0; x < m_width; ++x) {
            const int sourceX = static_cast<int>(static_cast<std::int64_t>(x) * image.width() / m_width);
            std::copy_n(sourceRow + sourceX * channels, channels, outputRow + x * channels);
        }
    }
    image = std::move(resized);
}

FlipFilter::FlipFilter(FlipDirection direction) : m_direction(direction) {}

void FlipFilter::apply(ImageBuffer& image) const {
    if (m_direction == FlipDirection::Vertical) {
        for (int y = 0; y < image.height() / 2; ++y) {
            auto* top = image.rowPtr(y);
            auto* bottom = image.rowPtr(image.height() - 1 - y);
            std::swap_ranges(top, top + image.rowStride(), bottom);
        }
        return;
    }

    constexpr int channels = ImageBuffer::CHANNELS;
    for (int y = 0; y < image.height(); ++y) {
        auto* row = image.rowPtr(y);
        for (int x = 0; x < image.width() / 2; ++x) {
            auto* left = row + x * channels;
            auto* right = row + (image.width() - 1 - x) * channels;
            std::swap_ranges(left, left + channels, right);
        }
    }
}

} // namespace ip
