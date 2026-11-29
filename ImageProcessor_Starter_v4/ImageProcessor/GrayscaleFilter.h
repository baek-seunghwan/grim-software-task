#pragma once

#include "FilterBase.h"

namespace ip {

class GrayscaleFilter final : public FilterBase {
public:
    void apply(ImageBuffer& image) const override;
};

} // namespace ip
