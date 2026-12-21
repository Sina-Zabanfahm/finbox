#pragma once
#include "tensor/tensor.hpp"
/**
 * @file cashflow_vector.hpp
 * @brief store bonds cashflow
 * payment_days_ are days for a georgian style calendar.
 * payments could be irregular, but for most cases they are just adjusted by frequency (start, mid, end of the month)
 **/
namespace finbox::cashflows {

    class CashflowVector {
        public:
            CashflowVector(const std::vector<int>& payment_days,
            bool is_prepaid_modeled, bool is_defaults_modeled);

        public:
            tensor::Tensor<int> payment_days_;
            tensor::Tensor<double> interest_payments_;
            tensor::Tensor<double> scheduled_principal_;
            tensor::Tensor<double> prepayments_;
            tensor::Tensor<double> defaults_;
            tensor::Tensor<double> outstanding_balance_;
            tensor::Tensor<double> recovery_;
    };
}