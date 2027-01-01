#pragma once
#include <iostream>
#include "index/keydir.hpp"
#include "storage/segment_file.hpp"
#include "data_models/models.hpp"
#include <filesystem>
#include "codec/record_codec.hpp"
#include <map>
#include <charconv>
#include <limits>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <system_error>

class Database{
    private:
        DatabaseConfig m_config;
        KeyDir m_keydir;
        std::uint32_t m_activeSegmentId{0};
        std::map<std::uint32_t, SegmentFile> m_segments;
        bool m_compactionFailed{false};

        std::filesystem::path segmentPath(
            std::uint32_t segmentId) const
        {
            std::string name{std::to_string(segmentId)};

            if (name.size() < 6)
            {
                name.insert(0, 6 - name.size(), '0');
            }

            return m_config.directory / (name + ".log");
        }

        SegmentFile& activeSegment() {
            return m_segments.at(m_activeSegmentId);
        }
        void openSegments()
        {
            std::filesystem::create_directories(m_config.directory);
            for (const auto& entry :
                std::filesystem::directory_iterator(m_config.directory))
            {
                if (entry.path().extension() != ".log"){
                    continue;
                }

                if (!entry.is_regular_file())
                {
                    throw std::runtime_error("Invalid segment file");
                }

                std::string name{entry.path().stem().string()};
                std::uint32_t segmentId{};

                auto [ptr, ec] = std::from_chars(
                    name.data(),
                    name.data() + name.size(),
                    segmentId
                );
                if (ec != std::errc{} ||
                    ptr != name.data() + name.size())
                {
                    throw std::runtime_error("Invalid segment ID");
                }

                if (entry.path().filename() !=
                    segmentPath(segmentId).filename())
                {
                    throw std::runtime_error("Invalid segment filename");
                }

                m_segments.try_emplace(segmentId, entry.path());
            }

            if (m_segments.empty())
            {
                if (!std::filesystem::is_empty(m_config.directory))
                {
                    throw std::runtime_error(
                        "Database directory contains no valid segments"
                    );
                }

                m_segments.try_emplace(0, segmentPath(0));
            }

            m_activeSegmentId = m_segments.rbegin()->first;
        }

        void replaySegment(std::uint32_t segmentId,
                            SegmentFile& segment)
        {
        std::uint64_t offset{0};
        std::uint64_t fileSize{segment.size()};

        while (offset < fileSize) {
            if (fileSize - offset < RECORD_HEADER_SIZE) {
                if (segmentId != m_activeSegmentId)
                {
                    throw std::runtime_error(
                        "Incomplete record in inactive segment"
                    );
                }
                segment.truncate(offset);
                segment.sync();
                break;
            }

            std::vector<std::byte> header = segment.read(offset,RECORD_HEADER_SIZE);
            std::uint32_t recordSize = RecordCodec::getRecordSize(header);
            if (fileSize - offset < recordSize) {
                if (segmentId != m_activeSegmentId)
                {
                    throw std::runtime_error(
                        "Incomplete record in inactive segment"
                    );
                }
                segment.truncate(offset);
                segment.sync();
                break;
            }
            std::vector<std::byte> encodedRecord = segment.read(offset,recordSize);
            Record decodedRecord = RecordCodec::decode(encodedRecord);
            if (decodedRecord.type == RecordType::PUT){
                RecordLocation recordLocation{offset, segmentId, recordSize};
                m_keydir.upsert(decodedRecord.key, recordLocation);
            } else if (decodedRecord.type == RecordType::DELETE){
                m_keydir.remove(decodedRecord.key);
            }
            offset += recordSize;
            }
        }   

        void replayLog()
        {
            for (auto& [segmentId, segment] : m_segments)
            {
                replaySegment(segmentId, segment);
            }
        }

        void rotateSegment()
        {
            if (m_activeSegmentId ==
                std::numeric_limits<std::uint32_t>::max())
            {
                throw std::runtime_error("Segment ID limit reached");
            }

            activeSegment().sync();
            std::uint32_t nextId{ m_activeSegmentId + 1};
            std::filesystem::path path{segmentPath(nextId)};
            auto [it, inserted] = m_segments.try_emplace(nextId, path);
            if (!inserted)
            {
                throw std::runtime_error("Segment already exists in map");
            }
            m_activeSegmentId = nextId;

        }

