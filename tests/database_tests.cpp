#include <iostream>
#include <cassert>
#include <filesystem>
#include <cstdlib>
#include <stdexcept>

#include "../database.hpp"

namespace fs = std::filesystem;

void testPutGet(Database& db)
{
    db.put("name", "Theresa");

    auto result = db.get("name");

    assert(result.has_value());
    assert(result.value() == "Theresa");
}

void testMissingKey(Database& db)
{
    auto result = db.get("nonexistent");

    assert(!result.has_value());
}

void testOverwrite(Database& db)
{
    db.put("name", "Theresa");
    db.put("name", "Chinwendu");

    auto result = db.get("name");

    assert(result.has_value());
    assert(result.value() == "Chinwendu");
}

void testMultipleKeys(Database& db)
{
    db.put("name", "Theresa");
    db.put("language", "C++");
    db.put("project", "CBase");

    assert(db.get("name").value() == "Theresa");
    assert(db.get("language").value() == "C++");
    assert(db.get("project").value() == "CBase");
}

void testEmptyValue(Database& db)
{
    db.put("empty", "");

    auto result = db.get("empty");

    assert(result.has_value());
    assert(result.value().empty());
}

void testRemove(Database& db)
{
    db.put("name", "Theresa");

    assert(db.remove("name"));
    assert(!db.get("name").has_value());
}

void testRemoveMissingKey(Database& db)
{
    assert(!db.remove("nonexistent"));
}

void testRemoveTwice(Database& db)
{
    db.put("name", "Theresa");

    assert(db.remove("name"));
    assert(!db.remove("name"));
}

void testReinsertAfterRemove(Database& db)
{
    db.put("name", "Theresa");
    assert(db.remove("name"));

    db.put("name", "Chinwendu");

    auto result = db.get("name");

    assert(result.has_value());
    assert(result.value() == "Chinwendu");
}

void runTest(const std::string& name,
             void (*test)(Database&))
{
    std::string pattern{
        (fs::temp_directory_path() /
         "cbase-test-XXXXXX").string()
    };

    if (::mkdtemp(pattern.data()) == nullptr)
    {
        throw std::runtime_error(
            "Failed to create test directory"
        );
    }

    fs::path directory{pattern};

    {
        DatabaseConfig config{};
        config.directory = directory;
        config.durabilityMode =
            DurabilityMode::SYNCHRONOUS;

        Database db{config};

        test(db);
    }

    fs::remove_all(directory);

    std::cout << "[PASS] " << name << '\n';
}

void runReplayTest(const std::string& name,
                   void (*test)(const DatabaseConfig&))
{
    std::string pattern{
        (fs::temp_directory_path() /
         "cbase-replay-XXXXXX").string()
    };

    if (::mkdtemp(pattern.data()) == nullptr)
    {
        throw std::runtime_error(
            "Failed to create test directory"
        );
    }

    fs::path directory{pattern};

    DatabaseConfig config{};
    config.directory = directory;
    config.durabilityMode = DurabilityMode::SYNCHRONOUS;

    test(config);

    fs::remove_all(directory);

    std::cout << "[PASS] " << name << '\n';
}

void testReplayPersistence(const DatabaseConfig& config)
{
    {
        Database db{config};

        db.put("name", "Theresa");
        db.put("language", "C++");
    }

    {
        Database db{config};

        assert(db.get("name").value() == "Theresa");
        assert(db.get("language").value() == "C++");
    }
}

void testReplayOverwrite(const DatabaseConfig& config)
{
    {
        Database db{config};

        db.put("name", "Theresa");
        db.put("name", "Chinwendu");
    }

    {
        Database db{config};

        assert(db.get("name").value() == "Chinwendu");
    }
}

void testReplayDelete(const DatabaseConfig& config)
{
    {
        Database db{config};

        db.put("name", "Theresa");
        db.put("language", "C++");

        assert(db.remove("name"));
    }

    {
        Database db{config};

        assert(!db.get("name").has_value());
        assert(db.get("language").value() == "C++");
    }
}

void testReplayReinsert(const DatabaseConfig& config)
{
    {
        Database db{config};

        db.put("name", "Theresa");
        assert(db.remove("name"));
        db.put("name", "Chinwendu");
    }

    {
        Database db{config};

        assert(db.get("name").value() == "Chinwendu");
    }
}

void testAppendAfterReopen(const DatabaseConfig& config)
{
    {
        Database db{config};

        db.put("name", "Theresa");
    }

    {
        Database db{config};

        db.put("language", "C++");
    }

    {
        Database db{config};

        assert(db.get("name").value() == "Theresa");
        assert(db.get("language").value() == "C++");
    }
}

void testReplayDoesNotAppend(const DatabaseConfig& config)
{
    {
        Database db{config};

        db.put("name", "Theresa");
    }

    auto path = config.directory / "000000.log";
    auto originalSize = fs::file_size(path);

    {
        Database db{config};

        assert(db.get("name").value() == "Theresa");
    }

    assert(fs::file_size(path) == originalSize);
}

