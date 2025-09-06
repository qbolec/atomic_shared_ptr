#pragma once
#include <atomic>
#include <cassert>
#include <cstdint>
#include <memory>
template <typename T>
class atomic_shared_ptr {
    struct alignas(8) Control_block {
        std::shared_ptr<T> m_shared_ptr;
        std::atomic<uint32_t> m_ongoing_loads;
    };

    mutable std::atomic<uintptr_t> m_word { 0 };
    static Control_block* word_to_cb(uintptr_t word)
    {
        return (Control_block*)((word >> 16) & ~uintptr_t { 7 });
    }

public:
    std::shared_ptr<T> load() const
    {
        auto word = m_word.fetch_add(1) + 1;
        auto* const cb = word_to_cb(word);
        const auto result = cb ? cb->m_shared_ptr : std::shared_ptr<T> {};
        do {
            if (m_word.compare_exchange_weak(word, word - 1)) {
                return result;
            }
        } while (word && word_to_cb(word) == cb);
        if (cb && cb->m_ongoing_loads.fetch_sub(1) - 1 == 0) {
            delete cb;
        }
        return result;
    }
    void store(const std::shared_ptr<T>& new_value)
    {
        const auto* const new_cb = new_value ? new Control_block { new_value, 0 } : 0;
        auto const addr_of_new_cb = (uintptr_t)new_cb;
        assert((addr_of_new_cb & ((1 << 3) - 1)) == 0);
        assert((addr_of_new_cb >> 48) == 0);
        auto const old_word = m_word.exchange(addr_of_new_cb << 16);
        auto* const old_cb = word_to_cb(old_word);
        // because we rely on the unsigned overflow wrap-around it is
        // crucial that old_cnt has the same type fetch_add() returns
        using cnt_t = decltype(old_cb->m_ongoing_loads.load());
        cnt_t const old_cnt = old_word & ((cnt_t { 1 } << (16 + 3)) - 1);
        if (old_cb && old_cb->m_ongoing_loads.fetch_add(old_cnt) + old_cnt == 0) {
            delete old_cb;
        }
    }
};