        void rotateIfNeeded(std::size_t recordSize)
        {
            std::uint64_t currentSize{activeSegment().size()};
            std::uint64_t limit{m_config.maxSegmentSize};

            if (currentSize == 0)
            {
                return;
            }

            if (currentSize >= limit ||
                recordSize > limit - currentSize)
            {
                rotateSegment();
            }
        }

        void syncDatabaseDirectory()
        {
            int fd{
                ::open(
                    m_config.directory.c_str(),
                    O_RDONLY | O_DIRECTORY | O_CLOEXEC
                )
            };

            if (fd == -1)
            {
                throw std::system_error(
                    errno,
                    std::generic_category(),
                    "Failed to open database directory"
                );
            }

            while (::fsync(fd) == -1)
            {
                if (errno == EINTR)
                {
                    continue;
                }

                int error{errno};

                ::close(fd);

                throw std::system_error(
                    error,
                    std::generic_category(),
                    "Failed to sync database directory"
                );
            }

            ::close(fd);
        }
        
        void ensureUsable() const
        {
            if (m_compactionFailed)
            {
                throw std::runtime_error(
                    "Compaction failed. Reopen the database."
                );
            }
        }

    public:
        explicit Database(const DatabaseConfig& config)
            :m_config{config}
        {
            openSegments();
            replayLog();
        }

        void put(const std::string& key,
                const std::string& value)
        {
            ensureUsable();
            Record record{RecordType::PUT, key, value};

            auto encoded = RecordCodec::encode(record);
            rotateIfNeeded(encoded.size());
            std::uint64_t offset{activeSegment().append(encoded)};
            if (m_config.durabilityMode == DurabilityMode::SYNCHRONOUS)
            {
                activeSegment().sync();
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
                ensureUsable();
                std::optional<RecordLocation> keyLocation = m_keydir.get(key);
                if (!keyLocation) 
                {
                    return std::nullopt;
                }
                const SegmentFile& segment =
                    m_segments.at(keyLocation->segmentId);

                std::vector<std::byte> encodedBytes = segment.read(keyLocation->offset, keyLocation->recordSize);
                Record decoded = RecordCodec::decode(encodedBytes);
                if (decoded.type != RecordType::PUT)
                {
                    throw std::runtime_error("Record is not a PUT record");
                }
                return decoded.value;

            }
        
        bool remove(const std::string& key)
        {
            ensureUsable();
            if (!m_keydir.contains(key)){
                return false;
            }

            Record record{RecordType::DELETE,key, ""};
            auto encoded = RecordCodec::encode(record);
            rotateIfNeeded(encoded.size());
            activeSegment().append(encoded);
            if (m_config.durabilityMode == DurabilityMode::SYNCHRONOUS)
            {
                activeSegment().sync();
            }
            m_keydir.remove(key);
            return true;
        }
        void compact()
        {
            ensureUsable();

         
            if (m_segments.size() == 1 &&
                activeSegment().size() == 0)
            {
                return;
            }

            try
            {

                std::vector<std::uint32_t> oldSegmentIds;

                for (const auto& [id, segment] : m_segments)
                {
                    oldSegmentIds.push_back(id);
                }

                KeyDir newKeyDir;

                rotateSegment();

                for (const auto& [key, location] : m_keydir.entries())
                {
                    const SegmentFile& sourceSegment =
                        m_segments.at(location.segmentId);

                    std::vector<std::byte> encoded =
                        sourceSegment.read(
                            location.offset,
                            location.recordSize
                        );

                    Record decoded = RecordCodec::decode(encoded);

                    if (decoded.type != RecordType::PUT ||
                        decoded.key != key)
                    {
                        throw std::runtime_error(
                            "Invalid live record during compaction"
                        );
                    }

                    rotateIfNeeded(encoded.size());

                    std::uint64_t offset{
                        activeSegment().append(encoded)
                    };

                    RecordLocation newLocation{
                        offset,
                        m_activeSegmentId,
                        static_cast<std::uint32_t>(encoded.size())
                    };

                    newKeyDir.upsert(key, newLocation);
                }

                activeSegment().sync();
                syncDatabaseDirectory();

                m_keydir.swap(newKeyDir);

                for (std::uint32_t id : oldSegmentIds)
                {
                    if (!std::filesystem::remove(segmentPath(id)))
                    {
                        throw std::runtime_error(
                            "Failed to remove obsolete segment"
                        );
                    }

                    m_segments.erase(id);

                    syncDatabaseDirectory();
                }
            }
            catch (...)
            {
                m_compactionFailed = true;
                throw;
            }
        }
};