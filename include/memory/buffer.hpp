#pragma once

#include "memory/allocation.hpp"

#include <cstddef>
#include <memory>
#include <type_traits>

namespace finbox::memory {

template <typename T>
class Buffer {
    static_assert(std::is_trivially_copyable_v<T>,
                  "Buffer elements must be trivially copyable");
    static_assert(!std::is_const_v<T> && !std::is_volatile_v<T>,
                  "Buffer elements must not be const or volatile");

public:
    explicit Buffer(std::size_t size, Device device, T initial_value = T{});
    std::size_t size() const noexcept;
    bool empty() const noexcept;
    void fill(T value);

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    Buffer(Buffer&&) noexcept = default;
    Buffer& operator=(Buffer&&) noexcept = default;

    Buffer clone() const;

private:
    explicit Buffer(std::unique_ptr<Allocation> storage);
    std::unique_ptr<Allocation> storage_;
};

}

#include "memory/buffer.tpp"
