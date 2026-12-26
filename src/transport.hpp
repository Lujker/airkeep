#pragma once
#include <string>
#include <functional>
#include <cstdint>

namespace pulse::http {
struct Endpoint {
    std::wstring host,path;
    uint16_t port{};
    bool secure{};
    std::wstring origin()const;
};
struct Response {
    unsigned status{};
    std::string body;
    bool complete=false;
};
bool parse(const std::wstring& address,Endpoint& e);
Response call(const Endpoint&,const std::wstring& method,const std::wstring& headers,
              const std::string& data,unsigned timeout,const std::function<bool()>& alive);
}
