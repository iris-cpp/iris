#ifndef IRIS_ZZ_NGRAM_DETAIL_ID_STORE_HPP
#define IRIS_ZZ_NGRAM_DETAIL_ID_STORE_HPP

// SPDX-License-Identifier: MIT

#include <iris/config.hpp> // IWYU pragma: keep

#include <iris/ngram/detail/slot.hpp>
#include <iris/ngram/id.hpp>

#include <iris/exception.hpp>
#include <iris/typed_index_vector.hpp>

#include <limits>
#include <stdexcept>

#include <cassert>
#include <cstdint>
#include <cstddef>

namespace iris::ngram::detail {

class id_store
{
public:
    struct slot_info_t
    {
        document_id doc_id;
        bool is_visible = true;

        [[nodiscard]] bool is_stale() const noexcept { return doc_id == document_id::tombstone; }
        [[nodiscard]] bool is_used_for_search() const noexcept { return doc_id != document_id::tombstone && is_visible; }
    };

    [[nodiscard]] document_slot slot_for_new_document() const
    {
        if (id_to_slot_.next_index() >= document_id::tombstone) {
            throw std::length_error{"no more document id can be issued"};
        }
        return this->next_slot();
    }

    [[nodiscard]] document_slot slot_for_update(document_id const doc_id) const
    {
        if (doc_id >= id_to_slot_.next_index()) {
            throwf<std::invalid_argument>("document id #{} is beyond the range of ids issued by this database", doc_id);
        }
        if (id_to_slot_[doc_id] == document_slot::tombstone) {
            throwf<std::invalid_argument>("cannot update a removed document #{}", doc_id);
        }
        return this->next_slot();
    }

    // Requires the slot to be checked by `slot_for_new_document()`; `weight` is the length plus one
    document_id add_document(std::size_t const weight)
    {
        document_id const doc_id = id_to_slot_.emplace_back_indexed(slot_infos_.next_index()).index;
        slot_infos_.emplace_back(doc_id);
        this->add_slot_weight(weight);
        return doc_id;
    }

    void update_document(document_id const doc_id, std::size_t const weight)
    {
        document_slot& doc_slot = id_to_slot_[doc_id];
        document_slot const old_slot = doc_slot;
        slot_info_t const info = this->get_info(old_slot);
        document_slot const new_slot = slot_infos_.emplace_back_indexed(info).index;
        this->add_slot_weight(weight);

        this->get_info(old_slot).doc_id = document_id::tombstone;
        this->kill_slot_weight(old_slot);
        doc_slot = new_slot;
    }

    void remove_document(document_id const doc_id) noexcept
    {
        assert(doc_id < id_to_slot_.next_index() && "document id is beyond the range of ids issued by this database");
        if (doc_id >= id_to_slot_.next_index()) {
            return; // safely noop on Release build
        }

        document_slot& doc_slot = id_to_slot_[doc_id];
        if (doc_slot == document_slot::tombstone) {
            return;
        }

        auto& slot_info = this->get_info(doc_slot);

        assert(!slot_info.is_stale());
        slot_info.doc_id = document_id::tombstone;
        this->kill_slot_weight(doc_slot);

        doc_slot = document_slot::tombstone;
    }

    [[nodiscard]] bool has_document(document_id const doc_id) const noexcept
    {
        if (doc_id >= id_to_slot_.next_index()) [[unlikely]] {
            return false;
        }
        document_slot const doc_slot = id_to_slot_[doc_id];
        assert(doc_slot != document_slot::sentinel);
        return doc_slot != document_slot::tombstone;
    }

    [[nodiscard]] slot_info_t const& get_info(document_slot const doc_slot) const noexcept
    {
        assert(doc_slot < slot_infos_.next_index());
        return slot_infos_[doc_slot];
    }
    [[nodiscard]] slot_info_t& get_info(document_slot const doc_slot) noexcept
    {
        assert(doc_slot < slot_infos_.next_index());
        return slot_infos_[doc_slot];
    }

