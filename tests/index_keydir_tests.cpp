#include <iostream>
#include <cassert>
#include "../index/keydir.hpp"

void testEmptyIndex()
{
    KeyDir index{};

    assert(index.size() == 0);
    assert(!index.contains("name"));
    assert(!index.get("name").has_value());

    std::cout << "[PASS] testEmptyIndex\n";
}

void testInsert()
{
    KeyDir index{};
    RecordLocation location{86, 1, 21};

    index.upsert("name", location);

    assert(index.size() == 1);
    assert(index.contains("name"));

    auto result = index.get("name");

    assert(result.has_value());
    assert(result.value().offset == 86);
    assert(result.value().segmentId == 1);
    assert(result.value().recordSize == 21);

    std::cout << "[PASS] testInsert\n";
}

void testUpdate()
{
    KeyDir index{};

    index.upsert("name", RecordLocation{86, 1, 21});
    index.upsert("name", RecordLocation{125, 2, 25});

    assert(index.size() == 1);

    auto result = index.get("name");

    assert(result.has_value());
    assert(result.value().offset == 125);
    assert(result.value().segmentId == 2);
    assert(result.value().recordSize == 25);

    std::cout << "[PASS] testUpdate\n";
}

void testMissingKey()
{
    KeyDir index{};

    index.upsert("name", RecordLocation{86, 1, 21});

    auto result = index.get("school");

    assert(!result.has_value());
    assert(index.size() == 1);

    std::cout << "[PASS] testMissingKey\n";
}

void testRemove()
{
    KeyDir index{};

    index.upsert("name", RecordLocation{86, 1, 21});
    index.upsert("age", RecordLocation{107, 1, 18});

    bool removed = index.remove("name");

    assert(removed);
    assert(!index.contains("name"));
    assert(!index.get("name").has_value());

    assert(index.contains("age"));
    assert(index.size() == 1);

    std::cout << "[PASS] testRemove\n";
}

void testRemoveMissingKey()
{
    KeyDir index{};

    index.upsert("name", RecordLocation{86, 1, 21});

    bool removed = index.remove("school");

    assert(!removed);
    assert(index.size() == 1);
    assert(index.contains("name"));

    std::cout << "[PASS] testRemoveMissingKey\n";
}

void testContains()
{
    KeyDir index{};

    index.upsert("name", RecordLocation{86, 1, 21});

    assert(index.contains("name"));
    assert(!index.contains("school"));
    assert(index.size() == 1);

    std::cout << "[PASS] testContains\n";
}

void testClear()
{
    KeyDir index{};

    index.upsert("name", RecordLocation{86, 1, 21});
    index.upsert("age", RecordLocation{107, 1, 18});
    index.upsert("city", RecordLocation{125, 1, 22});

    assert(index.size() == 3);

    index.clear();

    assert(index.size() == 0);
    assert(!index.contains("name"));
    assert(!index.contains("age"));
    assert(!index.contains("city"));

    std::cout << "[PASS] testClear\n";
}

int main()
{
    testEmptyIndex();
    testInsert();
    testUpdate();
    testMissingKey();
    testRemove();
    testRemoveMissingKey();
    testContains();
    testClear();

    std::cout << "\nAll 8 KeyDir tests passed!\n";

    return 0;
}
