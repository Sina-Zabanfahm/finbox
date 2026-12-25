#include "engine/curve_operation.hpp"
#include "engine/operation.hpp"
#include "errors/errors.hpp"
#include "memory/allocation.hpp"
#include "rates/yield_term_structure.hpp"
#include <cmath>
#include <limits>
#ifdef __APPLE__
#include "rates/discount_factors_metal.hpp"
#endif
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>
namespace finbox::engine {
    DiscountFactor::DiscountFactor(const rates::YieldTermStructure& curve, 
        DiscountType dt,
    std::optional<int> frequency): Operation(curve.get_device()),
    curve_(curve), discount_type_(dt), frequency_(frequency){
        validate_parameters();
    }

    const tensor::Tensor<double>& DiscountFactor::result() const {
        require_condition(has_result_, "Execute before requesting discount factors");
        return discount_factors_;
    }

    void DiscountFactor::all_on_same_device() {
        require_condition(curve_.dates_.get_device() == curve_.get_device() &&
            curve_.rates_.get_device() == curve_.get_device(),
            "Curve tensors must match the curve device");
    }

    void DiscountFactor::validate_parameters() const {
        require_condition(discount_type_ == DiscountType::Continuous ||
            discount_type_ == DiscountType::Simple ||
            discount_type_ == DiscountType::Compounding, "Unsupported discount type");
        require_condition(discount_type_ != DiscountType::Compounding ||
            (frequency_ && *frequency_ > 0), "Compounding requires a positive frequency");
    }

    void DiscountFactor::execute_cpu() {
        if(has_result_){
            has_result_ = false;
        }

        require_condition(curve_.get_device() == memory::Device::CPU
            , "curve must be on cpu");

        validate_parameters();
        all_on_same_device();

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
            const double t = time::year_fraction(period, curve_.convention_)[1];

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
                    require_condition(1.0 + rate*t > 0.0, "Simple discount denominator must be positive");
                    values[index] = 1.0/ (1.0 + rate*t);
                    break;

                case finbox::engine::DiscountType::Compounding:
                    require_condition(1.0 + rate / *frequency_ > 0.0, "Compounding base must be positive");
                    values[index] = 1.0/ pow(1.0 + rate / *frequency_, *frequency_ * t);
            }
            require_condition(std::isfinite(values[index]), "Discount factor is not finite");

        }

        discount_factors_ = tensor::Tensor<double>(std::move(values));
        has_result_ = true;
    }
    void DiscountFactor::execute_metal(){
        has_result_ = false;
        validate_parameters();
        all_on_same_device();
        require_condition(curve_.get_device() == memory::Device::Metal,
            "Curve must be on Metal");
#ifdef __APPLE__
        const auto count = curve_.rates_.size();
        require_condition(curve_.dates_.size() == count, "Dates and rates must have equal sizes");
        require_condition(curve_.reference_date_.ok(), "Invalid reference date");
        require_condition(count <= std::numeric_limits<uint32_t>::max(), "Too many discount factors");
        const auto reference_days = std::chrono::sys_days{
            std::chrono::year{curve_.reference_date_.year()} /
            std::chrono::month{static_cast<unsigned>(curve_.reference_date_.month())} /
            std::chrono::day{static_cast<unsigned>(curve_.reference_date_.day())}
        }.time_since_epoch().count();
        if (count == 0) {
            discount_factors_ = tensor::Tensor<double>();
        } else {
            auto fractions = time::year_fraction_metal_float(curve_.dates_, curve_.convention_,
                FINANCE_YEAR_KERNEL_PATH, static_cast<int>(reference_days));
            auto output = calculate_discount_factors_metal(curve_.rates_, fractions,
                discount_type_, frequency_, FINANCE_DISCOUNT_KERNEL_PATH);
            // Preserve the public CPU double result. Only the final factors leave Metal.
            output.to_host();
            discount_factors_ = tensor::Tensor<double>(
                std::vector<double>(output.host_.begin(), output.host_.end()));
        }
        has_result_ = true;
#else
        throw std::runtime_error("Metal requires an Apple platform");
#endif
    }
}
