#include <engine/operation.hpp>
#include <memory/allocation.hpp>
#include <stdexcept>
namespace finbox::engine{
    void Operation::execute(){
        switch (device_) {
            case memory::Device::CPU:
                execute_cpu();
                break;
            case memory::Device::Metal:
                execute_metal();
                break;
            case memory::Device::CUDA:
                throw std::runtime_error("CUDA execution is not implemented... YET!");
            default:
                throw std::invalid_argument("Unknown execution device");
        }
    }
}
