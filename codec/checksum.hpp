#pragma once

#include <cstdint>
#include <cstddef>
#include <span>
#include <zlib.h>

inline std::uint32_t calculateCRC32(
    std::span<const std::byte> buffer
)
{
    uLong crc{crc32_z(0L, Z_NULL, 0)};

    crc = crc32_z(
        crc,
        reinterpret_cast<const Bytef*>(buffer.data()),
        buffer.size()
    );

    return static_cast<std::uint32_t>(crc);
}