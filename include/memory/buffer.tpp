#pragma once

#include <algorithm>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>

namespace finbox::memory {

template <typename T>
Buffer<T>::Buffer(std::size_t size, Device device, T initial_value) {
    if (size > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
        throw std::length_error("Buffer size is too large");
    }
    storage_ = make_allocation(device, size * sizeof(T));
    fill(initial_value);
}

template <typename T>
std::size_t Buffer<T>::size() const noexcept {
    return storage_ ? storage_->size_bytes() / sizeof(T) : 0;
}

template <typename T>
bool Buffer<T>::empty() const noexcept {
    return size() == 0;
}

template <typename T>
void Buffer<T>::fill(T value) {
    if (empty()) {
        return;
    }
    const auto count = size();
    auto values = std::make_unique<T[]>(count);
    std::fill_n(values.get(), count, value);
    storage_->write(std::as_bytes(std::span<const T>{values.get(), count}));
}

template <typename T>
Buffer<T> Buffer<T>::clone() const {
    return Buffer(storage_ ? storage_->clone() : nullptr);
}

template <typename T>
Buffer<T>::Buffer(std::unique_ptr<Allocation> storage)
    : storage_(std::move(storage)) {}

}
