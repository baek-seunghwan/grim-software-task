#pragma once

#include "FilterBase.h"

#include <array>
#include <cstdint>
#include <iosfwd>

namespace ip {

class ToneFilter final : public FilterBase {
public:
    ToneFilter(int brightness, double contrast);
    void apply(ImageBuffer& image) const override;

private:
    std::array<std::uint8_t, 256> m_channelValues{};
};

class ThresholdFilter final : public FilterBase {
public:
    explicit ThresholdFilter(int threshold = 128);
    void apply(ImageBuffer& image) const override;

private:
    int m_threshold;
};

enum class ConvolutionKind { Blur, Sharpen };

class ConvolutionFilter final : public FilterBase {
public:
    explicit ConvolutionFilter(ConvolutionKind kind);
    void apply(ImageBuffer& image) const override;

private:
    ConvolutionKind m_kind;
};

class HistogramFilter final : public FilterBase {
public:
    explicit HistogramFilter(std::ostream& output);
    void apply(ImageBuffer& image) const override;

private:
    std::ostream& m_output;
};

class CropFilter final : public FilterBase {
public:
    CropFilter(int x, int y, int width, int height);
    void apply(ImageBuffer& image) const override;

private:
    int m_x;
    int m_y;
    int m_width;
    int m_height;
};

class ResizeFilter final : public FilterBase {
public:
    ResizeFilter(int width, int height);
    void apply(ImageBuffer& image) const override;

private:
    int m_width;
    int m_height;
};

enum class FlipDirection { Horizontal, Vertical };

class FlipFilter final : public FilterBase {
public:
    explicit FlipFilter(FlipDirection direction);
    void apply(ImageBuffer& image) const override;

private:
    FlipDirection m_direction;
};

} // namespace ip
