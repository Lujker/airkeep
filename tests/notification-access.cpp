// Optional, read-only packaging probe. It does not request access, enumerate
// messages, modify notification settings, register a package or listen to events.
#include <windows.h>
#include <appmodel.h>
#include <winrt/Windows.Foundation.Metadata.h>
#include <winrt/Windows.UI.Notifications.Management.h>
#include <iostream>
#pragma comment(lib,"windowsapp.lib")
int main(){
    winrt::init_apartment();
    UINT32 required=0;
    auto package=GetCurrentPackageFullName(&required,nullptr);
    std::cout<<"Current process package identity: "<<(package==APPMODEL_ERROR_NO_PACKAGE?"absent":
        package==ERROR_INSUFFICIENT_BUFFER?"present":"unknown")<<"\n";
    try{
        using namespace winrt::Windows::Foundation::Metadata;
        using namespace winrt::Windows::UI::Notifications::Management;
        const auto supported=ApiInformation::IsTypePresent(L"Windows.UI.Notifications.Management.UserNotificationListener");
        std::cout<<"Listener type: "<<(supported?"available":"unavailable")<<"\n";
        if(!supported)return 0;
        auto status=UserNotificationListener::Current().GetAccessStatus();
        std::cout<<"Read-only access status: "<<(status==UserNotificationListenerAccessStatus::Allowed?"allowed":
            status==UserNotificationListenerAccessStatus::Denied?"denied":"unspecified")<<"\n";
    }catch(const winrt::hresult_error& e){
        std::cout<<"Read-only capability probe unavailable, HRESULT 0x"<<std::hex<<static_cast<unsigned>(e.code().value)<<"\n";
    }
    return 0;
}
