#include<vector>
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
            std::vector<int> payment_days_;
            std::vector<double> interest_payments_;
            std::vector<double> scheduled_principal_;
            std::vector<double> prepayments_;
            std::vector<double> defaults_;
            std::vector<double> outstanding_balance_;
    };
}