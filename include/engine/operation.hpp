#pragma once
#include <memory/allocation.hpp>
namespace finbox::engine {
class Operation{
    public:
        virtual ~Operation() = default;
        void execute();
        virtual void execute_metal();
        virtual void execute_cpu();
        virtual void all_on_same_device();
    private:
        memory::Device device_;
};

}
