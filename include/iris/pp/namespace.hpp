#ifndef IRIS_ZZ_PP_NAMESPACE_HPP
#define IRIS_ZZ_PP_NAMESPACE_HPP

// SPDX-License-Identifier: MIT

#define IRIS_PP_NAMESPACE_BEGIN(...) __VA_OPT__(namespace __VA_ARGS__ {)
#define IRIS_PP_NAMESPACE_END(...) __VA_OPT__(})

#endif
