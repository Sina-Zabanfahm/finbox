#pragma once

#include "memory/allocation.hpp"
#include "rates/yield_term_structure.hpp"
#include "engine/operation.hpp"
namespace finbox::engine {
enum class DiscountType{
    Continuous,
    Simple
};
class DiscountFactor : public Operation{
    public:
        explicit DiscountFactor(const rates::YieldTermStructure& rates, DiscountType discount_type = DiscountType::Continuous, int frequency = 0);
        

    private:
        const rates::YieldTermStructure& rates_;
        DiscountType discount_type_;
        int frequency_;

};

} // namespace finbox::engine
