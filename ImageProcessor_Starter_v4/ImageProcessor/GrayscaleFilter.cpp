#include "GrayscaleFilter.h"
#include "ImageBuffer.h"
#include "Luminance.h"

#include <algorithm>

namespace ip {

void GrayscaleFilter::apply(ImageBuffer& image) const {
    for (int y = 0; y < image.height(); ++y) {
        auto* row = image.rowPtr(y);
        for (int x = 0; x < image.width(); ++x) {
            auto* pixel = row + x * ImageBuffer::CHANNELS;
            std::fill_n(pixel, ImageBuffer::CHANNELS, luminance(pixel));
        }
    }
}

} // namespace ip
