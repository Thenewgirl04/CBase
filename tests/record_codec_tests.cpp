
#include <iostream>
#include <cassert>
#include <stdexcept>
#include <string>
#include <vector>
#include <cstddef>
#include "../codec/record_codec.hpp"

// ========================================
// Exception testing helper
// ========================================

template <typename ExceptionType, typename Func>
void expectException(Func operation)
{
    bool exceptionThrown{false};

    try
    {
        operation();
    }
    catch (const ExceptionType&)
    {
        exceptionThrown = true;
    }

    assert(exceptionThrown);
}

// ========================================
// Round-trip tests
// ========================================

void testValidPut()
{
    Record original{RecordType::PUT, "name", "Brave"};

    auto encoded = RecordCodec::encode(original);
    Record decoded = RecordCodec::decode(encoded);

    assert(decoded.type == original.type);
    assert(decoded.key == original.key);
    assert(decoded.value == original.value);

    std::cout << "[PASS] testValidPut\n";
}

void testEmptyValue()
{
    Record original{RecordType::PUT, "name", ""};

    auto encoded = RecordCodec::encode(original);
    Record decoded = RecordCodec::decode(encoded);

    assert(decoded.type == original.type);
    assert(decoded.key == original.key);
    assert(decoded.value.empty());

    std::cout << "[PASS] testEmptyValue\n";
}

void testValidDelete()
{
    Record original{RecordType::DELETE, "name", ""};

    auto encoded = RecordCodec::encode(original);
    Record decoded = RecordCodec::decode(encoded);

    assert(decoded.type == RecordType::DELETE);
    assert(decoded.key == original.key);
    assert(decoded.value.empty());

    std::cout << "[PASS] testValidDelete\n";
}

// ========================================
// Encoder validation tests
// ========================================

void testEmptyKey()
{
    Record record{RecordType::PUT, "", "Brave"};

    expectException<std::invalid_argument>([&]()
    {
        RecordCodec::encode(record);
    });

    std::cout << "[PASS] testEmptyKey\n";
}

void testOversizedKey()
{
    Record record{
        RecordType::PUT,
        std::string(MAX_KEY_SIZE + 1, 'a'),
        "Brave"
    };

    expectException<std::invalid_argument>([&]()
    {
        RecordCodec::encode(record);
    });

    std::cout << "[PASS] testOversizedKey\n";
}

void testOversizedValue()
{
    Record record{
        RecordType::PUT,
        "name",
        std::string(MAX_VALUE_SIZE + 1, 'a')
    };

    expectException<std::invalid_argument>([&]()
    {
        RecordCodec::encode(record);
    });

    std::cout << "[PASS] testOversizedValue\n";
}

void testInvalidDelete()
{
    Record record{RecordType::DELETE, "name", "Brave"};

    expectException<std::invalid_argument>([&]()
    {
        RecordCodec::encode(record);
    });

    std::cout << "[PASS] testInvalidDelete\n";
}

void testInvalidRecordType()
{
    Record record{
        static_cast<RecordType>(0),
        "name",
        "Brave"
    };

    expectException<std::invalid_argument>([&]()
    {
        RecordCodec::encode(record);
    });

    std::cout << "[PASS] testInvalidRecordType\n";
}

// ========================================
// Header validation tests
// ========================================

void testOversizedHeaderKey()
{
    RecordHeader header{
        0,
        RecordType::PUT,
        MAX_KEY_SIZE + 1,
        5
    };

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::validateHeader(header);
    });

    std::cout << "[PASS] testOversizedHeaderKey\n";
}

void testOversizedHeaderValue()
{
    RecordHeader header{
        0,
        RecordType::PUT,
        4,
        MAX_VALUE_SIZE + 1
    };

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::validateHeader(header);
    });

    std::cout << "[PASS] testOversizedHeaderValue\n";
}

void testInvalidHeaderType()
{
    RecordHeader header{
        0,
        static_cast<RecordType>(0),
        4,
        5
    };

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::validateHeader(header);
    });

    std::cout << "[PASS] testInvalidHeaderType\n";
}

void testEmptyHeaderKey()
{
    RecordHeader header{0, RecordType::PUT, 0, 5};

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::validateHeader(header);
    });

    std::cout << "[PASS] testEmptyHeaderKey\n";
}

void testInvalidDeleteHeader()
{
    RecordHeader header{0, RecordType::DELETE, 4, 5};

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::validateHeader(header);
    });

    std::cout << "[PASS] testInvalidDeleteHeader\n";
}

