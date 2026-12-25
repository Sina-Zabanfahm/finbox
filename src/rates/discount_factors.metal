
#include <metal_stdlib>
using namespace metal;

inline void store_factor(device float* output, uint i, float rate, float time,
                         float value, device atomic_uint& invalid) {
    if (!isfinite(rate) || !isfinite(time) || time < 0 || !isfinite(value) || value <= 0) {
        atomic_store_explicit(&invalid, 1u, memory_order_relaxed);
        return;
    }
    output[i] = value;
}

kernel void continuous_discount_factor(
    device const float* rates               [[buffer(0)]],
    device const float* year_fractions      [[buffer(1)]],
    device atomic_uint& invalid [[buffer(3)]],
    device float* discount_factors          [[buffer(2)]],
    constant uint& count                    [[buffer(4)]],
    uint i                                  [[thread_position_in_grid]]
){
    if(i >= count){
        return;
    }

    store_factor(discount_factors, i, rates[i], year_fractions[i],
                 exp(-rates[i] * year_fractions[i]), invalid);
}

kernel void compounding_discount_factor(
    device const float* rates             [[buffer(0)]],
    device const float* year_fractions    [[buffer(1)]],
    device atomic_uint& invalid [[buffer(3)]],
    device float* discount_factors        [[buffer(2)]],
    constant uint& frequency          [[buffer(4)]],
    constant uint& count                  [[buffer(5)]],
    uint i                                [[thread_position_in_grid]]
){
    if ( i >= count ){
        return;
    }

    const float freq = float(frequency);
    const float base = (1.0f + rates[i] / freq);
    const float period = freq * (year_fractions[i]);

    store_factor(discount_factors, i, rates[i], year_fractions[i],
                 base > 0 ? pow(base, -period) : 0.0f, invalid);
}

kernel void simple_discount_factor(
    device const float* rates              [[buffer(0)]],
    device const float* year_fractions     [[buffer(1)]],
    device atomic_uint& invalid [[buffer(3)]],
    device float* discount_factors         [[buffer(2)]],
    constant uint& count                   [[buffer(4)]],
    uint i                                 [[thread_position_in_grid]]
){
    if (i >= count){
        return;
    }

    store_factor(discount_factors, i, rates[i], year_fractions[i],
                 1.0f / (1.0f + rates[i] * year_fractions[i]), invalid);
}