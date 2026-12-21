#pragma once

#include "rates/yield_term_structure.hpp"
#include "engine/operation.hpp"
#include "tensor/tensor.hpp"

#include <optional>
namespace finbox::engine {
enum class DiscountType{
    Continuous,
    Compounding,
    Simple
};
class DiscountFactor : public Operation{
    public:
        explicit DiscountFactor(const rates::YieldTermStructure& curve, 
                DiscountType discount_type = DiscountType::Continuous,
                std::optional<int> frequency = std::nullopt);
        const tensor::Tensor<double>& result() const;
        

    private:
        void validate_parameters() const;
        void execute_cpu() override;
        void execute_metal() override;
        void all_on_same_device() override;

        const rates::YieldTermStructure& curve_;
        DiscountType discount_type_;
        bool has_result_ = false;
        tensor::Tensor<double> discount_factors_;
        std::optional<int> frequency_;
};

} // namespace finbox::engine
