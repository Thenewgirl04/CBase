#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <span>
#include <stdexcept>

inline void encodeUint32(
    std::vector<std::byte>& buffer,
    std::uint32_t number
)
{
    for (int i{0}; i < 4; ++i){

    std::uint32_t extracted((number >>(i * 8)) & 0xFF);
    std::byte extractedByte{
        static_cast<std::byte>(extracted)
    };

    buffer.push_back(extractedByte);

}
}

inline std::uint32_t decodeUint32(
    std::span<const std::byte> buffer,
    std::size_t offset
)
{
    std::uint32_t result{};
    if (offset > buffer.size() || buffer.size() - offset < 4)
        {
            throw std::out_of_range("Not enough bytes to decode integer");
        }

    for (std::size_t i{0}; i < 4; ++i) {

        std::byte extracted{buffer[offset + i]};
        std::uint32_t extractedInt{
        std::to_integer<std::uint32_t>(extracted)
        };
        result |= extractedInt << (i * 8);
   
    }

    return result;
}