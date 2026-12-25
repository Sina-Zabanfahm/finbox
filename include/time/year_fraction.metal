#include <metal_stdlib>
using namespace metal;

// Convert Unix days to a 30E/360 day number using March-based Gregorian years.
inline int thirty_e_day(int serial) {
    int z = serial + 719468;
    int era = (z >= 0 ? z : z - 146096) / 146097;
    int d = z - era * 146097;
    int y = (d - d/1460 + d/36524 - d/146096) / 365;
    int doy = d - (365*y + y/4 - y/100);
    int m = (5*doy + 2)/153;
    int day = doy - (153*m + 2)/5 + 1;
    return 360*(era*400 + y) + 30*m + min(day, 30);
}

kernel void actual_year_fractions(
    device const int* dates [[buffer(0)]],
    device float* fractions [[buffer(1)]],
    constant uint& count [[buffer(2)]],
    constant float& basis [[buffer(3)]],
    constant int& reference [[buffer(4)]],
    constant uint& use_reference [[buffer(5)]],
    constant uint& thirty_e [[buffer(6)]],
    uint i                [[thread_position_in_grid]]
){
    if (i >= count){
        return;
    }

    int start = use_reference ? reference : dates[0];
    int end = dates[i];
    if (thirty_e) {
        start = thirty_e_day(start);
        end = thirty_e_day(end);
    }
    fractions[i] = float(end - start) / basis;
}