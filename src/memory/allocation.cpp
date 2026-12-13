#include "memory/allocation.hpp"
#include "errors/errors.hpp"

#include <cstring>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>

namespace finbox::memory {

CPUAllocation::CPUAllocation(std::size_t bytes)
    : bytes_(bytes),
      data_(bytes ? ::operator new(bytes) : nullptr) {}

CPUAllocation::~CPUAllocation() {
    ::operator delete(data_);
}

Device CPUAllocation::device() const noexcept {
    return Device::CPU;
}

std::size_t CPUAllocation::size_bytes() const noexcept {
    return bytes_;
}

void* CPUAllocation::native_handle() const noexcept {
    return data_;
}

void CPUAllocation::write(std::span<const std::byte> source, std::size_t offset) {
    check_range(offset, source.size());
    if (!source.empty()) {
        std::memmove(static_cast<std::byte*>(data_) + offset,
                     source.data(), source.size());
    }
}

void CPUAllocation::read(std::span<std::byte> destination, std::size_t offset) const {
    check_range(offset, destination.size());
    if (!destination.empty()) {
        std::memmove(destination.data(),
                     static_cast<const std::byte*>(data_) + offset,
                     destination.size());
    }
}

std::unique_ptr<Allocation> CPUAllocation::clone() const {
    auto copy = std::make_unique<CPUAllocation>(bytes_);
    if (bytes_ != 0) {
        std::memcpy(copy->data_, data_, bytes_);
    }
    return copy;
}

void CPUAllocation::check_range(std::size_t offset, std::size_t count) const {
    require_condition(
        offset <= bytes_ && count <= bytes_ - offset,
        "Transfer exceeds allocation size"
    );
}

#ifdef __APPLE__
std::unique_ptr<Allocation> make_metal_allocation(std::size_t bytes);
#endif

std::unique_ptr<Allocation> make_allocation(Device device, std::size_t bytes) {
    switch (device) {
    case Device::CPU:
        return std::make_unique<CPUAllocation>(bytes);
    case Device::Metal:
#ifdef __APPLE__
        return make_metal_allocation(bytes);
#else
        throw std::runtime_error("Metal requires an Apple platform");
#endif
    case Device::CUDA:
        throw std::runtime_error("CUDA allocation is not implemented");
    }
    throw std::invalid_argument("Unknown device");
}

} // namespace finbox::memory
