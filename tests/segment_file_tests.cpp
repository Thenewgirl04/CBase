#include <iostream>
#include <cassert>
#include <filesystem>
#include <vector>
#include <cstddef>
#include <type_traits>
#include <cstdlib>
#include <span>

#include "../storage/segment_file.hpp"

namespace fs = std::filesystem;

// Verify that file descriptor ownership cannot be copied.
static_assert(!std::is_copy_constructible_v<SegmentFile>);
static_assert(!std::is_copy_assignable_v<SegmentFile>);

void testEmptyFile(const fs::path& directory)
{
    SegmentFile segment{directory / "empty.log"};

    assert(segment.size() == 0);

    std::cout << "[PASS] testEmptyFile\n";
}

void testAppend(const fs::path& directory)
{
    SegmentFile segment{directory / "append.log"};

    std::vector<std::byte> data{
        std::byte{0x41},
        std::byte{0x42},
        std::byte{0x43}
    };

    auto offset = segment.append(data);

    assert(offset == 0);
    assert(segment.size() == 3);

    std::cout << "[PASS] testAppend\n";
}

void testMultipleAppends(const fs::path& directory)
{
    SegmentFile segment{directory / "multiple.log"};

    std::vector<std::byte> data{
        std::byte{0x41},
        std::byte{0x42},
        std::byte{0x43}
    };

    auto firstOffset = segment.append(data);
    auto secondOffset = segment.append(data);
    auto thirdOffset = segment.append(data);

    assert(firstOffset == 0);
    assert(secondOffset == 3);
    assert(thirdOffset == 6);
    assert(segment.size() == 9);

    std::cout << "[PASS] testMultipleAppends\n";
}

void testRead(const fs::path& directory)
{
    SegmentFile segment{directory / "read.log"};

    std::vector<std::byte> original{
        std::byte{0x00},
        std::byte{0xAB},
        std::byte{0xFF},
        std::byte{0x12}
    };

    auto offset = segment.append(original);
    auto retrieved = segment.read(offset, original.size());

    assert(original == retrieved);

    std::cout << "[PASS] testRead\n";
}

void testPartialRead(const fs::path& directory)
{
    SegmentFile segment{directory / "partial.log"};

    std::vector<std::byte> data{
        std::byte{0x41},
        std::byte{0x42},
        std::byte{0x43},
        std::byte{0x44},
        std::byte{0x45}
    };

    auto offset = segment.append(data);

    auto retrieved = segment.read(offset + 1, 3);

    std::vector<std::byte> expected{
        std::byte{0x42},
        std::byte{0x43},
        std::byte{0x44}
    };

    assert(retrieved == expected);

    std::cout << "[PASS] testPartialRead\n";
}

void expectOutOfRange(
    const SegmentFile& segment,
    std::uint64_t offset,
    std::size_t length
)
{
    bool exceptionThrown{false};

    try
    {
        segment.read(offset, length);
    }
    catch (const std::out_of_range&)
    {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
}

void testOutOfBoundsRead(const fs::path& directory)
{
    SegmentFile segment{directory / "bounds.log"};

    std::vector<std::byte> data(5);

    segment.append(data);

    expectOutOfRange(segment, 10, 1);
    expectOutOfRange(segment, 0, 10);
    expectOutOfRange(segment, 3, 5);
    expectOutOfRange(segment, 5, 1);

    std::cout << "[PASS] testOutOfBoundsRead\n";
}

void testEmptyAppend(const fs::path& directory)
{
    SegmentFile segment{directory / "empty_append.log"};

    std::vector<std::byte> data(3);
    std::vector<std::byte> empty{};

    segment.append(data);

    auto offset = segment.append(empty);

    assert(offset == 3);
    assert(segment.size() == 3);

    std::cout << "[PASS] testEmptyAppend\n";
}

void testEmptyRead(const fs::path& directory)
{
    SegmentFile segment{directory / "empty_read.log"};

    std::vector<std::byte> data(3);

    segment.append(data);

    auto retrieved = segment.read(3, 0);

    assert(retrieved.empty());

    std::cout << "[PASS] testEmptyRead\n";
}

void testPersistence(const fs::path& directory)
{
    fs::path path{directory / "persistence.log"};

    std::vector<std::byte> original{
        std::byte{0x41},
        std::byte{0x42},
        std::byte{0x43}
    };

    {
        SegmentFile segment{path};

        segment.append(original);
        segment.sync();
    }

    // The first SegmentFile object has been destroyed.

    {
        SegmentFile segment{path};

        assert(segment.size() == original.size());

        auto retrieved = segment.read(0, original.size());

        assert(retrieved == original);

        auto offset = segment.append(original);

        assert(offset == 3);
        assert(segment.size() == 6);
    }

    std::cout << "[PASS] testPersistence\n";
}

void testInvalidPath(const fs::path& directory)
{
    bool exceptionThrown{false};

    try
    {
        SegmentFile segment{
            directory / "nonexistent_directory" / "file.log"
        };
    }
    catch (const std::system_error&)
    {
        exceptionThrown = true;
    }

    assert(exceptionThrown);

    std::cout << "[PASS] testInvalidPath\n";
}

void testTruncate()
{
    std::string pattern{
        (std::filesystem::temp_directory_path() /
         "cbase-truncate-XXXXXX").string()
    };

    if (::mkdtemp(pattern.data()) == nullptr)
    {
        throw std::runtime_error(
            "Failed to create test directory"
        );
    }

    std::filesystem::path directory{pattern};
    auto path = directory / "test.log";

    {
        SegmentFile segment{path};

        std::vector<std::byte> data{
            std::byte{1},
            std::byte{2},
            std::byte{3},
            std::byte{4},
            std::byte{5}
        };

        segment.append(data);

        // Test shrinking
        segment.truncate(3);
        assert(segment.size() == 3);

        // Verify that the remaining bytes are preserved
        std::vector<std::byte> expected{
            std::byte{1},
            std::byte{2},
            std::byte{3}
        };

        assert(segment.read(0, 3) == expected);

        // Test appending after truncation
        std::vector<std::byte> newData{
            std::byte{6},
            std::byte{7}
        };

        std::uint64_t offset{segment.append(newData)};

        assert(offset == 3);
        assert(segment.size() == 5);
        assert(segment.read(3, 2) == newData);

        // Test rejecting extension
        bool threw{false};

        try
        {
            segment.truncate(10);
        }
        catch (const std::runtime_error&)
        {
            threw = true;
        }

        assert(threw);
        assert(segment.size() == 5);

        // Test truncating to zero
        segment.truncate(0);
        assert(segment.size() == 0);
    }

    std::filesystem::remove_all(directory);

    std::cout << "[PASS] testTruncate\n";
}


int main()
{
    std::string pattern{
        (fs::temp_directory_path() / "cbase_tests_XXXXXX").string()
    };

    char* createdDirectory{::mkdtemp(pattern.data())};

    if (createdDirectory == nullptr)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "Failed to create temporary test directory"
        );
    }

    fs::path directory{createdDirectory};

    testEmptyFile(directory);
    testAppend(directory);
    testMultipleAppends(directory);
    testRead(directory);
    testPartialRead(directory);
    testOutOfBoundsRead(directory);
    testEmptyAppend(directory);
    testEmptyRead(directory);
    testPersistence(directory);
    testInvalidPath(directory);
    testTruncate();

    fs::remove_all(directory);

    std::cout << "\nAll SegmentFile tests passed!\n";

    return 0;
}