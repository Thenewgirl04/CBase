#pragma once
#include <cstdint>
#include <string>
#include <filesystem>
#include "../constants.hpp"

enum class RecordType : std::uint8_t
{
    PUT = 1,
    DELETE = 2,

};

enum class DurabilityMode {
    SYNCHRONOUS,
    BUFFERED,
};

struct Record {
    RecordType type{RecordType::PUT};
    std::string key{};
    std::string value{};
};

struct RecordHeader {
    std::uint32_t checksum{};
    RecordType type{RecordType::PUT};
    std::uint32_t keySize{};
    std::uint32_t valueSize{};
};

struct RecordLocation {
    std::uint64_t offset{};
    std::uint32_t segmentId{};
    std::uint32_t recordSize{};
};

struct DatabaseConfig {
    std::filesystem::path directory{"./data"};
    std::uint64_t maxSegmentSize{DEFAULT_SEGMENT_SIZE};
    DurabilityMode durabilityMode{DurabilityMode::SYNCHRONOUS};

};
