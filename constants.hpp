#pragma once
#include <cstdint>
#include <cstddef>

inline constexpr std::size_t RECORD_HEADER_SIZE {13};
inline constexpr std::uint32_t  MAX_KEY_SIZE {1024};
inline constexpr std::uint32_t  MAX_VALUE_SIZE {16 * 1024 * 1024};
inline constexpr std::uint64_t  DEFAULT_SEGMENT_SIZE{64ULL * 1024 * 1024};

