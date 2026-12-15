#include "engine/curve_operation.hpp"
#include "engine/operation.hpp"
#include "errors/errors.hpp"
#include "memory/allocation.hpp"
#include "rates/yield_term_structure.hpp"
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>
namespace finbox::engine {
    DiscountFactor::DiscountFactor(const rates::YieldTermStructure& curve, DiscountType dt): Operation(curve.get_device()),
    curve_(curve), discount_type_(dt){
        validate_parameters();
    }

    const tensor::Tensor<double>& DiscountFactor::result() const {
        require_condition(has_result_, "Execute before requesting discount factors");
        return discount_factors_;
    }

    void DiscountFactor::all_on_same_device() {
        throw std::logic_error("Tensor device consistency checks are not implemented yet");
    }

    void DiscountFactor::validate_parameters() const {
        require_condition(
            discount_type_ == DiscountType::Continuous ||
                discount_type_ == DiscountType::Simple,
            "Parameters are incorrect"
        );
    }

    void DiscountFactor::execute_cpu() {
        if(has_result_){
            has_result_ = false;
        }

        require_condition(curve_.get_device() == memory::Device::CPU
            , "curve must be on cpu");

        validate_parameters();

        const auto count = curve_.rates_.size();
        require_condition(curve_.dates_.size() == count,
            "Dates and rates must have equal sizes");
        std::vector<double> values(count);
        for(std::size_t index = 0; index < count; ++index){
            const time::Date payment_date{curve_.dates_[index]};

            const double t = curve_.day_counter_.year_fraction(
                curve_.reference_date_, payment_date);

            const double rate = curve_.rates_[index];

             require_condition(
                std::isfinite(rate) && std::isfinite(t) && t >= 0.0,
                "Require a finite rate and nonnegative finite time"
            );

            switch(discount_type_){
                case DiscountType::Continuous:
                    values[index] = std::exp(-rate * t);
                    break;
                case DiscountType::Simple:
                    values[index] = 1.0/ (1.0 + rate*t);
                    break;
            }

        }

        discount_factors_ = tensor::Tensor<double>(std::move(values));
        has_result_ = true;
    }
    void DiscountFactor::execute_metal(){
        throw std::runtime_error("Metal not implemented.. YET");
    }
}
