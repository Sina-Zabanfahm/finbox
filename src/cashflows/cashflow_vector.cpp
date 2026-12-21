
#include<cashflows/cashflow_vector.hpp>
#include<tensor/tensor.hpp>
#include <errors/errors.hpp>
#include <format>

namespace finbox::cashflows{
    CashflowVector::CashflowVector(const std::vector<int>& payment_days,
            bool is_prepaid_modeled, bool is_defaults_modeled){
        for(std::size_t i = 1; i <payment_days.size(); ++i){
            require_condition(payment_days[ i ] > payment_days[ i - 1 ], 
                std::format(
                    "Payment dates must be strictly increasing at index {}",
                    i
                )
            );
        }
        payment_days_ = tensor::Tensor(payment_days);
        interest_payments_.assign(payment_days.size(), 0.0);
        scheduled_principal_.assign(payment_days.size(), 0.0);
        outstanding_balance_.assign(payment_days.size(), 0.0);

        if(is_prepaid_modeled){
            prepayments_.assign(payment_days.size(), 0.0);
        }

        if(is_defaults_modeled){
            defaults_.assign(payment_days.size(), 0.0);
            recovery_.assign(payment_days.size(), 0.0);
        }
    };
}