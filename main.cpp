#include "data_models/models.hpp"
#include <iostream>
#include <cstddef>

using namespace std;

std::ostream& operator<<(std::ostream& out, const DatabaseConfig& e)
{
    out << "dir: " << e.directory << " maxsize: " << e.maxSegmentSize << " durability mode: " <<static_cast<int>( e.durabilityMode);
    return out;
}

int main() 
{
    // cout << static_cast<int>(RecordType::DELETE)<< "\n";

    DatabaseConfig dbconfig {};


    // Record putRecord {RecordType::PUT, "name", "Brave" };
    // Record deleteRecord {RecordType::DELETE, "name", "" };

    // RecordLocation record {000001, 6, 22};
    std::cout << dbconfig << '\n';

    // std::cout << sizeof(RecordLocation) << "\n";
    // std::cout << alignof(RecordLocation) << "\n";

    // std::cout << offsetof(RecordLocation, offset) << "\n";
    // std::cout << offsetof(RecordLocation, segmentId) << "\n";
    // std::cout << offsetof(RecordLocation,recordSize) << "\n";
    // return 0;
}


