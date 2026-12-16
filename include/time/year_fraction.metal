#include <metal_stdlib>
using namespace metal;

kernel void actual_year_fractions(
    device const int* dates [[buffer(0)]],
    device float* fractions [[buffer(1)]],
    constant uint& count [[buffer(2)]],
    constant float& basis [[buffer(3)]],
    uint i                [[thread_position_in_grid]]
){
    if (i >= count){
        return;
    }

    fractions[i] = float(dates[i+1] - dates[i])/basis;
}