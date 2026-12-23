#ifndef IRIS_ZZ_ENUM_IO_HPP
#define IRIS_ZZ_ENUM_IO_HPP

// SPDX-License-Identifier: MIT

#warning "This header is deprecated; `#include <iris/enum/format.hpp>` instead. \
`ostream.hpp` is also available, but its use is strongly discouraged because modern \
C++ applications do not need it; include it only if a legacy framework requires \
`operator<<` (e.g., a unit test framework). `parse_flag` and `parse_flags` are \
available in `<iris/enum/enum.hpp>`."

#include <iris/enum/enum.hpp> // IWYU pragma: export
#include <iris/enum/format.hpp> // IWYU pragma: export
#include <iris/enum/ostream.hpp> // IWYU pragma: export

#endif
