#import <Metal/Metal.h>

#include "time/day_counter.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace finbox::time {

tensor::Tensor<float> year_fraction_metal_float(
    const tensor::Tensor<int>& dates,
    DayCountConvention convention,
    const char* kernel_path,
    std::optional<int> reference_day
) {
    require_condition(
        dates.get_device() == memory::Device::Metal,
        "Dates must already be on Metal"
    );
    require_condition(dates.size() >= 1, "At least one date is required");
    require_condition(kernel_path != nullptr, "Kernel path is required");
    require_condition(
        dates.size() <= std::numeric_limits<uint32_t>::max(),
        "Too many periods"
    );

    float basis;

    switch (convention) {
        case DayCountConvention::Actual360:
            basis = 360.0f;
            break;

        case DayCountConvention::Actual365Fixed:
            basis = 365.0f;
            break;

        case DayCountConvention::ThirtyE360:
            basis = 360.0f;
            break;
        default:
            throw std::invalid_argument(
                "Unsupported day-count convention"
            );
    }

    @autoreleasepool {
        // Recover the Metal buffer owned by the input Tensor.
        id<MTLBuffer> input =
            (__bridge id<MTLBuffer>)dates.native_handle();

        id<MTLDevice> device = input.device;

        // Read the kernel source from the .metal file.
        NSError* error = nil;

        NSString* source = [NSString
            stringWithContentsOfFile:
                [NSString stringWithUTF8String:kernel_path]
            encoding:NSUTF8StringEncoding
            error:&error];

        if (!source) {
            throw std::runtime_error("Cannot read Metal kernel file");
        }

        // Compile the kernel into a library.
        id<MTLLibrary> library = [device
            newLibraryWithSource:source
            options:nil
            error:&error];

        if (!library) {
            throw std::runtime_error(
                error.localizedDescription.UTF8String
            );
        }

        id<MTLFunction> function =
            [library newFunctionWithName:@"actual_year_fractions"];

        require_condition(function != nil, "Kernel function was not found");

        // A pipeline is the compiled configuration used to run this kernel.
        id<MTLComputePipelineState> pipeline = [device
            newComputePipelineStateWithFunction:function
            error:&error];

        if (!pipeline) {
            throw std::runtime_error(
                error.localizedDescription.UTF8String
            );
        }

        const uint32_t count =
            static_cast<uint32_t>(dates.size());

        // Use your existing allocation mechanism for the output.
        tensor::Tensor<float> output(count);
        output.to_device(memory::Device::Metal);

        id<MTLBuffer> result =
            (__bridge id<MTLBuffer>)output.native_handle();

        require_condition(
            result.device == device,
            "Input and output must use the same Metal device"
        );

        id<MTLCommandQueue> queue = [device newCommandQueue];
        require_condition(queue != nil, "Cannot create command queue");

        id<MTLCommandBuffer> command = [queue commandBuffer];
        require_condition(command != nil, "Cannot create command buffer");

        id<MTLComputeCommandEncoder> encoder =
            [command computeCommandEncoder];

        require_condition(encoder != nil, "Cannot create compute encoder");

        [encoder setComputePipelineState:pipeline];

        // Match the buffer indices declared in the kernel.
        [encoder setBuffer:input offset:0 atIndex:0];
        [encoder setBuffer:result offset:0 atIndex:1];
        [encoder setBytes:&count length:sizeof(count) atIndex:2];
        [encoder setBytes:&basis length:sizeof(basis) atIndex:3];

        const int reference = reference_day.value_or(0);
        const uint32_t use_reference = reference_day.has_value();
        const uint32_t thirty_e = convention == DayCountConvention::ThirtyE360;
        [encoder setBytes:&reference length:sizeof(reference) atIndex:4];
        [encoder setBytes:&use_reference length:sizeof(use_reference) atIndex:5];
        [encoder setBytes:&thirty_e length:sizeof(thirty_e) atIndex:6];

        // Launch one GPU thread per period.
        [encoder dispatchThreads:MTLSizeMake(count, 1, 1)
            threadsPerThreadgroup:
                MTLSizeMake(pipeline.threadExecutionWidth, 1, 1)];

        [encoder endEncoding];
        [command commit];
        [command waitUntilCompleted];

        if (command.status != MTLCommandBufferStatusCompleted) {
            throw std::runtime_error("Metal year-fraction calculation failed");
        }

        // The returned tensor's data remains on the GPU.
        return output;
    }
}

} // namespace finbox::time