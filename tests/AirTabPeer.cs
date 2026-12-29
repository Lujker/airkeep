// Owned off-screen WPF window for the UIA adapter. No real desktop input.
using System;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Threading;
using System.Windows.Automation;
class AirTabPeer {
    static int changes,commands;
    static TabItem Screen(string label,string code) {
        var box=new StackPanel();
        var refresh=new Button{Content="Refresh"};
        AutomationProperties.SetAutomationId(refresh,"refresh_"+code);
        refresh.Click+=(sender,e)=>commands++;
        var result=new TextBlock{Text="83"};
        AutomationProperties.SetAutomationId(result,"count_"+code);
        var field=new PasswordBox();
        AutomationProperties.SetAutomationId(field,"ignore");
        box.Children.Add(refresh);box.Children.Add(result);box.Children.Add(field);
        var item=new TabItem{Header=label,Content=box};
        AutomationProperties.SetAutomationId(item,"section_"+code);
        return item;
    }
    [STAThread] public static int Main() {
        var view=new TabControl();
        view.Items.Add(Screen("Home","start"));view.Items.Add(Screen("Orders","orders"));view.Items.Add(Screen("History","history"));
        var win=new Window{WindowStyle=WindowStyle.None, ShowActivated=false,Top=-6200,Left=-6100,Height=260,Width=480,Content=view,Title="Airkeep local UIA test"};
        var close=new DispatcherTimer{Interval=TimeSpan.FromSeconds(28)};
        close.Tick+=(sender,e)=>win.Close();
        win.Loaded+=(sender,e)=>{view.SelectionChanged+=(s,ev)=>changes++;close.Start();};
        new Application().Run(win);
        Console.WriteLine("WPF changes {0}, command invocations {1}",changes,commands);
        return (changes==3&&commands==0)?0:3;
    }
}
