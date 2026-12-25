
#include "errors/errors.hpp"
#include "memory/allocation.hpp"
#include <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include "rates/discount_factors_metal.hpp"
#include "tensor/tensor.hpp"

#include <cstdint>
#include <format>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>


namespace finbox::engine {
    finbox::tensor::Tensor<float> calculate_discount_factors_metal(
        const finbox::tensor::Tensor<float>& rates,
        const finbox::tensor::Tensor<float>& year_fractions,
        finbox::engine::DiscountType discount_type,
        std::optional<int> frequency,
    const char* kernel_path
    )  {

        require_condition(
            year_fractions.get_device() == rates.get_device() &&  rates.get_device() == memory::Device::Metal,
            "All inputs must be on Metal"
        );

        require_condition(
            year_fractions.size() == rates.size(),
            "Rates and year_fractions must have the same size"
        );

        require_condition(rates.size() <= std::numeric_limits<uint32_t>::max(),
        "too many data points: discount factors");

        require_condition(
        kernel_path != nullptr,"Kernel path is not provided"
        );

        require_condition(
            discount_type != DiscountType::Compounding ||
            (frequency && *frequency > 0),
            "Compounding requires a positive value for frequency"
        );

        const char* function_name = nullptr;

        switch(discount_type){
            case DiscountType::Compounding:
                function_name = "compounding_discount_factor";
                break;

            case DiscountType::Simple:
                function_name = "simple_discount_factor";
                break;
            
            case DiscountType::Continuous:
                function_name = "continuous_discount_factor";
                break;

            default:
                throw std::runtime_error("Unsupported disounting method");
        }
        

        const uint32_t count =  static_cast<uint32_t>(rates.size());

        if(count == 0 ){
            tensor::Tensor<float> output(0);
            output.to_device(memory::Device::Metal);
            return output ;
        }

        @autoreleasepool{
            id<MTLBuffer> rates_buffer = 
            (__bridge id<MTLBuffer>) rates.native_handle();

            id<MTLBuffer> year_fractions_buffer = 
            (__bridge id<MTLBuffer>) year_fractions.native_handle();

            require_condition(
                rates_buffer != nil && year_fractions_buffer != nil,
                "Missing Metal input buffer"
            );

            id<MTLDevice> device = rates_buffer.device;

            //Unnecessary check for now, currently we are assigning to a single GPU.
            require_condition(
                year_fractions_buffer.device == device,
                "both year_fraction and rates must be on the same metal device"
            );

            NSError* error = nil;

            NSString* source = [
                NSString stringWithContentsOfFile:
                [NSString stringWithUTF8String: kernel_path] 
                encoding: NSUTF8StringEncoding error: &error
            ];

            require_condition(source != nil,
            std::format("Cannot read the source kernel file {}", kernel_path));

            MTLCompileOptions* options = [MTLCompileOptions new];
            options.mathMode = MTLMathModeSafe;
            id<MTLLibrary> library = [device
            newLibraryWithSource: source
            options:options
            error: &error ];

            require_condition(
                library != nil, 
                std::format("cannot compile {}", kernel_path)
            );

            NSString* name = [NSString stringWithUTF8String: function_name];

            id<MTLFunction> function = [library newFunctionWithName:name];

            require_condition(
                function != nil, 
                std::format("Cannot find the function {} from {}", function_name, kernel_path)
            );

            id<MTLComputePipelineState> pipeline = [device
            newComputePipelineStateWithFunction: function
            error: &error
            ];

            require_condition(
                pipeline!= nil,
                std::format("Cannot create Pipeline {}", error ? error.localizedDescription.UTF8String : "Undefined error")
            );

            tensor::Tensor<float> output(count);
            output.to_device(memory::Device::Metal);

            id<MTLBuffer> output_buffer = 
                (__bridge id<MTLBuffer>)output.native_handle();

            require_condition(
                output_buffer != nil && output_buffer.device == device,
                std::format("output is spawned on a different GPU device.")
            );

            id<MTLCommandQueue> queue = [device newCommandQueue];

            require_condition(queue != nil, 
            std::format("failed to create queue {}", kernel_path));

            id<MTLCommandBuffer> command = [queue commandBuffer];
            require_condition(
                command!=nil,
                std::format("failed to create command buffer {}", kernel_path)
            );

            id<MTLComputeCommandEncoder> encoder = [command computeCommandEncoder];
            require_condition(encoder != nil, "Failed to create compute encoder");


            id<MTLBuffer> invalid = [device newBufferWithLength:sizeof(uint32_t)
                options:MTLResourceStorageModeShared];
            require_condition(invalid != nil, "Failed to allocate validation flag");
            *static_cast<uint32_t*>(invalid.contents) = 0;
            [encoder setBuffer:invalid offset:0 atIndex:3];
            [encoder setComputePipelineState: pipeline];
            [encoder setBuffer: rates_buffer offset:0 atIndex:0];
            [encoder setBuffer: year_fractions_buffer offset:(0) atIndex:(1)];
            [encoder setBuffer:output_buffer offset:(0) atIndex:(2)];

            if(discount_type == DiscountType::Compounding){
                const uint32_t pay_frequency = static_cast<uint32_t>(*frequency);

                [encoder setBytes:&pay_frequency length: sizeof(pay_frequency) atIndex:4];
                [encoder setBytes:&count length:sizeof(count) atIndex:(5)];
            } else {
                [encoder setBytes:&count length:sizeof(count) atIndex:(4)];
            }

            [encoder dispatchThreads:MTLSizeMake(count, 1, 1)
            threadsPerThreadgroup:
                MTLSizeMake(pipeline.threadExecutionWidth, 1, 1)];
            [encoder endEncoding];
            [command commit];
            [command waitUntilCompleted];

            NSLog(@"Thread execution width: %lu",
                 (unsigned long)pipeline.threadExecutionWidth);
            if (command.status != MTLCommandBufferStatusCompleted) {
                throw std::runtime_error("Metal discount calculation failed");
            }

            require_condition(*static_cast<uint32_t*>(invalid.contents) == 0,
                "Invalid rate, year fraction or discount factor");
            return output;
        }
    }  
}