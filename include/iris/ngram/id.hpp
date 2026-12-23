#ifndef IRIS_ZZ_NGRAM_ID_HPP
#define IRIS_ZZ_NGRAM_ID_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/strong_index.hpp>

#include <cstdint>

namespace iris::ngram {

// An external id that is always *stable* across document updates or removal.
struct document_id : strong_index<document_id, std::uint32_t>
{
    using strong_index::strong_index;

    static document_id const tombstone;
};

inline constexpr document_id document_id::tombstone{static_cast<std::uint32_t>(-2)};

} // iris::ngram


namespace iris {

inline namespace ngram_literals {

[[nodiscard]] constexpr ngram::document_id operator ""_doc_id(unsigned long long id) noexcept
{
    return ngram::document_id{static_cast<ngram::document_id::value_type>(id)};
}

} // ngram_literals

} // iris

#endif