// ========================================
// Buffer length validation tests
// ========================================

void testIncompleteHeader()
{
    std::vector<std::byte> buffer(RECORD_HEADER_SIZE - 1);

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::decode(buffer);
    });

    std::cout << "[PASS] testIncompleteHeader\n";
}

void testTruncatedRecord()
{
    Record original{RecordType::PUT, "name", "Brave"};

    auto encoded = RecordCodec::encode(original);

    encoded.pop_back();

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::decode(encoded);
    });

    std::cout << "[PASS] testTruncatedRecord\n";
}

void testExtraBytes()
{
    Record original{RecordType::PUT, "name", "Brave"};

    auto encoded = RecordCodec::encode(original);

    encoded.push_back(std::byte{0});

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::decode(encoded);
    });

    std::cout << "[PASS] testExtraBytes\n";
}

// ========================================
// Checksum corruption tests
// ========================================

void testCorruptedChecksum()
{
    Record original{RecordType::PUT, "name", "Brave"};

    auto encoded = RecordCodec::encode(original);

    encoded[0] ^= std::byte{0x01};

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::decode(encoded);
    });

    std::cout << "[PASS] testCorruptedChecksum\n";
}

void testCorruptedKey()
{
    Record original{RecordType::PUT, "name", "Brave"};

    auto encoded = RecordCodec::encode(original);

    encoded[RECORD_HEADER_SIZE] ^= std::byte{0x01};

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::decode(encoded);
    });

    std::cout << "[PASS] testCorruptedKey\n";
}

void testCorruptedValue()
{
    Record original{RecordType::PUT, "name", "Brave"};

    auto encoded = RecordCodec::encode(original);

    std::size_t valueOffset{
        RECORD_HEADER_SIZE + original.key.size()
    };

    encoded[valueOffset] ^= std::byte{0x01};

    expectException<std::runtime_error>([&]()
    {
        RecordCodec::decode(encoded);
    });

    std::cout << "[PASS] testCorruptedValue\n";
}

// ========================================
// Boundary and binary data tests
// ========================================

void testMaximumKeySize()
{
    Record original{
        RecordType::PUT,
        std::string(MAX_KEY_SIZE, 'a'),
        "Brave"
    };

    auto encoded = RecordCodec::encode(original);
    Record decoded = RecordCodec::decode(encoded);

    assert(decoded.type == original.type);
    assert(decoded.key == original.key);
    assert(decoded.value == original.value);

    std::cout << "[PASS] testMaximumKeySize\n";
}

void testMaximumValueSize()
{
    Record original{
        RecordType::PUT,
        "name",
        std::string(MAX_VALUE_SIZE, 'a')
    };

    auto encoded = RecordCodec::encode(original);
    Record decoded = RecordCodec::decode(encoded);

    assert(decoded.type == original.type);
    assert(decoded.key == original.key);
    assert(decoded.value == original.value);

    std::cout << "[PASS] testMaximumValueSize\n";
}

void testBinaryData()
{
    Record original{
        RecordType::PUT,
        std::string("ab\0cd", 5),
        std::string("xy\0zw", 5)
    };

    auto encoded = RecordCodec::encode(original);
    Record decoded = RecordCodec::decode(encoded);

    assert(decoded.type == original.type);
    assert(decoded.key == original.key);
    assert(decoded.value == original.value);

    std::cout << "[PASS] testBinaryData\n";
}

// ========================================
// Test runner
// ========================================

int main()
{
    std::cout << "\n--- Round-trip tests ---\n";

    testValidPut();
    testEmptyValue();
    testValidDelete();

    std::cout << "\n--- Encoder validation tests ---\n";

    testEmptyKey();
    testOversizedKey();
    testOversizedValue();
    testInvalidDelete();
    testInvalidRecordType();

    std::cout << "\n--- Header validation tests ---\n";

    testOversizedHeaderKey();
    testOversizedHeaderValue();
    testInvalidHeaderType();
    testEmptyHeaderKey();
    testInvalidDeleteHeader();

    std::cout << "\n--- Buffer length tests ---\n";

    testIncompleteHeader();
    testTruncatedRecord();
    testExtraBytes();

    std::cout << "\n--- Checksum corruption tests ---\n";

    testCorruptedChecksum();
    testCorruptedKey();
    testCorruptedValue();

    std::cout << "\n--- Boundary and binary data tests ---\n";

    testMaximumKeySize();
    testMaximumValueSize();
    testBinaryData();

    std::cout << "\nAll 22 RecordCodec tests passed!\n";

    return 0;
}
