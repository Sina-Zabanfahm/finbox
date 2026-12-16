#pragma once

#include "errors/errors.hpp"
#include "memory/allocation.hpp"
#include "tensor/tensor.hpp"
#include "time/date.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>
namespace finbox::time {

enum class DayCountConvention {
    Actual360,
    Actual365Fixed,
    ThirtyE360,
};


    inline tensor::Tensor<double> year_fraction_cpu(
        const tensor::Tensor<int>& dates,
        DayCountConvention convention
    ){
        require_condition(dates.get_device() == memory::Device::CPU,
            "Dates must be on CPU");
        require_condition(dates.size() >= 2,
            "At least two dates are required");

        std::vector<double> fractions(dates.size() - 1);
        for(std::size_t i = 1; i < dates.size(); ++i){
            require_condition(dates[i] >= dates[i - 1], "Dates must be ordered");

            switch(convention){
                case DayCountConvention::Actual360:
                    fractions[i - 1] =
                        (static_cast<double>(dates[i]) - dates[i - 1]) / 360.0;
                    break;
                case DayCountConvention::Actual365Fixed:
                    fractions[i - 1] =
                        (static_cast<double>(dates[i]) - dates[i - 1]) / 365.0;
                    break;
                case DayCountConvention::ThirtyE360:
                    fractions[i - 1] = (
                        360.0 * (Date{dates[i]}.year() - Date{dates[i - 1]}.year()) +
                        30.0 * (Date{dates[i]}.month() - Date{dates[i - 1]}.month()) +
                        std::min(Date{dates[i]}.day(), 30) -
                        std::min(Date{dates[i - 1]}.day(), 30)
                    ) / 360.0;
                    break;
                default:
                    throw std::invalid_argument("Unsupported day-count convention");
            }
        }

        return tensor::Tensor<double>(std::move(fractions));
    }

    // Compiled Objective-C++ wrapper; the result remains on Metal as floats.
#ifdef __APPLE__
    tensor::Tensor<float> year_fraction_metal_float(
        const tensor::Tensor<int>& dates,
        DayCountConvention convention,
        const char* kernel_path = "include/time/year_fraction.metal"
    );
#else
    inline tensor::Tensor<float> year_fraction_metal_float(
        const tensor::Tensor<int>&,
        DayCountConvention,
        const char* = "include/time/year_fraction.metal"
    ) {
        throw std::runtime_error("Metal is only available on Apple platforms");
    }
#endif

    // Preserve the double API by downloading and widening the float result.
    // Widening does not recover precision lost during GPU computation.
    inline tensor::Tensor<double> year_fraction_metal(
        const tensor::Tensor<int>& dates,
        DayCountConvention convention,
        const char* kernel_path = "include/time/year_fraction.metal"
    ) {
        auto fractions = year_fraction_metal_float(dates, convention, kernel_path);
        fractions.to_host();
        return tensor::Tensor<double>(
            std::vector<double>(fractions.host_.begin(), fractions.host_.end()));
    }

    inline tensor::Tensor<double> year_fraction_cuda(
        const tensor::Tensor<int>&,
        DayCountConvention
    ){
        throw std::runtime_error("CUDA year-fraction calculation is not implemented yet");
    }

    inline tensor::Tensor<double> year_fraction(
        const tensor::Tensor<int>& dates,
        DayCountConvention convention,
        const char* kernel_path = "include/time/year_fraction.metal"
    ){
        require_condition(dates.size()!=0, "Array has zero number of days");

        switch(dates.get_device()){
            case finbox::memory::Device::CPU:
                return year_fraction_cpu(dates, convention);
            case finbox::memory::Device::Metal:
                return year_fraction_metal(dates, convention, kernel_path);
            case finbox::memory::Device::CUDA:
                return year_fraction_cuda(dates, convention);
        }
        throw std::invalid_argument("Unsupported device");
    }
}
