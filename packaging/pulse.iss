#define AppVersion GetStringFileInfo("..\build\Airkeep.exe", "ProductVersion")
[Setup]
AppId={{1DD5B30A-25F9-46D9-A4CC-43A94BFEB405}
AppName=Airkeep
AppVersion={#AppVersion}
VersionInfoVersion={#GetVersionNumbersString("..\build\Airkeep.exe")}
VersionInfoTextVersion={#AppVersion}
VersionInfoProductTextVersion={#AppVersion}
AppPublisher=Airkeep contributors
AppPublisherURL=https://github.com/Lujker/airkeep
AppSupportURL=https://github.com/Lujker/airkeep/issues
AppUpdatesURL=https://github.com/Lujker/airkeep/releases
DefaultDirName={code:ChooseInstallDir}
UsePreviousAppDir=no
UsePreviousTasks=no
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
OutputDir=..\build\release
OutputBaseFilename=Airkeep-Setup-x64
SetupIconFile=..\build\pulse.ico
UninstallDisplayIcon={app}\Airkeep.ico
WizardStyle=modern
UsePreviousLanguage=no
LanguageDetectionMethod=none
ShowLanguageDialog=yes
Compression=lzma2
SolidCompression=yes
AppMutex=Local\AirkeepDesktop,Local\WslPulseDesktop
CloseApplications=no
RestartApplications=no
ChangesAssociations=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[CustomMessages]
english.MoveFailed=Airkeep could not move the existing installation. Close the monitor and check for conflicting profiles or folders. Existing data will not be merged.
russian.MoveFailed=Не удалось перенести установленную версию. Закройте монитор и проверьте, нет ли второго профиля или папки Airkeep. Данные разных профилей не объединяются.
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
Source: "..\build\pulse.ico"; DestDir: "{app}"; DestName: "Airkeep.ico"; Flags: ignoreversion
Source: "..\build\Airkeep.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\skills\airkeep-mcp\SKILL.md"; DestDir: "{app}\skills\airkeep-mcp"; Flags: ignoreversion
Source: "..\skills\airkeep-mcp\agents\openai.yaml"; DestDir: "{app}\skills\airkeep-mcp\agents"; Flags: ignoreversion
Source: "..\skills\airkeep-mcp\references\examples.md"; DestDir: "{app}\skills\airkeep-mcp\references"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\Airkeep"; Check: ProgramAllowed; Filename: "{app}\Airkeep.exe"; IconFilename: "{app}\Airkeep.ico"; Comment: "Airkeep"; Parameters: "--widget"; AppUserModelID: "Airkeep.Desktop.Monitor"; AppUserModelToastActivatorCLSID: "CC512A59-0496-4FBC-B198-5ED1F445F91A"
Name: "{userdesktop}\Airkeep"; Check: WantsDesktop; Filename: "{app}\Airkeep.exe"; IconFilename: "{app}\Airkeep.ico"; Comment: "Airkeep"; Parameters: "--widget"
Name: "{userstartup}\Airkeep"; Check: LoginAvailable; Filename: "{app}\Airkeep.exe"; IconFilename: "{app}\Airkeep.ico"; Comment: "Airkeep"; Parameters: "--login --widget"; Tasks: login

[Run]
Filename: "{app}\Airkeep.exe"; Parameters: "--widget"; Description: "{cm:LaunchProgram,Airkeep}"; Flags: nowait postinstall skipifsilent

[Code]
const
  PreviousKey = 'Software\WSL Pulse';
  CurrentKey = 'Software\Airkeep';
  PreviousUninstall = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{1DD5B30A-25F9-46D9-A4CC-43A94BFEB405}_is1';
var
  MovedSettings, MovedRoot, MovedImage, MovedBrowser, MigrationFinished: Boolean;
  PriorDirectory, PreviousImage, NewImage, BrowserSource, BrowserDestination: String;

function RenameSettings(Root: Integer; Subkey, NewName: String): Integer;
  external 'RegRenameKey@advapi32.dll stdcall';
function PathAttributes(Path: String): LongWord;
  external 'GetFileAttributesW@kernel32.dll stdcall';

function OldRoot: String;
begin
  Result := ExpandConstant('{localappdata}\WSL Pulse');
end;

function DataRoot: String;
begin
  Result := ExpandConstant('{localappdata}\Airkeep');
end;

function ChooseInstallDir(Param: String): String;
var
  Folder: String;
begin
  Result := DataRoot;
  if RegQueryStringValue(HKCU, PreviousUninstall, 'InstallLocation', Folder) then begin
    Folder := RemoveBackslashUnlessRoot(Folder);
    if (CompareText(Folder, OldRoot) <> 0) and
       (FileExists(Folder + '\Airkeep.exe') or FileExists(Folder + '\WslPulse.exe')) then
      Result := Folder;
  end;
end;

function SafeMove(Source, Target: String): Boolean;
begin
  Result := False;
  if FileOrDirExists(Target) or ((PathAttributes(Source) and $400) <> 0) then Exit;
  Result := RenameFile(Source, Target);
end;

procedure UndoTransition;
begin
  if MovedBrowser then MovedBrowser := not SafeMove(BrowserDestination, BrowserSource);
  if MovedImage then MovedImage := not SafeMove(NewImage, PreviousImage);
  if MovedRoot and not MovedImage and not MovedBrowser then MovedRoot := not SafeMove(DataRoot, OldRoot);
  if MovedSettings then MovedSettings := RenameSettings(HKCU, CurrentKey, 'WSL Pulse') <> 0;
end;

procedure DeinitializeSetup;
begin
  if not MigrationFinished then UndoTransition;
end;

function MoveData: Boolean;
var
  Installed: Boolean;
begin
  Result := False;
  Installed := RegQueryStringValue(HKCU, PreviousUninstall, 'InstallLocation', PriorDirectory);
  PriorDirectory := RemoveBackslashUnlessRoot(PriorDirectory);
  if Installed and FileExists(PriorDirectory + '\WslPulse.exe') then begin
    if CompareText(ExpandConstant('{app}'), ChooseInstallDir('')) <> 0 then Exit;
    if CompareText(PriorDirectory, OldRoot) = 0 then begin
      MovedRoot := SafeMove(OldRoot, DataRoot);
      if not MovedRoot then Exit;
    end;
    PreviousImage := ExpandConstant('{app}\WslPulse.exe');
    NewImage := ExpandConstant('{app}\Airkeep.exe');
    MovedImage := SafeMove(PreviousImage, NewImage);
    if not MovedImage then Exit;
  end;
  BrowserSource := ExpandConstant('{localappdata}\WslPulse\WebActions');
  BrowserDestination := DataRoot + '\WebActions';
  if Installed and DirExists(BrowserSource) then begin
    if not ForceDirectories(DataRoot) then Exit;
    if ((PathAttributes(DataRoot) and $400) <> 0) or
       ((PathAttributes(ExtractFileDir(BrowserSource)) and $400) <> 0) then Exit;
    MovedBrowser := SafeMove(BrowserSource, BrowserDestination);
    if not MovedBrowser then Exit;
  end;
  Result := True;
end;

// Opt-in only. Run the embedded copy command before setup can overwrite the
// old EXE, including on upgrades from a release without an export command.
function CopyAvailable(): Boolean;
begin
  Result := not WizardSilent and (RegKeyExists(HKCU, CurrentKey) or RegKeyExists(HKCU, PreviousKey));
end;

function SaveOptionalCopy(): String;
var
  Code: Integer;
begin
  Result := '';
  if WizardSilent then Exit;
  if not WizardIsTaskSelected('privatecopy') then Exit;
  Result := CustomMessage('CopyInvalid');
  try
    ExtractTemporaryFile('Airkeep.exe');
    if not Exec(ExpandConstant('{tmp}\Airkeep.exe'), '--setup-private-copy',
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
function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := CustomMessage('CopyBusy');
  if CheckForMutexes('Local\WslPulseDesktop,Local\AirkeepDesktop') then Exit;
  Result := CustomMessage('MoveFailed');
  if MovedSettings or MovedRoot or MovedImage or MovedBrowser then Exit;
  if RegKeyExists(HKCU, PreviousKey) then begin
    if RegKeyExists(HKCU, CurrentKey) then Exit;
    MovedSettings := RenameSettings(HKCU, PreviousKey, 'Airkeep') = 0;
    if not MovedSettings then Exit;
  end;
  Result := SaveOptionalCopy();
  if (Result = '') and not MoveData then Result := CustomMessage('MoveFailed');
  if Result <> '' then UndoTransition;
end;

// Do not create a second sign-in shortcut when upgrading.
function LoginAvailable(): Boolean;
begin
  Result := not FileOrDirExists(ExpandConstant('{userstartup}\Airkeep.lnk')) and
            not FileOrDirExists(ExpandConstant('{userstartup}\WSL Pulse.lnk'));
end;

function OwnedLink(Path, ExpectedArgs: String): Boolean;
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
        Result := ((CompareText(Target, ExpandConstant('{app}\Airkeep.exe')) = 0) or
              (MovedImage and (CompareText(Target, PriorDirectory + '\WslPulse.exe') = 0)) or
              (MovedImage and (CompareText(Target, PreviousImage) = 0))) and (Args = ExpectedArgs);
  except
    Log('Could not establish shortcut ownership. Preserving existing item.');
  end;
end;

function OwnedShortcut(Path: String): Boolean;
begin
  Result := OwnedLink(Path, '--widget');
end;

// A disabled sign-in entry is keyed by its file name. Never move a link
// if Windows recorded a choice under either name, or if both links exist.
function BoundLoginName(Name: String): Boolean;
var
  Key: String;
begin
  Key := 'Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\StartupFolder';
  Result := RegValueExists(HKCU, Key, Name) or RegValueExists(HKLM, Key, Name);
end;

procedure UpdateLink(Path, Args: String);
var
  Shell, Link: Variant;
begin
  if not OwnedLink(Path, Args) then Exit;
  try
    Shell := CreateOleObject('WScript.Shell');
    Link := Shell.CreateShortcut(Path);
    Link.TargetPath := ExpandConstant('{app}\Airkeep.exe');
    Link.WorkingDirectory := ExpandConstant('{app}');
    Link.IconLocation := ExpandConstant('{app}\Airkeep.ico,0');
    Link.Description := 'Airkeep';
    Link.Save;
  except
    Log('Could not refresh the existing shortcut.');
  end;
end;

procedure RefreshLoginBrand;
var
  OldLink, NewLink, Current: String;
begin
  OldLink := ExpandConstant('{userstartup}\WSL Pulse.lnk');
  NewLink := ExpandConstant('{userstartup}\Airkeep.lnk');
  Current := NewLink;
  if not FileOrDirExists(NewLink) then begin
    if not OwnedLink(OldLink, '--login --widget') then Exit;
    Current := OldLink;
    if not BoundLoginName('WSL Pulse.lnk') and not BoundLoginName('Airkeep.lnk') then
      if RenameFile(OldLink, NewLink) then Current := NewLink;
  end;
  UpdateLink(Current, '--login --widget');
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
    MigrationFinished := True;
    if MovedBrowser then RemoveDir(ExtractFileDir(BrowserSource));
    RefreshLoginBrand;
    UpdateLink(ExpandConstant('{userappdata}\Microsoft\Internet Explorer\Quick Launch\User Pinned\TaskBar\Airkeep.lnk'), '--widget');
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
  RegQueryStringValue(HKCU, 'Software\Airkeep', 'NativeStartup.v1', Entries);
  RegQueryStringValue(HKCU, 'Software\Airkeep', 'Sequence.v1', Steps);
  if ((Entries <> '') and (Entries <> '[]')) or (Pos('systemd/', Steps) > 0) then
    Result := SuppressibleMsgBox(CustomMessage('PendingStartup'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES;
  if Result and RegKeyExists(HKLM, 'SYSTEM\CurrentControlSet\Services\AirkeepPrivileged') then
  begin
    Result := SuppressibleMsgBox(CustomMessage('ServiceRemoval'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES;
    if Result then
    begin
      Result := Exec(ExpandConstant('{app}\Airkeep.exe'), '--pulse-uninstall-service', '', SW_SHOWNORMAL, ewWaitUntilTerminated, Code) and (Code = 0);
      if not Result then
        SuppressibleMsgBox(CustomMessage('ServiceFailed'), mbError, MB_OK, IDOK);
    end;
  end;
end;
