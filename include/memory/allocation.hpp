#pragma once

#include <cstddef>
#include <memory>
#include <span>

namespace finbox::memory {

enum class Device { CPU, Metal, CUDA };

class Allocation {
public:
    virtual ~Allocation() = default;
    virtual Device device() const noexcept = 0;
    virtual std::size_t size_bytes() const noexcept = 0;
    virtual std::unique_ptr<Allocation> clone() const = 0;

    virtual void write(std::span<const std::byte> source,
                       std::size_t offset = 0) = 0;
    virtual void read(std::span<std::byte> destination,
                      std::size_t offset = 0) const = 0;

    virtual void* native_handle() const noexcept = 0;

};

class CPUAllocation final : public Allocation {
public:
    explicit CPUAllocation(std::size_t bytes);
    ~CPUAllocation() override;

    CPUAllocation(const CPUAllocation&) = delete;
    CPUAllocation& operator=(const CPUAllocation&) = delete;

    Device device() const noexcept override;
    std::size_t size_bytes() const noexcept override;
    void* native_handle() const noexcept override;
    std::unique_ptr<Allocation> clone() const override;
    void write(std::span<const std::byte> source, std::size_t offset = 0) override;
    void read(std::span<std::byte> destination, std::size_t offset = 0) const override;
    
private:
    void check_range(std::size_t offset, std::size_t count) const;
    std::size_t bytes_;
    void* data_;
    
};

// Zero bytes are supported. Contents are initially unspecified.
std::unique_ptr<Allocation> make_allocation(Device device, std::size_t bytes);

}
