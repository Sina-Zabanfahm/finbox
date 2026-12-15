#pragma once
#include "tensor/tensor.hpp"
#include <memory/allocation.hpp>
#include <memory>
namespace finbox::engine {
class Operation{
    public:
        virtual ~Operation() = default;
        void execute();
    protected:
    explicit Operation(memory::Device device)
        : device_(device) {}
    private:
        virtual void execute_metal() = 0;
        virtual void execute_cpu() = 0;
        virtual void all_on_same_device() = 0;

        memory::Device device_;
};

}
