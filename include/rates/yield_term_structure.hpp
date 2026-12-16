
#pragma once

#include "time/day_counter.hpp"
#include <memory/allocation.hpp>
#include <tensor/tensor.hpp>
#include<time/date.hpp>

#include <vector>

namespace finbox::rates {

class YieldTermStructure{
    public:
        YieldTermStructure(time::Date reference_date,
                          time::DayCountConvention convention,
                          std::vector<int> dates,
                          std::vector<double> rates,
                          memory::Device = memory::Device::CPU
                        );
        memory::Device get_device() const;

        void to_device(memory::Device device);
        virtual ~YieldTermStructure() = default;
    public:
        time::Date reference_date_;
        time::DayCountConvention convention_;
        tensor::Tensor<int> dates_;
        tensor::Tensor<double> rates_;
    private:
        memory::Device device_ = memory::Device::CPU;

};
}