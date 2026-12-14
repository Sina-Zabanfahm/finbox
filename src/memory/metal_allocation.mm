#include <memory/allocation.hpp>
#include <errors/errors.hpp>
#import <Metal/Metal.h>

#include <cstring>
#include <memory>
#include <new>
#include <span>
#include <stdexcept>

namespace finbox::memory{

    class MetalAllocation final : public Allocation{
        public:
            MetalAllocation(std::size_t bytes): bytes_(bytes){
                @autoreleasepool{
                    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
                    require_condition(device != nil, "No Metal GPU detected");
                    require_condition(bytes_ <= device.maxBufferLength, "Allocation exceeds Metal's Maximum buffer size");
                    
                    if(bytes_ == 0){
                        return;
                    }
                    buffer_ = [device
                    newBufferWithLength:bytes_
                    options:MTLResourceStorageModeShared];
                    require_condition(buffer_ != nil, "bad allocation, allocation failed");

                }
                
            }

            ~MetalAllocation() override = default;

            MetalAllocation(const MetalAllocation&) = delete;
            MetalAllocation& operator=(const MetalAllocation&) = delete;

            Device device() const noexcept override {
                return Device::Metal;
            }

            std::size_t size_bytes() const noexcept override {
                return bytes_;
            }

            void* native_handle() const noexcept override{ 
                return (__bridge void*)buffer_;
            }

            void write(
                std::span<const std::byte> source,
                std::size_t offset = 0
            ) override {
                check_range(offset, source.size());

                if (source.empty()) {
                    return;
                }

                auto* destination =
                    static_cast<std::byte*>(buffer_.contents);

                std::memmove(
                    destination + offset,
                    source.data(),
                    source.size()
                );
            }

            void read(
                std::span<std::byte> destination,
                std::size_t offset
            ) const override{
                check_range(offset, destination.size());

                if(destination.empty()){
                    return;
                }

                const auto* source = static_cast<const std::byte*>(buffer_.contents);

                std::memmove(
                    destination.data(),
                    source + offset,
                    destination.size()
                );
            }

            
            std::unique_ptr<Allocation> clone() const override {
                // Create a separate allocation on the same Metal device.
                auto copy = std::unique_ptr<MetalAllocation>(
                    new MetalAllocation(bytes_, buffer_)
                );

                if (bytes_ != 0) {
                    // The allocations are separate, so memcpy is appropriate.
                    // This copies the contents, not merely the Metal handle.
                    std::memcpy(
                        copy->buffer_.contents,
                        buffer_.contents,
                        bytes_
                    );
                }

                return copy;
            }
            MetalAllocation(std::size_t bytes, id<MTLBuffer> original)
            : bytes_(bytes) {
            if (bytes_ == 0) {
                return;
            }

            @autoreleasepool {
                buffer_ = [original.device
                    newBufferWithLength:bytes_
                    options:MTLResourceStorageModeShared];

                if (!buffer_) {
                    throw std::bad_alloc();
                }
            }
        }
                
        private:
            void check_range(std::size_t offset, std::size_t count) const {
                require_condition(
                    offset <= bytes_ && count <= bytes_ - offset,
                    "Transfer exceeds allocation size"
                );
            }

            std::size_t bytes_;
            id<MTLBuffer> __strong buffer_ =  nil;
        memory::Device device_type;
    };

    std::unique_ptr<Allocation> make_metal_allocation(std::size_t bytes) {
        return std::make_unique<MetalAllocation>(bytes);
    }
}
