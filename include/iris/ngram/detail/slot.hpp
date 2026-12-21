#ifndef IRIS_ZZ_NGRAM_DETAIL_SLOT_HPP
#define IRIS_ZZ_NGRAM_DETAIL_SLOT_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/strong_index.hpp>
#include <iris/typed_index_vector.hpp>

#include <cstdint>

namespace iris::ngram::detail {

// A monotonically increasing internal index used for bookkeeping.
// Obsolete documents and their posting data may still refer to this index (harmlessly)
// until the database compacts itself, which renumbers the slots.
struct document_slot : strong_index<document_slot, std::uint32_t>
{
    using strong_index::strong_index;

    static document_slot const sentinel;
    static document_slot const tombstone;
};

inline constexpr document_slot document_slot::sentinel{static_cast<std::uint32_t>(-1)};
inline constexpr document_slot document_slot::tombstone{static_cast<std::uint32_t>(-2)};

using slot_renumbering_map =typed_index_vector<document_slot, document_slot>;

} // iris::ngram::detail

#endif
