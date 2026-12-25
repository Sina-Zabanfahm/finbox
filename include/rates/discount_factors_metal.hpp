#pragma once
#include "engine/curve_operation.hpp"

namespace finbox::engine {
tensor::Tensor<float> calculate_discount_factors_metal(
    const tensor::Tensor<float>& rates,
    const tensor::Tensor<float>& year_fractions,
    DiscountType discount_type,
    std::optional<int> frequency,
    const char* kernel_path);
}
