// Separate UWP experiment for a disposable, empty Windows test account.
// No background task, file access, network endpoint, MCP or Pulse state.
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.Metadata.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.Data.Xml.Dom.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Notifications.h>
#include <winrt/Windows.UI.Notifications.Management.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Controls.Primitives.h>
#include <winrt/Windows.UI.Xaml.Interop.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include "notice-state.hpp"

namespace notice_lab {
using namespace winrt;
using namespace Windows::UI::Xaml;
using namespace Windows::UI::Xaml::Controls;
using namespace Windows::UI::Notifications;
using namespace Windows::UI::Notifications::Management;
using Windows::ApplicationModel::Activation::LaunchActivatedEventArgs;
using Windows::ApplicationModel::Package;
using Windows::Foundation::Metadata::ApiInformation;
using Windows::UI::Core::CoreDispatcherPriority;
using Access=UserNotificationListenerAccessStatus;
struct LabApp : ApplicationT<LabApp> {
    hstring GetRuntimeClassName()const{return L"NoticeLab.Application";}
    TextBlock state{nullptr},readings{nullptr};
    Button ask{nullptr},refresh{nullptr},halt{nullptr};
    UserNotificationListener listener{nullptr};
    UserNotificationListener::NotificationChanged_revoker events{};
    Session session;
    bool live{},asking{};
    void say(hstring const& value){state.Text(value);}
    void stop(hstring const& why){
        session.stop();asking=live=false;
        events.revoke();listener=nullptr;
        readings.Text(L"");refresh.IsEnabled(false);halt.IsEnabled(false);ask.IsEnabled(true);say(why);
    }
    bool permitted()const{
        return listener&&listener.GetAccessStatus()==Access::Allowed;
    }
    void resync(){
        if(!session.active)return;
        try{
            if(!permitted()){stop(L"Access unavailable. Session cleared.");return;}
            if(session.startRead(true))collect(session.generation);
        }catch(...){stop(L"Could not check access. Session cleared.");}
    }
    fire_and_forget collect(unsigned epoch){
        auto keep=get_strong();
        try{
            const auto source=listener;
            const auto family=Package::Current().Id().FamilyName();
            const auto then=std::chrono::steady_clock::now();
            const auto items=co_await source.GetNotificationsAsync(NotificationKinds::Toast);
            if(epoch!=session.generation)co_return;
            if(!permitted()){stop(L"Access lost. Session cleared.");co_return;}
            Batch data;
            for(auto const& item:items){
                try{
                    auto info=item.AppInfo();
                    // Check origin before requesting the content or identifier.
                    if(!info||info.PackageFamilyName()!=family)continue;
                    data.accept(true,{item.Id(),item.CreationTime().time_since_epoch().count()},[&]{
                        try{
                            auto binding=item.Notification().Visual().GetBinding(KnownNotificationBindings::ToastGeneric());
                            if(!binding)return false;
                            for(auto const& t:binding.GetTextElements())
                                if(t.Text()==L"WSL Pulse lab sample")return true;
                        }catch(...){}
                        return false;
                    });
                }catch(...){}
            }
            if(!session.deliver(epoch,permitted(),std::move(data))){
                if(!session.active)stop(L"Access lost. Session cleared.");
                co_return;
            }
            const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now()-then).count();
            auto summary=L"Lab samples  "+std::to_wstring(session.last.seen.size())+
                L"     New  "+std::to_wstring(session.added)+L"     Missing  "+std::to_wstring(session.gone)+
                L"\nExpected title  "+std::to_wstring(session.last.text)+L"     Timestamp  "+
                std::to_wstring(session.last.created)+L"\nSnapshots  "+std::to_wstring(session.reads)+
                L"     Last read  "+std::to_wstring(elapsed)+L" ms";
            readings.Text(summary);
            say(live?L"Listening in this window. Refresh to check for missed events.":L"Manual only. Use Refresh for each snapshot.");
            if(session.again)resync();
        }catch(...){if(epoch==session.generation)stop(L"Snapshot failed. Session cleared.");}
    }
    void watch(unsigned epoch){
        const auto dispatcher=Window::Current().Dispatcher();
        try{
            events=listener.NotificationChanged(auto_revoke,[weak=get_weak(),dispatcher,epoch](auto const&,auto const&){
                try{
                    dispatcher.RunAsync(CoreDispatcherPriority::Low,[weak,epoch]{
                        auto self=weak.get();
                        if(self&&self->session.generation==epoch)self->resync();
                    });
                }catch(...){}
            });
            live=true;
        }catch(...){live=false;}
    }
    fire_and_forget enable(){
        auto keep=get_strong();
        if(asking||session.active)co_return;
        auto epoch=session.request();asking=true;
        ask.IsEnabled(false);halt.IsEnabled(true);
        try{
            if(!ApiInformation::IsTypePresent(L"Windows.UI.Notifications.Management.UserNotificationListener")){
                stop(L"Listener API is unavailable on this system.");co_return;
            }
            listener=UserNotificationListener::Current();
            auto access=listener.GetAccessStatus();
            if(access==Access::Unspecified){
                say(L"Waiting for your choice in Windows.");
                access=co_await listener.RequestAccessAsync();
            }
            if(epoch!=session.generation)co_return;
            if(!session.allow(epoch,access==Access::Allowed&&permitted())){
                stop(access==Access::Denied?L"Access denied. The reader is off.":L"No access granted. The reader is off.");
                co_return;
            }
            asking=false;refresh.IsEnabled(true);watch(epoch);resync();
        }catch(...){if(epoch==session.generation)stop(L"Request unavailable. No session started.");}
    }
    void sendSample(bool quiet){
        try{
            Windows::Data::Xml::Dom::XmlDocument xml;
            xml.LoadXml(L"<toast><visual><binding template='ToastGeneric'><text>WSL Pulse lab sample</text>"
                L"<text>Disposable notification for this lab</text></binding></visual></toast>");
            ToastNotification sample(xml);
            sample.SuppressPopup(quiet);
            auto api=ToastNotificationManager::CreateToastNotifier();
            if(api.Setting()!=NotificationSetting::Enabled){say(L"Windows notifications for this package are off.");return;}
            api.Show(sample);
            say(L"Sample sent. Check the Windows notification center and refresh this test.");
        }catch(...){say(L"Windows did not accept this sample.");}
    }
    void OnLaunched(LaunchActivatedEventArgs const&){
        auto w=Window::Current();
        if(w.Content()){w.Activate();return;}
        auto panel=StackPanel();
        panel.Margin(Thickness{24,24,24,24});panel.MaxWidth(660);panel.Spacing(12);
        auto text=[&](hstring const& label,double size){
            TextBlock t;t.TextWrapping(TextWrapping::Wrap);t.FontSize(size);
            t.Text(label);panel.Children().Append(t);return t;
        };
        text(L"Pulse   /   Windows notification test",26);
        text(L"Use an empty lab account. Windows grants access to all notifications. This test checks only its own samples and holds counts in memory. It does not save messages or change Windows settings.",16);
        auto button=[&](hstring const& label,auto fn){
            Button b;b.Content(box_value(label));b.Click(fn);
            b.HorizontalAlignment(HorizontalAlignment::Stretch);
            panel.Children().Append(b);return b;
        };
        button(L"Send test banner", [this](auto&&,auto&&){sendSample(false);});
        button(L"Send to Windows center without a pop-up", [this](auto&&,auto&&){sendSample(true);});
        ask=button(L"Request Windows access and start reading", [this](auto&&,auto&&){enable();});
        refresh=button(L"Refresh lab samples", [this](auto&&,auto&&){resync();});
        halt=button(L"Stop and clear the test", [this](auto&&,auto&&){stop(L"Reader off. Windows permissions are unchanged.");});
        state=text(L"",16);readings=text(L"",17);
        text(L"Up to 32 matching samples are counted. Stop clears the list in this window. Windows permission can be revoked in the test account's privacy settings.",14);
        stop(L"Reader off. Sending a sample does not enable it.");
        w.VisibilityChanged([this](auto&&,auto&& e){
            if(!e.Visible()&&(session.active||asking))stop(L"Test paused while hidden. Start a new session to continue.");
        });
        w.Activated([this](auto&&,auto&&){
            if(session.active)resync();
        });
        ScrollViewer container;container.Content(panel);w.Content(container);w.Activate();
    }
};
}
int __stdcall wWinMain(void*,void*,wchar_t*,int){
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    winrt::com_ptr<notice_lab::LabApp> app;
    winrt::Windows::UI::Xaml::Application::Start([&](auto&&){app=winrt::make_self<notice_lab::LabApp>();});
    return 0;
}
