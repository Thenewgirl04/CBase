#pragma once

#include <cstdint>
#include <cstddef>
#include <vector>
#include <span>
#include <stdexcept>

#include "../data_models/models.hpp"
#include "../constants.hpp"
#include "binary_utils.hpp"
#include "checksum.hpp"

namespace RecordCodec 
{
    inline void validateRecord(const Record& record)
    {
        if (record.type != RecordType::PUT && 
            record.type != RecordType::DELETE)
            {
                throw std::invalid_argument("Invalid record type");
            }

        if (record.key.empty())
        {
            throw std::invalid_argument("Key cannot be empty");
        }

        if (record.key.size() > MAX_KEY_SIZE)
        {
            throw std::invalid_argument("Key size is too large");
        }

        if (record.value.size() > MAX_VALUE_SIZE)
        {
            throw std::invalid_argument("Value size is too large");
        }

        if (record.type== RecordType::DELETE && !record.value.empty() )
        {
            throw std::invalid_argument("Delete records cannot have a value");
        } 

    }

    inline std::vector<std::byte> encode(const Record& record)
    {
        validateRecord(record);
        std::size_t totalSize{
            RECORD_HEADER_SIZE + record.key.size() + record.value.size()
        };
        std::vector<std::byte> buffer{};
        buffer.reserve(totalSize);
        encodeUint32(buffer, 0);

        buffer.push_back(static_cast<std::byte>(record.type));
        encodeUint32(buffer, static_cast<std::uint32_t>(record.key.size()));
        encodeUint32(buffer, static_cast<std::uint32_t>(record.value.size()));

        for (char c : record.key)
        {
            buffer.push_back(static_cast<std::byte>(c));

        }

        for (char c : record.value)
        {
            buffer.push_back(static_cast<std::byte>(c));

        }

        std::span<const std::byte> recordBytes{buffer};
        auto checksumData = recordBytes.subspan(4);
        std::uint32_t checksum{
            calculateCRC32(checksumData)
        };

        for (std::size_t i{0}; i < 4; ++i)
        {
            buffer[i] = static_cast<std::byte> (
                (checksum >> (i * 8)) & 0xFF
            );
            
        }

        return buffer;


    }

    inline void validateHeader (const RecordHeader& header)
    {
        if ((header.type != RecordType::PUT) &&  
        (header.type != RecordType::DELETE))
        {
            throw std::runtime_error("Record Type Invalid");
        }

        if (header.keySize == 0)
        {
            throw std::runtime_error("Key cannot be empty");
        }

        if (header.keySize > MAX_KEY_SIZE) {
            throw std::runtime_error("Key Size is too large");
        }

        if (header.valueSize > MAX_VALUE_SIZE) {
            throw std::runtime_error("Value Size is too large");
        }

        if (header.type== RecordType::DELETE && header.valueSize != 0 )
        {
            throw std::runtime_error("Delete records cannot have a value");
        } 

    }

    inline Record decode(std::span<const std::byte> buffer)
    {
        if (buffer.size() < RECORD_HEADER_SIZE)
        {
            throw std::runtime_error("Incomplete record header");
        }

        RecordHeader header{};
        header.checksum = decodeUint32(buffer, 0);
        header.type = static_cast<RecordType>(
            std::to_integer<std::uint8_t>(buffer[4])
        );
        header.keySize = decodeUint32(buffer, 5);
        header.valueSize = decodeUint32(buffer, 9);

        validateHeader(header);

        std::size_t expectedSize{
            RECORD_HEADER_SIZE + header.keySize + header.valueSize
        };

        if (expectedSize != buffer.size())
        {
            throw std::runtime_error("Record Size mismatch");
        }

        auto checksumData = buffer.subspan(4);
        std::uint32_t checksum{
            calculateCRC32(checksumData)
        };

        if (checksum != header.checksum) {
            throw std::runtime_error("Record checksum mismatch");
        }

        std::size_t keyOffset{RECORD_HEADER_SIZE};
        std::size_t valueOffset{keyOffset + header.keySize};

        auto keyBytes = buffer.subspan(keyOffset, header.keySize);
        auto valueBytes = buffer.subspan(valueOffset, header.valueSize);

        std::string key{};
        key.reserve(header.keySize);

        for (std::byte b : keyBytes)
        {
            key.push_back(std::to_integer<char>(b));
        }

        std::string value{};
        value.reserve(header.valueSize);

        for (std::byte b : valueBytes)
        {
            value.push_back(std::to_integer<char>(b));
        }

        return Record{header.type, key, value};

    }

    static std::uint32_t getRecordSize(
        std::span<const std::byte> header)
        {

        if (header.size() != RECORD_HEADER_SIZE) {
            throw std::runtime_error("Wrong header size");
        }
        std::uint32_t keySize = decodeUint32(header, 5);
        std::uint32_t valueSize = decodeUint32(header, 9);
        if (keySize == 0 ||
        keySize > MAX_KEY_SIZE ||
        valueSize > MAX_VALUE_SIZE)
        {
            throw std::runtime_error("Invalid record size");
        }

        return RECORD_HEADER_SIZE + keySize + valueSize;
        }
}