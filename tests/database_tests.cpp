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
    
    std::cout << "\nAll Database tests passed!\n";

    return 0;
}
