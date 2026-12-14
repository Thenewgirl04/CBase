#include "data_models/models.hpp"
#include <iostream>
#include <cstddef>
#include <vector>
#include "codec/binary_utils.hpp"
#include <zlib.h>
#include "codec/checksum.hpp"

using namespace std;

// std::ostream& operator<<(std::ostream& out, const DatabaseConfig& e)
// {
//     out << "dir: " << e.directory << " maxsize: " << e.maxSegmentSize << " durability mode: " <<static_cast<int>( e.durabilityMode);
//     return out;
// }

int main() 
{
    std::string data{"123456789"};

    auto buffer = std::as_bytes(std::span{data});

    std::cout << std::hex << calculateCRC32(buffer) << '\n';

    return 0;
    // std::cout << zlibVersion() << '\n';
    // std::vector<std::byte> buffer{};

    // encodeUint32(buffer, 0xABCDEF12);
    // encodeUint32(buffer, 0x12345678);


    // //std::cout << std::hex << decodeUint32(buffer, 6) << '\n';
    // std::cout << std::hex << decodeUint32(buffer, 4) << '\n';
    
//     // std::uint32_t number{0xABCDEF12};
//     //  std::vector<std::byte> buffer{};

//     // for (int i{0}; i < 4; ++i){

//     // std::uint32_t extracted(number >>(i * 8) & 0xFF);
//     // std::byte extractedbyte{
//     //     static_cast<std::byte>(extracted)
//     // };

//     // buffer.push_back(extractedbyte);

// };

// std::cout << "Buffer size: " << buffer.size() << '\n';
// // std::to_integer<int>(buffer[0]);

// for (std::byte b : buffer)
// {
//      std::cout << std::hex << std::to_integer<int>(b) << " ";
//  }

// std::cout << std::dec << '\n';


    // cout << static_cast<int>(RecordType::DELETE)<< "\n";

    //DatabaseConfig dbconfig {};


    // Record putRecord {RecordType::PUT, "name", "Brave" };
    // Record deleteRecord {RecordType::DELETE, "name", "" };

    // RecordLocation record {000001, 6, 22};
    //std::cout << dbconfig << '\n';

    // std::cout << sizeof(RecordLocation) << "\n";
    // std::cout << alignof(RecordLocation) << "\n";

    // std::cout << offsetof(RecordLocation, offset) << "\n";
    // std::cout << offsetof(RecordLocation, segmentId) << "\n";
    // std::cout << offsetof(RecordLocation,recordSize) << "\n";
    return 0;
}


