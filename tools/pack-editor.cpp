// Build-time helper. No Node installation or additional runtime dependency.
#include "../src/editor_resource.hpp"
#include <fstream>
#include <iostream>
#include <iterator>

int main(){
    using namespace airkeep::editor;
    std::ifstream input("src/director.js",std::ios::binary);
    if(!input)return 1;
    const std::string source(std::istreambuf_iterator<char>{input},{});
    if(source.empty()||source.size()>limit)return 2;
    COMPRESSOR_HANDLE handle{};
    if(!CreateCompressor(COMPRESS_ALGORITHM_XPRESS_HUFF,nullptr,&handle))return 3;
    std::string packed(packedLimit,'\0');
    SIZE_T length{};
    auto ok=Compress(handle,source.data(),source.size(),packed.data(),packed.size(),&length);
    CloseCompressor(handle);
    if(!ok||!length||length>packedLimit)return 4;
    packed.resize(length);
    std::string restored;
    if(!append(restored,packed)||source!=restored)return 5;
    std::ofstream out("build/editor.bin",std::ios::binary);
    out.write(packed.data(),std::streamsize(packed.size()));
    out.close();
    if(!out)return 6;
    std::cout<<"Action editor verified "<<source.size()<<" -> "<<length<<" bytes\n";
}
