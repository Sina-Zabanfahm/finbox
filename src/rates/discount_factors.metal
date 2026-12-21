
#include <metal_stdlib>
using namespace metal;

kernel void continuous_discount_factor(
    device const float* rates               [[buffer(0)]],
    device const float* year_fractions      [[buffer(1)]],
    device float* discount_factors          [[buffer(2)]],
    constant uint& count                    [[buffer(4)]],
    uint i                                  [[thread_position_in_grid]]
){
    if(i >= count){
        return;
    }

    discount_factors[i] = exp(-rates[i] * year_fractions[i]);
}

kernel void compounding_discount_factor(
    device const float* rates             [[buffer(0)]],
    device const float* year_fractions    [[buffer(1)]],
    device float* discount_factors        [[buffer(2)]],
    device const uint& frequency          [[buffer(4)]],
    constant uint& count                  [[buffer(5)]],
    uint i                                [[thread_in_grid]]
){
    if ( i >= count ){
        return;
    }

    const float freq = float(frequency);
    const float base = (1.0f + rates[i] / freq);
    const float period = freq * (year_fractions[i]);

    discount_factors[i] = 1.0f / pow(base, period);
}

kernel void simple_discount_factor(
    device const float* rates              [[buffer(0)]],
    device const float* year_fractions     [[buffer(1)]],
    device float* discount_factors         [[buffer(2)]],
    constant uint& count                   [[buffer(4)]],
    uint i                                 [[thread_position_in_grid]]
){
    if (i >= count){
        return;
    }

    discount_factors[i] = 1.0f / (1.0f + rates[i] * year_fractions[i]);
}