void testRecoverPartialHeader(const DatabaseConfig& config)
{
    {
        Database db{config};
        db.put("name", "Theresa");
    }

    auto path = config.directory / "000000.log";
    auto originalSize = fs::file_size(path);

    auto encoded = RecordCodec::encode(
        Record{RecordType::PUT, "language", "C++"}
    );

    {
        SegmentFile segment{path};

        std::span<const std::byte> bytes{encoded};
        segment.append(bytes.first(5));
        segment.sync();
    }

    {
        Database db{config};

        assert(db.get("name").value() == "Theresa");
        assert(!db.get("language").has_value());
    }

    assert(fs::file_size(path) == originalSize);
}

void testRecoverPartialBody(const DatabaseConfig& config)
{
    {
        Database db{config};
        db.put("name", "Theresa");
    }

    auto path = config.directory / "000000.log";
    auto originalSize = fs::file_size(path);

    auto encoded = RecordCodec::encode(
        Record{RecordType::PUT, "language", "C++"}
    );

    {
        SegmentFile segment{path};

        std::span<const std::byte> bytes{encoded};
        segment.append(bytes.first(encoded.size() - 1));
        segment.sync();
    }

    {
        Database db{config};

        assert(db.get("name").value() == "Theresa");
        assert(!db.get("language").has_value());
        assert(fs::file_size(path) == originalSize);

        // Verify we can still write after recovery
        db.put("language", "C++");
    }

    {
        Database db{config};

        assert(db.get("name").value() == "Theresa");
        assert(db.get("language").value() == "C++");
    }
}

void testRejectCorruptedRecord(const DatabaseConfig& config)
{
    {
        Database db{config};
        db.put("name", "Theresa");
    }

    auto path = config.directory / "000000.log";

    auto encoded = RecordCodec::encode(
        Record{RecordType::PUT, "language", "C++"}
    );

    // Deliberately modify the last byte
    encoded.back() ^= std::byte{0x01};

    {
        SegmentFile segment{path};
        segment.append(encoded);
        segment.sync();
    }

    auto originalSize = fs::file_size(path);

    bool threw{false};

    try
    {
        Database db{config};
    }
    catch (const std::runtime_error&)
    {
        threw = true;
    }

    assert(threw);

    // Corruption must not trigger automatic truncation
    assert(fs::file_size(path) == originalSize);
}
void testSegmentRotation(const DatabaseConfig& config)
{
    DatabaseConfig smallConfig{config};
    smallConfig.maxSegmentSize = 34;

    Database db{smallConfig};

    // Each record occupies 17 bytes
    db.put("a", "one");
    db.put("b", "two");

    auto directory = config.directory;

    assert(fs::file_size(directory / "000000.log") == 34);
    assert(!fs::exists(directory / "000001.log"));

    // This should trigger rotation
    db.put("c", "three");

    assert(fs::exists(directory / "000001.log"));

    assert(db.get("a").value() == "one");
    assert(db.get("b").value() == "two");
    assert(db.get("c").value() == "three");
}

void testReplayMultipleSegments(const DatabaseConfig& config)
{
    DatabaseConfig smallConfig{config};
    smallConfig.maxSegmentSize = 20;

    {
        Database db{smallConfig};

        db.put("a", "one");
        db.put("b", "two");
        db.put("a", "new");
        assert(db.remove("b"));
    }

    {
        Database db{smallConfig};

        assert(db.get("a").value() == "new");
        assert(!db.get("b").has_value());

        db.put("c", "three");
    }

    {
        Database db{smallConfig};

        assert(db.get("a").value() == "new");
        assert(db.get("c").value() == "three");
        assert(!db.get("b").has_value());
    }
}

void testOversizedSegmentRecord(const DatabaseConfig& config)
{
    DatabaseConfig smallConfig{config};
    smallConfig.maxSegmentSize = 16;

    Database db{smallConfig};

    db.put("abc", "hello");

    assert(!fs::exists(config.directory / "000001.log"));

    db.put("a", "x");

    assert(fs::exists(config.directory / "000001.log"));

    assert(db.get("abc").value() == "hello");
    assert(db.get("a").value() == "x");
}

void testRejectIncompleteInactiveSegment(
    const DatabaseConfig& config)
{
    DatabaseConfig smallConfig{config};
    smallConfig.maxSegmentSize = 20;

    {
        Database db{smallConfig};

        db.put("a", "one");
        db.put("b", "two");
    }

    auto path = config.directory / "000000.log";

    {
        SegmentFile segment{path};

        std::vector<std::byte> incomplete{
            std::byte{0x01}
        };

        segment.append(incomplete);
        segment.sync();
    }

    auto originalSize = fs::file_size(path);
    bool threw{false};

    try
    {
        Database db{smallConfig};
    }
    catch (const std::runtime_error&)
    {
        threw = true;
    }

    assert(threw);
    assert(fs::file_size(path) == originalSize);
}

