#include "engine/curve_operation.hpp"
#include "engine/operation.hpp"
#include "errors/errors.hpp"
#include "memory/allocation.hpp"
#include "rates/yield_term_structure.hpp"
namespace finbox::engine {
    DiscountFactor::DiscountFactor(const rates::YieldTermStructure& rates, DiscountType dt, int frequency): Operation(rates.get_device()),
    rates_(rates), discount_type_(dt), frequency_(frequency){
        require_condition(frequency == 0 && dt == DiscountType::Continuous , 
            "Frequency must be included if discount type is not continuous");
    }
    
}
