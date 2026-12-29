// Shared input: CPU basis points, memory MiB and PID for each row.
#include <cstdint>
#include <algorithm>
extern "C" uint64_t rank_samples(const uint32_t* samples,uint64_t* result,uint32_t count){
    uint64_t total=0;
    for(uint32_t n=0;n<count;n++){
        const auto* row=samples+3*n;
        total+=row[1];
        result[n]=(uint64_t(row[0])<<48)|(uint64_t(row[1])<<32)|row[2];
    }
    std::sort(result,result+count);
    return total;
}
