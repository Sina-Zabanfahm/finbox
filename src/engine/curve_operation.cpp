#include "engine/curve_operation.hpp"
#include "engine/operation.hpp"
#include "errors/errors.hpp"
#include "memory/allocation.hpp"
#include "rates/yield_term_structure.hpp"
#include <cmath>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>
namespace finbox::engine {
    DiscountFactor::DiscountFactor(const rates::YieldTermStructure& curve, 
        DiscountType dt,
    std::optional<int> frequency): Operation(curve.get_device()),
    curve_(curve), frequency_(frequency), discount_type_(dt){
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
            (discount_type_ == DiscountType::Compounding && !frequency_ &&  0 < *frequency_
            && frequency_ <= 1) || (discount_type_ != DiscountType::Compounding),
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
        require_condition(curve_.reference_date_.ok(), "Invalid reference date");
        const auto reference_days = std::chrono::sys_days{
            std::chrono::year{curve_.reference_date_.year()} /
            std::chrono::month{static_cast<unsigned>(curve_.reference_date_.month())} /
            std::chrono::day{static_cast<unsigned>(curve_.reference_date_.day())}
        }.time_since_epoch().count();
        for(std::size_t index = 0; index < count; ++index){
            const time::Date payment_date{curve_.dates_[index]};

            require_condition(payment_date.ok(), "Invalid payment date");
            // Each payment is measured from the reference date, not the prior payment.
            const tensor::Tensor<int> period(std::vector<int>{
                static_cast<int>(reference_days), curve_.dates_[index]});
            const double t = time::year_fraction(period, curve_.convention_)[0];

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

                case finbox::engine::DiscountType::Compounding:
                    values[index] = 1.0/ pow(1.0 + rate / *frequency_, *frequency_ * t);
            }

        }

        discount_factors_ = tensor::Tensor<double>(std::move(values));
        has_result_ = true;
    }
    void DiscountFactor::execute_metal(){
        throw std::runtime_error("Metal not implemented.. YET");
    }
}
