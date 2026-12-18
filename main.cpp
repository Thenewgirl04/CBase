#include "data_models/models.hpp"
#include <iostream>
#include <cstddef>
#include <vector>
#include "codec/binary_utils.hpp"
#include <zlib.h>
#include "codec/checksum.hpp"
#include "codec/record_codec.hpp"
#include "index/keydir.hpp"
#include "storage/segment_file.hpp"
#include <cassert>

int main()
{
    SegmentFile segment{"./read_test.log"};

    std::vector<std::byte> original{
        std::byte{0x41},
        std::byte{0x42},
        std::byte{0x43},
        std::byte{0x44},
        std::byte{0x45}
    };

    auto offset = segment.append(original);

    auto retrieved = segment.read(offset, original.size());

    std::cout << "Original: ";

    for (auto byte : original)
    {
        std::cout << std::to_integer<char>(byte);
    }

    std::cout << "\nRetrieved: ";

    for (auto byte : retrieved)
    {
        std::cout << std::to_integer<char>(byte);
    }

    std::cout << '\n';

    assert(original == retrieved);

    std::cout << "[PASS] Read and append\n";
    auto partial = segment.read(offset + 1, 3);

    for (auto byte : partial)
    {
        std::cout << std::to_integer<char>(byte);
    }

    std::cout << '\n';

    return 0;
}

