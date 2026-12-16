
#include "memory/allocation.hpp"
#include "tensor/tensor.hpp"
#include "time/day_counter.hpp"
#include <rates/yield_term_structure.hpp>
#include <vector>

namespace finbox::rates{

    YieldTermStructure::YieldTermStructure(
        time::Date reference_date,
        time::DayCountConvention convention,
        std::vector<int> dates,
        std::vector<double> rates,
        memory::Device device
    ): reference_date_(reference_date), convention_(convention),device_(device){
        dates_ = tensor::Tensor<int>(dates);
        rates_ = tensor::Tensor<double>(rates);
        dates_.to_device(device);
        rates_.to_device(device);
    }
    memory::Device YieldTermStructure::get_device() const{
        return device_;
    }
    
    void YieldTermStructure::to_device(memory::Device device){
        if(device == device_){
            return;
        }
        dates_.to_device(device);
        rates_.to_device(device);
        device_ = device;
    }
}
