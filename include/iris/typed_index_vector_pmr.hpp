#ifndef IRIS_ZZ_TYPED_INDEX_VECTOR_PMR_HPP
#define IRIS_ZZ_TYPED_INDEX_VECTOR_PMR_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/typed_index_vector.hpp>

#include <memory_resource>
#include <vector>

namespace iris::pmr {

template<class IndexT, class T>
using typed_index_vector = iris::typed_index_vector<IndexT, T, std::pmr::vector<T>>;

} // iris::pmr

#endif
