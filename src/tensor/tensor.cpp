
#include "errors/errors.hpp"
#include "memory/allocation.hpp"
#include <cstddef>
#include <limits>
#include <span>
#include <tensor/tensor.hpp>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
namespace finbox::tensor{
    template <typename T>
    tensor::Tensor<T>::Tensor(std::size_t size, T value):host_(size, value){}
    
    template<typename T>
    tensor::Tensor<T>::Tensor(std::vector<T> values): host_(std::move(values)){}

    template<typename T>
    std::size_t Tensor<T>::size() const noexcept{
        return device_ ? device_->size_bytes() / sizeof(T) : host_.size();
    }

    template<typename T>
    bool Tensor<T>::empty() const noexcept {
        return size() == 0;
    }

    template<typename T>
    void Tensor<T>::to_host(){
        if(!device_){
            return;
        }

        std::vector<T> values(size());



        device_->read(
            std::as_writable_bytes(std::span<T>{values.data(), values.size()})
        );
        host_.swap(values);

        device_ = nullptr;
        return;
    }

    template<typename T>
    void Tensor<T>::to_device(memory::Device device){
        static_assert(std::is_trivially_copyable_v<T>,
            "Device Transfer require trivially copyable elements" );

        if (device_ && device == device_->device()){
            return;
        }
        if(device == memory::Device::CPU){
            to_host();
            device_ =nullptr;
            return;
        }

        std::vector<T> staging;
        std::span<const T> source;
        if(device_){
            staging.resize(size());
            device_->read(
                std::as_writable_bytes(std::span<T>{staging.data(), staging.size()}));
            source = std::span<const T> {staging.data(), staging.size()};
        }else{
            source = std::span<const T>{host_.data(),size()};
        }

        require_condition(source.size() <= std::numeric_limits<std::size_t>:: max()/ sizeof(T),
         "Tensor Allocation is too large");

        auto destination = memory::make_allocation(device,source.size_bytes());
        destination->write(std::as_bytes(source));

        device_ = std::move(destination);
        std::vector<T>{}.swap(host_);
    }

    template <typename T>
    T Tensor<T>::operator[](std::size_t index) const{
        require_condition(index< size(), "Index out of range");
        if(!device_){
            return host_[index];
        }

        T value{};
        device_->read(
            std::as_writable_bytes(std::span<T>(&value,1)),
            index * sizeof(T)
        );

        return value;
    }

    template class Tensor<int>;
    template class Tensor<double>;
    template class Tensor<float>;
}   