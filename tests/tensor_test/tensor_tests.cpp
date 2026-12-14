
#include "memory/allocation.hpp"
#include <tensor/tensor.hpp>
#include <gtest/gtest.h>
#include <vector>
TEST(TensorTest, Constructor){
    std::vector<int> numbers = {1,2,3};
    ASSERT_NO_THROW(
        finbox::tensor::Tensor<int> tensor(numbers);
    );
}

TEST(TensorTest, ToDevice){
    std::vector<int> numbers = {1,2,3};
    ASSERT_NO_THROW(
        finbox::tensor::Tensor<int> tensor(numbers);
        tensor.to_device((finbox::memory::Device::Metal));
    );
}
