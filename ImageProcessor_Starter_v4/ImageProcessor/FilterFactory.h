#pragma once

#include "FilterBase.h"

#include <iosfwd>
#include <memory>
#include <string_view>

namespace ip {

std::unique_ptr<FilterBase> createFilter(std::string_view specification, std::ostream& output);

} // namespace ip
