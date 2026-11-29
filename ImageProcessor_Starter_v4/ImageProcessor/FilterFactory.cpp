#include "FilterFactory.h"
#include "Exceptions.h"
#include "Filters.h"
#include "GrayscaleFilter.h"

#include <charconv>
#include <string>
#include <system_error>
#include <vector>

namespace ip {

namespace {

void requireParameters(std::string_view name, std::size_t actual, std::size_t expected) {
    if (actual != expected) {
        throw FilterError(std::string(name) + " expects " + std::to_string(expected)
                          + " parameter(s)");
    }
}

template <typename Number>
Number parseNumber(std::string_view parameter, std::string_view label) {
    if (!parameter.empty()) {
        const char* first = parameter.data();
        const char* last = first + parameter.size();
        if (*first == '+' && parameter.size() > 1 && first[1] != '-') {
            ++first;
        }
        Number value{};
        const auto result = std::from_chars(first, last, value);
        if (result.ec == std::errc{} && result.ptr == last) {
            return value;
        }
    }
    throw FilterError("Invalid " + std::string(label) + ": '" + std::string(parameter) + "'");
}

} // anonymous namespace

std::unique_ptr<FilterBase> createFilter(std::string_view specification, std::ostream& output) {
    auto separator = specification.find(':');
    const auto name = specification.substr(0, separator);
    std::vector<std::string_view> parameters;
    while (separator != std::string_view::npos) {
        specification.remove_prefix(separator + 1);
        separator = specification.find(':');
        parameters.push_back(specification.substr(0, separator));
    }
    const auto count = parameters.size();

    if (name == "grayscale") {
        requireParameters(name, count, 0);
        return std::make_unique<GrayscaleFilter>();
    }
    if (name == "brightness") {
        requireParameters(name, count, 1);
        return std::make_unique<ToneFilter>(parseNumber<int>(parameters[0], "brightness"), 1.0);
    }
    if (name == "contrast") {
        requireParameters(name, count, 1);
        return std::make_unique<ToneFilter>(0, parseNumber<double>(parameters[0], "contrast"));
    }
    if (name == "threshold") {
        if (parameters.empty()) {
            return std::make_unique<ThresholdFilter>();
        }
        requireParameters(name, count, 1);
        return std::make_unique<ThresholdFilter>(parseNumber<int>(parameters[0], "threshold"));
    }
    if (name == "blur" || name == "sharpen") {
        requireParameters(name, count, 0);
        const auto kind = name == "blur" ? ConvolutionKind::Blur : ConvolutionKind::Sharpen;
        return std::make_unique<ConvolutionFilter>(kind);
    }
    if (name == "histogram") {
        requireParameters(name, count, 0);
        return std::make_unique<HistogramFilter>(output);
    }
    if (name == "crop") {
        requireParameters(name, count, 4);
        const int x = parseNumber<int>(parameters[0], "crop x");
        const int y = parseNumber<int>(parameters[1], "crop y");
        const int width = parseNumber<int>(parameters[2], "crop width");
        const int height = parseNumber<int>(parameters[3], "crop height");
        return std::make_unique<CropFilter>(x, y, width, height);
    }
    if (name == "resize") {
        requireParameters(name, count, 2);
        const int width = parseNumber<int>(parameters[0], "resize width");
        const int height = parseNumber<int>(parameters[1], "resize height");
        return std::make_unique<ResizeFilter>(width, height);
    }
    if (name == "flip-horizontal" || name == "flip-vertical") {
        requireParameters(name, count, 0);
        const auto direction = name == "flip-horizontal" ? FlipDirection::Horizontal : FlipDirection::Vertical;
        return std::make_unique<FlipFilter>(direction);
    }
    throw FilterError("Unknown filter: " + std::string(name));
}

} // namespace ip