std::uint64_t totalLogBytes(const fs::path& directory)
{
    std::uint64_t total{0};

    for (const auto& entry : fs::directory_iterator(directory))
    {
        if (entry.is_regular_file() &&
            entry.path().extension() == ".log")
        {
            total += entry.file_size();
        }
    }

    return total;
}

void testCompaction(const DatabaseConfig& config)
{
    DatabaseConfig smallConfig{config};
    smallConfig.maxSegmentSize = 20;

    {
        Database db{smallConfig};

        db.put("a", "one");
        db.put("b", "two");
        db.put("a", "new");
        assert(db.remove("b"));

        db.put("c", "three");
        db.put("d", "four");

        auto before = totalLogBytes(config.directory);

        db.compact();

        auto after = totalLogBytes(config.directory);

        assert(after < before);

        assert(!fs::exists(
            config.directory / "000000.log"
        ));

        assert(db.get("a").value() == "new");
        assert(db.get("c").value() == "three");
        assert(db.get("d").value() == "four");
        assert(!db.get("b").has_value());

        db.put("e", "five");

        std::cout << "Before compaction: "
                  << before << " bytes\n";

        std::cout << "After compaction: "
                  << after << " bytes\n";
    }

    {
        Database db{smallConfig};

        assert(db.get("a").value() == "new");
        assert(db.get("c").value() == "three");
        assert(db.get("d").value() == "four");
        assert(db.get("e").value() == "five");
        assert(!db.get("b").has_value());
    }
}

void testCompactionAllDeleted(const DatabaseConfig& config)
{
    {
        Database db{config};

        db.put("a", "one");
        db.put("b", "two");

        assert(db.remove("a"));
        assert(db.remove("b"));

        db.compact();

        assert(totalLogBytes(config.directory) == 0);
        assert(!db.get("a").has_value());
        assert(!db.get("b").has_value());
    }

    {
        Database db{config};

        assert(!db.get("a").has_value());
        assert(!db.get("b").has_value());

        db.put("c", "three");

        assert(db.get("c").value() == "three");
    }
}

void testRepeatedCompaction(const DatabaseConfig& config)
{
    {
        Database db{config};

        db.put("name", "Theresa");
        db.put("name", "Chinwendu");

        db.compact();

        auto size = totalLogBytes(config.directory);

        db.compact();

        assert(totalLogBytes(config.directory) == size);
        assert(db.get("name").value() == "Chinwendu");
    }

    {
        Database db{config};

        assert(db.get("name").value() == "Chinwendu");
    }
}

void testEmptyCompaction(const DatabaseConfig& config)
{
    Database db{config};

    db.compact();

    assert(totalLogBytes(config.directory) == 0);

    db.put("name", "Theresa");

    assert(db.get("name").value() == "Theresa");
}





int main()
{
    runTest("testPutGet", testPutGet);
    runTest("testMissingKey", testMissingKey);
    runTest("testOverwrite", testOverwrite);
    runTest("testMultipleKeys", testMultipleKeys);
    runTest("testEmptyValue", testEmptyValue);
    runTest("testRemove", testRemove);
    runTest("testRemoveMissingKey", testRemoveMissingKey);
    runTest("testRemoveTwice", testRemoveTwice);
    runTest("testReinsertAfterRemove", testReinsertAfterRemove);
    runReplayTest("testReplayPersistence", testReplayPersistence);
    runReplayTest("testReplayOverwrite", testReplayOverwrite);
    runReplayTest("testReplayDelete", testReplayDelete);
    runReplayTest("testReplayReinsert", testReplayReinsert);
    runReplayTest("testAppendAfterReopen", testAppendAfterReopen);
    runReplayTest("testReplayDoesNotAppend", testReplayDoesNotAppend);
    runReplayTest("testRecoverPartialHeader", testRecoverPartialHeader);
    runReplayTest("testRecoverPartialBody", testRecoverPartialBody);
    runReplayTest("testRejectCorruptedRecord", testRejectCorruptedRecord);
    runReplayTest("testSegmentRotation", testSegmentRotation);
    runReplayTest("testReplayMultipleSegments", testReplayMultipleSegments);
    runReplayTest("testOversizedSegmentRecord", testOversizedSegmentRecord);
    runReplayTest("testRejectIncompleteInactiveSegment",testRejectIncompleteInactiveSegment);
    runReplayTest("testCompaction", testCompaction);
    runReplayTest("testCompactionAllDeleted", testCompactionAllDeleted);
    runReplayTest("testRepeatedCompaction", testRepeatedCompaction);
    runReplayTest("testEmptyCompaction", testEmptyCompaction);

    std::cout << "\nAll Database tests passed!\n";

    return 0;
}
