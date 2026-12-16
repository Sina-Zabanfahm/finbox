#pragma once
#include "memory/allocation.hpp"

#include<memory>
#include<vector>
namespace finbox::tensor{
template <typename T>
class Tensor{
    public:
        Tensor() = default;
        explicit Tensor(std::size_t size, T value = T{} );
        explicit Tensor(std::vector<T> values);

        std::size_t size() const noexcept;
        bool empty() const noexcept;

        memory::Device get_device() const noexcept {
            return device_ ? device_->device() : memory::Device::CPU;
        }

        void* native_handle() const noexcept {
            return device_ ? device_->native_handle() : nullptr;
        }

        void assign(std::size_t, T default_value = T{});
        void to_device(memory::Device device);
        void to_host();
        T operator[](std::size_t index) const ;

    public:
        std::vector<T> host_;
    private:
        std::unique_ptr<memory::Allocation> device_;
};

}
