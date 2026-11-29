#pragma once

namespace ip {

class ImageBuffer;

class FilterBase {
public:
    virtual ~FilterBase() = default;

    /// 유효한 픽셀 버퍼에 필터를 적용한다.
    virtual void apply(ImageBuffer& image) const = 0;
};

} // namespace ip
