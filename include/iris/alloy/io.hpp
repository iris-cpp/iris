#ifndef IRIS_ZZ_ALLOY_IO_HPP
#define IRIS_ZZ_ALLOY_IO_HPP

// SPDX-License-Identifier: MIT

#warning "This header is deprecated; `#include <iris/alloy/format.hpp>` instead. \
`ostream.hpp` is also available, but its use is strongly discouraged because modern \
C++ applications do not need it; include it only if a legacy framework requires \
`operator<<` (e.g., a unit test framework)."

#include <iris/alloy/format.hpp> // IWYU pragma: export
#include <iris/alloy/ostream.hpp> // IWYU pragma: export

#endif
