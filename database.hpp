#pragma once
#include <iostream>
#include "index/keydir.hpp"
#include "storage/segment_file.hpp"
#include "data_models/models.hpp"
#include <filesystem>
#include "codec/record_codec.hpp"

class Database{
    private:
        DatabaseConfig m_config;
        KeyDir m_keydir;
        std::uint32_t m_activeSegmentId{0};
        SegmentFile m_activeSegment;

        static std::filesystem::path prepareSegmentPath(
        const std::filesystem::path& directory)
        {
            std::filesystem::create_directories(directory);
            if (!std::filesystem::is_empty(directory))
            {
                throw std::runtime_error("Database directory is not empty");
            }
            return directory / "000000.log";
        }

    public:
        explicit Database(const DatabaseConfig& config)
            :m_config{config},
            m_activeSegment{prepareSegmentPath(m_config.directory)}
        {         
        }

        void put(const std::string& key,
                const std::string& value)
        {
            Record record{RecordType::PUT, key, value};

            auto encoded = RecordCodec::encode(record);
            std::uint64_t offset{m_activeSegment.append(encoded)};
            if (m_config.durabilityMode == DurabilityMode::SYNCHRONOUS)
            {
                m_activeSegment.sync();
            }
            std::uint32_t recordSize{
                static_cast<std::uint32_t>(encoded.size())
            };
            RecordLocation location{offset, m_activeSegmentId, recordSize};
            m_keydir.upsert(key, location);
    
        }

        std::optional<std::string> get(
            const std::string& key) const
            {
                std::optional<RecordLocation> keyLocation = m_keydir.get(key);
                if (!keyLocation) 
                {
                    return std::nullopt;
                }
                std::vector<std::byte> encodedBytes = m_activeSegment.read(keyLocation->offset, keyLocation->recordSize);
                Record decoded = RecordCodec::decode(encodedBytes);
                if (decoded.type != RecordType::PUT)
                {
                    throw std::runtime_error("Record is not a PUT record");
                }
                return decoded.value;

            }
        
        bool remove(const std::string& key)
        {
            if (!m_keydir.contains(key)){
                return false;
            }

            Record record{RecordType::DELETE,key, ""};
            auto encoded = RecordCodec::encode(record);
            m_activeSegment.append(encoded);
            if (m_config.durabilityMode == DurabilityMode::SYNCHRONOUS)
            {
                m_activeSegment.sync();
            }
            m_keydir.remove(key);
            return true;
        }
};