    [[nodiscard]] bool is_visible(document_id const doc_id) const
    {
        if (doc_id >= id_to_slot_.next_index()) {
            throwf<std::invalid_argument>("document id #{} is beyond the namespace acquired by the database", doc_id);
        }

        document_slot const doc_slot = id_to_slot_[doc_id];
        if (doc_slot == document_slot::tombstone) {
            throwf<std::invalid_argument>("cannot fetch the visibility of already-removed document");
        }
        return this->get_info(doc_slot).is_visible;
    }

    void set_visible(document_id const doc_id, bool const flag)
    {
        if (doc_id >= id_to_slot_.next_index()) {
            throwf<std::invalid_argument>("document id #{} is beyond the namespace acquired by the database", doc_id);
        }

        document_slot const doc_slot = id_to_slot_[doc_id];
        if (doc_slot == document_slot::tombstone) {
            throwf<std::invalid_argument>("cannot change the visibility of already-removed document");
        }
        this->get_info(doc_slot).is_visible = flag;
    }

    // Compact when the stale weight dominates, which amortizes the linear cost.
    // The minimum avoids frequent tiny rebuilds.
    [[nodiscard]] bool needs_compaction() const noexcept
    {
        return stale_weight_ >= min_compaction_weight && stale_weight_ > live_weight_;
    }

    // The new slot of each slot in the same order, or `document_slot::tombstone` for a stale one
    [[nodiscard]] slot_renumbering_map compaction_map() const
    {
        slot_renumbering_map slot_map;
        slot_map.reserve(slot_infos_.size());
        document_slot new_slot{};
        for (auto const& info : slot_infos_) {
            slot_map.emplace_back(info.is_stale() ? document_slot::tombstone : new_slot++);
        }
        return slot_map;
    }

    void compact(slot_renumbering_map const& slot_map) noexcept
    {
        assert(slot_map.size() == slot_infos_.size());

        document_slot out{};
        for (document_slot in{}; in < slot_infos_.next_index(); ++in) {
            if (slot_map[in] == document_slot::tombstone) continue;
            assert(slot_map[in] == out);
            slot_infos_[out] = slot_infos_[in];
            slot_weights_[out] = slot_weights_[in];
            id_to_slot_[slot_infos_[out].doc_id] = slot_map[in];
            ++out;
        }
        slot_infos_.resize(static_cast<std::size_t>(out));
        slot_weights_.resize(static_cast<std::size_t>(out));
        stale_weight_ = 0;
    }

    void clear() noexcept
    {
        id_to_slot_.clear();
        slot_infos_.clear();
        slot_weights_.clear();
        live_weight_ = 0;
        stale_weight_ = 0;
    }

    void swap(id_store& other) noexcept
    {
        using std::swap;
        swap(id_to_slot_, other.id_to_slot_);
        swap(slot_infos_, other.slot_infos_);
        swap(slot_weights_, other.slot_weights_);
        swap(live_weight_, other.live_weight_);
        swap(stale_weight_, other.stale_weight_);
    }

private:
    // Stale documents below this weight hold at most about 128 KiB of postings and positions.
    // Below it, the fixed cost of the compaction was measured to be significant.
    static constexpr std::size_t min_compaction_weight = 4096;

    [[nodiscard]] document_slot next_slot() const
    {
        document_slot const doc_slot = slot_infos_.next_index();
        if (doc_slot >= document_slot::tombstone) {
            throw std::length_error{"no more document slot is available"};
        }
        return doc_slot;
    }

    void add_slot_weight(std::size_t const weight)
    {
        assert(weight <= std::numeric_limits<std::uint32_t>::max());
        slot_weights_.emplace_back(static_cast<std::uint32_t>(weight));
        live_weight_ += weight;
    }

    void kill_slot_weight(document_slot const doc_slot) noexcept
    {
        std::size_t const weight = slot_weights_[doc_slot];
        live_weight_ -= weight;
        stale_weight_ += weight;
    }

    typed_index_vector<document_id, document_slot> id_to_slot_;
    typed_index_vector<document_slot, slot_info_t> slot_infos_;

    // Apart from `slot_infos_`, which searches access per posting
    typed_index_vector<document_slot, std::uint32_t> slot_weights_;
    std::size_t live_weight_ = 0;
    std::size_t stale_weight_ = 0;
};

inline void swap(id_store& a, id_store& b) noexcept
{
    a.swap(b);
}

} // iris::ngram::detail

#endif
