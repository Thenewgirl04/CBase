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

    std::cout << "\nAll Database tests passed!\n";

    return 0;
}
