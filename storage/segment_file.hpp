#pragma once

#include <filesystem>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <system_error>
#include <sys/stat.h>
#include <cstdint>
#include <stdexcept>
#include <unistd.h>
#include <span>


class SegmentFile
{
private:
    int m_fd{-1};

public:
    explicit SegmentFile(const std::filesystem::path& path)
    {
        m_fd = ::open(
        path.c_str(),
        O_RDWR | O_CREAT | O_APPEND | O_CLOEXEC,
        0600
    );
    if (m_fd == -1)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "Failed to open segment file"
        );
    }
    }
    std::uint64_t size() const
    {
        struct stat fileInfo{};
        int result{::fstat(m_fd, &fileInfo)};

        if (result == -1) {
            throw std::system_error(
                errno,
                std::generic_category(),
                "Failed to load file stats"
            );

        }

        return static_cast<std::uint64_t>(fileInfo.st_size);
    }

    std::uint64_t append(std::span<const std::byte> data)
    {
        std::uint64_t offset{size()};
        std::size_t totalWritten{0};

    while (totalWritten < data.size()) 
    {
       ssize_t bytesWritten{
        ::write(
            m_fd,
            data.data() + totalWritten,
            data.size() - totalWritten
        )
        };
        if (bytesWritten == -1)
        {
            if (errno == EINTR)
            {
                continue;
            }

            throw std::system_error(
                errno,
                std::generic_category(),
                "Failed to write to segment file"
            );
        }
        if (bytesWritten == 0)
        {
            throw std::runtime_error("No bytes written");
        }
        totalWritten +=static_cast<std::size_t>(bytesWritten);
    
    }
    return offset;
}

    std::vector<std::byte> read(
        std::uint64_t offset,
        std::size_t length
    ) const
    {
        std::uint64_t fileSize{size()};

        if (offset > fileSize || length > fileSize - offset)
        {
            throw std::out_of_range("Read exceeds segment file bounds");
        }
        std::vector<std::byte> buffer(length);
        std::size_t totalRead{0};

        while (totalRead < length)
        {
            ssize_t bytesRead{
                ::pread(m_fd, buffer.data() + totalRead, length - totalRead, static_cast<off_t>(offset + totalRead))
            };
             if (bytesRead == -1)
        {
            if (errno == EINTR)
            {
                continue;
            }

            throw std::system_error(
                errno,
                std::generic_category(),
                "Failed to read from segment file"
            );
        }
        if (bytesRead== 0)
        {
            throw std::runtime_error("Unexpectedly reached end of file ");
        }
        totalRead += static_cast<std::size_t>(bytesRead);
        }

        return buffer;
    }

    void truncate(std::uint64_t newSize)
    {
        if (newSize > size()) {
                throw std::runtime_error(
                "Cannot truncate beyond current file size"
            );
        }

        while (::ftruncate(m_fd, static_cast<off_t>(newSize)) == -1){
        if (errno = EINTR) {
            continue;
        }
            throw std::system_error(
                errno,
                std::generic_category(),
                "Failed to truncate file"
            );
        }
    }
    
    void sync()
    {
        while (::fsync(m_fd) == -1) 
        {
            if (errno == EINTR)
            {
                continue;
            }

            throw std::system_error(
                errno,
                std::generic_category(),
                "Failed to sync to disk"
            );

        }
    
    }

    ~SegmentFile()
    {
        if (m_fd >= 0)
        {
            ::close(m_fd);
        }
    }

    SegmentFile(const SegmentFile&) = delete;
    SegmentFile& operator=(const SegmentFile&) = delete;

};