// Secrets and the last board checkpoint stay under the current Windows user.
// Never pass the decrypted record through the dashboard, audit or MCP transport.
namespace vault {
constexpr DWORD maximum=3*1024*1024;
struct Buffer {
    DATA_BLOB data{};
    ~Buffer(){if(data.pbData){SecureZeroMemory(data.pbData,data.cbData);LocalFree(data.pbData);}}
};
DATA_BLOB entropy(const wstring& name){
    return {DWORD(name.size()*sizeof(wchar_t)),reinterpret_cast<BYTE*>(const_cast<wchar_t*>(name.c_str()))};
}
bool present(const wstring& name){
    DWORD size{};
    return RegGetValueW(HKEY_CURRENT_USER,pulse::key,name.c_str(),RRF_RT_REG_BINARY,nullptr,nullptr,&size)==ERROR_SUCCESS
        &&size&&size<=maximum;
}
J unseal(const wstring& name,std::vector<BYTE>& bytes){
    if(bytes.empty()||bytes.size()>maximum)return nullptr;
    auto size=DWORD(bytes.size());
    auto salt=entropy(name);DATA_BLOB input{size,bytes.data()};Buffer out;
    if(!CryptUnprotectData(&input,nullptr,&salt,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out.data))return nullptr;
    if(!out.data.cbData||out.data.cbData>maximum)return nullptr;
    auto value=J::parse(out.data.pbData,out.data.pbData+out.data.cbData,nullptr,false);
    return value.is_object()?value:J(nullptr);
}
J get(const wstring& name){
    DWORD size{};
    if(RegGetValueW(HKEY_CURRENT_USER,pulse::key,name.c_str(),RRF_RT_REG_BINARY,nullptr,nullptr,&size)!=ERROR_SUCCESS||
       !size||size>maximum)return nullptr;
    std::vector<BYTE> bytes(size);
    if(RegGetValueW(HKEY_CURRENT_USER,pulse::key,name.c_str(),RRF_RT_REG_BINARY,nullptr,bytes.data(),&size)!=ERROR_SUCCESS)return nullptr;
    bytes.resize(size);return unseal(name,bytes);
}
bool seal(const wstring& name,const J& value,Buffer& out){
    auto text=value.dump();
    if(text.empty()||text.size()>maximum||!value.is_object())return false;
    auto salt=entropy(name);DATA_BLOB in{DWORD(text.size()),reinterpret_cast<BYTE*>(text.data())};
    bool ok=CryptProtectData(&in,L"WSL Pulse",&salt,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out.data)!=FALSE;
    SecureZeroMemory(text.data(),text.size());
    return ok&&out.data.cbData<=maximum;
}
bool put(const wstring& name,const J& value){
    Buffer out;
    return seal(name,value,out)&&RegSetKeyValueW(HKEY_CURRENT_USER,pulse::key,name.c_str(),REG_BINARY,
        out.data.pbData,out.data.cbData)==ERROR_SUCCESS;
}
} // namespace vault
