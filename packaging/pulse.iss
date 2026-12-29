#define AppVersion GetStringFileInfo("..\build\WslPulse.exe", "ProductVersion")
[Setup]
AppId={{1DD5B30A-25F9-46D9-A4CC-43A94BFEB405}
AppName=Airkeep
AppVersion={#AppVersion}
VersionInfoVersion={#GetVersionNumbersString("..\build\WslPulse.exe")}
VersionInfoTextVersion={#AppVersion}
VersionInfoProductTextVersion={#AppVersion}
AppPublisher=Airkeep contributors
AppPublisherURL=https://github.com/Lujker/wsl-pulse
AppSupportURL=https://github.com/Lujker/wsl-pulse/issues
AppUpdatesURL=https://github.com/Lujker/wsl-pulse/releases
DefaultDirName={localappdata}\Airkeep
UsePreviousAppDir=yes
UsePreviousTasks=no
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
OutputDir=..\build\release
OutputBaseFilename=Airkeep-Setup-x64
SetupIconFile=..\build\pulse.ico
UninstallDisplayIcon={app}\WslPulse.exe
WizardStyle=modern
UsePreviousLanguage=no
LanguageDetectionMethod=none
ShowLanguageDialog=yes
Compression=lzma2
SolidCompression=yes
AppMutex=Local\WslPulseDesktop
CloseApplications=no
RestartApplications=no
ChangesAssociations=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[CustomMessages]
english.Login=Start the monitor when I sign in
english.PendingStartup=Some startup entries are managed by Airkeep. To restore them, cancel and use Startup apps and Automations > Airkeep queue before removing Airkeep. Remove anyway?
russian.PendingStartup=Часть записей автозапуска передана Airkeep. Для возврата отмените удаление и откройте «Автозагрузка» и «Автоматизации > Очередь Airkeep». Всё равно удалить приложение?
russian.Login=Запускать монитор при входе в Windows

english.ServiceRemoval=Removing Airkeep also removes the privileged service registered to this account. Confirm the Windows administrator prompt to continue. Proceed?
russian.ServiceRemoval=При удалении Airkeep также удалится привилегированная служба этой учётной записи. Потребуется подтверждение Windows. Продолжить?
english.ServiceFailed=The privileged service could not be removed. Uninstallation has been cancelled. Check Settings → Permissions.
russian.ServiceFailed=Не удалось удалить привилегированную службу. Удаление приложения отменено. Проверьте раздел «Настройки → Разрешения».

english.PrivateCopy=Save an encrypted settings copy before replacing files (.pulse)
russian.PrivateCopy=Сохранить зашифрованную копию настроек перед заменой файлов (.pulse)
english.CopyGroup=Update · Current Windows account, excluding permissions and WSL disks
russian.CopyGroup=Обновление · Текущая учётная запись Windows, без разрешений и дисков WSL
english.CopyCancelled=Saving was cancelled. Your installation is unchanged. Try again or go back to change the selection.
russian.CopyCancelled=Сохранение отменено. Установленные файлы не изменены. Повторите попытку или вернитесь к выбору действий.
english.CopyBusy=Exit the existing monitor from the tray, then try the update again.
russian.CopyBusy=Закройте работающий монитор через трей и повторите обновление.
english.CopyPending=An unfinished settings restore needs attention. Return to your current installation and review Backup and transfer.
russian.CopyPending=Предыдущее восстановление не завершилось. Проверьте «Копии и перенос» в текущей программе.
english.CopyElevated=Save settings using your regular Windows account. Run Setup without administrator privileges.
russian.CopyElevated=Для копии настроек запустите установщик без повышения прав в своей учётной записи.
english.CopyWrite=Could not save and verify the file. Choose a new .pulse file on a local drive outside temporary or linked folders. Existing files are never overwritten.
russian.CopyWrite=Не удалось сохранить и проверить файл. Выберите новое имя с расширением .pulse в локальной папке вне временных каталогов и ссылок. Существующие файлы не перезаписываются.
english.CopyInvalid=The settings changed or could not be verified. Installation has paused before file replacement. Check the existing settings before retrying.
russian.CopyInvalid=Настройки изменились или не прошли проверку. Установка приостановлена до замены файлов. Проверьте настройки и повторите попытку.

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked; Check: DesktopAvailable
Name: "login"; Description: "{cm:Login}"; Flags: unchecked; Check: LoginAvailable
Name: "privatecopy"; GroupDescription: "{cm:CopyGroup}"; Description: "{cm:PrivateCopy}"; Flags: unchecked; Check: CopyAvailable

[Files]
Source: "..\build\WslPulse.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\skills\airkeep-mcp\SKILL.md"; DestDir: "{app}\skills\airkeep-mcp"; Flags: ignoreversion
Source: "..\skills\airkeep-mcp\agents\openai.yaml"; DestDir: "{app}\skills\airkeep-mcp\agents"; Flags: ignoreversion
Source: "..\skills\airkeep-mcp\references\examples.md"; DestDir: "{app}\skills\airkeep-mcp\references"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\Airkeep"; Check: ProgramAllowed; Filename: "{app}\WslPulse.exe"; Parameters: "--widget"; AppUserModelID: "WSLPulse.Desktop.Monitor"; AppUserModelToastActivatorCLSID: "CC512A59-0496-4FBC-B198-5ED1F445F91A"
Name: "{userdesktop}\Airkeep"; Check: WantsDesktop; Filename: "{app}\WslPulse.exe"; Parameters: "--widget"
Name: "{userstartup}\Airkeep"; Check: LoginAvailable; Filename: "{app}\WslPulse.exe"; Parameters: "--login --widget"; Tasks: login

[Run]
Filename: "{app}\WslPulse.exe"; Parameters: "--widget"; Description: "{cm:LaunchProgram,Airkeep}"; Flags: nowait postinstall skipifsilent

[Code]
// Opt-in only. Run the embedded copy command before setup can overwrite the
// old EXE, including on upgrades from a release without an export command.
function CopyAvailable(): Boolean;
begin
  Result := not WizardSilent and RegKeyExists(HKCU, 'Software\WSL Pulse');
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  Code: Integer;
begin
  Result := '';
  if WizardSilent then Exit;
  if not WizardIsTaskSelected('privatecopy') then Exit;
  Result := CustomMessage('CopyInvalid');
  try
    ExtractTemporaryFile('WslPulse.exe');
    if not Exec(ExpandConstant('{tmp}\WslPulse.exe'), '--setup-private-copy',
                ExpandConstant('{userdocs}'), SW_SHOWNORMAL, ewWaitUntilTerminated, Code) then Exit;
    case Code of
      0: Result := '';
      1: Result := CustomMessage('CopyCancelled');
      2: Result := CustomMessage('CopyBusy');
      3: Result := CustomMessage('CopyPending');
      5: Result := CustomMessage('CopyElevated');
      6: Result := CustomMessage('CopyWrite');
    end;
  except
    Result := CustomMessage('CopyInvalid');
  end;
end;
// Keep the original file name of a sign-in shortcut. Windows stores its enabled
// state by filename. Do not recreate an entry the user deleted after installation.
function LoginAvailable(): Boolean;
begin
  Result := not FileOrDirExists(ExpandConstant('{userstartup}\Airkeep.lnk')) and
            not FileOrDirExists(ExpandConstant('{userstartup}\WSL Pulse.lnk'));
end;

function OwnedShortcut(Path: String): Boolean;
var
  Shell, Link: Variant;
  Target, Args: String;
begin
  Result := False;
  if not FileExists(Path) then Exit;
  try
    Shell := CreateOleObject('WScript.Shell');
    Link := Shell.CreateShortcut(Path);
    Target := Link.TargetPath;
    Args := Link.Arguments;
    Result := (CompareText(Target, ExpandConstant('{app}\WslPulse.exe')) = 0) and (Args = '--widget');
  except
    Log('Could not establish shortcut ownership. Preserving existing item.');
  end;
end;

function ProgramAllowed(): Boolean;
var
  Path: String;
begin
  Path := ExpandConstant('{userprograms}\Airkeep.lnk');
  Result := not FileOrDirExists(Path) or OwnedShortcut(Path);
end;

function DesktopAvailable(): Boolean;
begin
  Result := not FileOrDirExists(ExpandConstant('{userdesktop}\Airkeep.lnk')) and
            not FileOrDirExists(ExpandConstant('{userdesktop}\WSL Pulse.lnk'));
end;

function WantsDesktop(): Boolean;
var
  Path: String;
begin
  Path := ExpandConstant('{userdesktop}\Airkeep.lnk');
  if FileOrDirExists(Path) then
    Result := OwnedShortcut(Path)
  else
    Result := (DesktopAvailable() and WizardIsTaskSelected('desktopicon')) or
              OwnedShortcut(ExpandConstant('{userdesktop}\WSL Pulse.lnk'));
end;

procedure RetirePreviousShortcut(Folder: String);
var
  OldLink, NewLink: String;
begin
  OldLink := Folder + '\WSL Pulse.lnk';
  NewLink := Folder + '\Airkeep.lnk';
  if OwnedShortcut(NewLink) and OwnedShortcut(OldLink) then
    if not DeleteFile(OldLink) then Log('Previous shortcut kept.');
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
  begin
    RetirePreviousShortcut(ExpandConstant('{userprograms}'));
    RetirePreviousShortcut(ExpandConstant('{userdesktop}'));
  end;
end;

function InitializeUninstall(): Boolean;
var
  Entries, Steps: String;
  Code: Integer;
begin
  Result := True;
  RegQueryStringValue(HKCU, 'Software\WSL Pulse', 'NativeStartup.v1', Entries);
  RegQueryStringValue(HKCU, 'Software\WSL Pulse', 'Sequence.v1', Steps);
  if ((Entries <> '') and (Entries <> '[]')) or (Pos('systemd/', Steps) > 0) then
    Result := SuppressibleMsgBox(CustomMessage('PendingStartup'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES;
  if Result and RegKeyExists(HKLM, 'SYSTEM\CurrentControlSet\Services\WslPulsePrivileged') then
  begin
    Result := SuppressibleMsgBox(CustomMessage('ServiceRemoval'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES;
    if Result then
    begin
      Result := Exec(ExpandConstant('{app}\WslPulse.exe'), '--pulse-uninstall-service', '', SW_SHOWNORMAL, ewWaitUntilTerminated, Code) and (Code = 0);
      if not Result then
        SuppressibleMsgBox(CustomMessage('ServiceFailed'), mbError, MB_OK, IDOK);
    end;
  end;
end;
