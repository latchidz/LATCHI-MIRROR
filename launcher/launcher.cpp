// LATCHI Mirror Original Edition1.0.0, Apache-2.0.
// A tiny USB/UHID launcher only. No profiles, encoder overrides, retries,
// watchdog, input filter, deadzone, network upload or old preference loading.
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <vector>

static std::wstring base;
static std::wstring join(const std::wstring&a,const std::wstring&b){return a+L"\\"+b;}
static std::wstring quote(const std::wstring&s){
 std::wstring o=L"\"";size_t n=0;
 for(wchar_t c:s){if(c==L'\\'){++n;continue;}o.append(c==L'\"'?n*2+1:n,L'\\');n=0;o+=c;}
 o.append(n*2,L'\\');return o+L'\"';
}
static std::wstring command(const std::vector<std::wstring>&args){
 std::wstring s;for(const auto&a:args){if(!s.empty())s+=L' ';s+=quote(a);}return s;
}
static std::vector<std::wstring> session_args(){
 return {join(base,L"scrcpy.exe"),L"--select-usb",L"--gamepad=uhid",
         L"--window-title=LATCHI Mirror Original 1.0.0"};
}
static bool write(const std::wstring&p,const std::wstring&s){
 int n=WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0,nullptr,nullptr);
 std::string b(static_cast<size_t>(n),'\0');
 WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),b.data(),n,nullptr,nullptr);
 HANDLE h=CreateFileW(p.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return false;
 DWORD done=0;bool ok=WriteFile(h,b.data(),static_cast<DWORD>(b.size()),&done,nullptr)&&done==b.size();CloseHandle(h);return ok;
}
static DWORD run(const std::vector<std::wstring>&args,const std::wstring&log,bool test){
 SECURITY_ATTRIBUTES sa={sizeof(sa),nullptr,TRUE};
 HANDLE out=CreateFileW(log.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 HANDLE in=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(out==INVALID_HANDLE_VALUE||in==INVALID_HANDLE_VALUE){if(out!=INVALID_HANDLE_VALUE)CloseHandle(out);if(in!=INVALID_HANDLE_VALUE)CloseHandle(in);return 1;}
 // Official supported environment variables; pin adjacent official dependencies.
 SetEnvironmentVariableW(L"ADB",join(base,L"adb.exe").c_str());
 SetEnvironmentVariableW(L"SCRCPY_SERVER_PATH",join(base,L"scrcpy-server").c_str());
 STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=in;si.hStdOutput=si.hStdError=out;PROCESS_INFORMATION pi{};
 std::wstring cmd=command(args);
 BOOL ok=CreateProcessW(args[0].c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,base.c_str(),&si,&pi);
 CloseHandle(out);CloseHandle(in);if(!ok)return 1;CloseHandle(pi.hThread);
 DWORD waited=WaitForSingleObject(pi.hProcess,test?30000:INFINITE),code=1;
 if(test&&waited==WAIT_TIMEOUT){TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,2000);}
 GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hProcess);return code;
}
static int self_test(const std::wstring&path){
 unsigned checks=0,failed=0;auto check=[&](bool b){++checks;if(!b)++failed;};
 auto a=session_args();check(a.size()==4);check(a[1]==L"--select-usb");check(a[2]==L"--gamepad=uhid");
 auto cmd=command(a);for(const auto*s:{L"--video-",L"--audio-",L"--max-",L"--hwdec",L"--render-driver",L"--stay-awake",L"--keep-active"})check(cmd.find(s)==std::wstring::npos);
 std::vector<std::wstring> inputs={L"C:\\a folder\\app.exe",L"",L"hello world",L"quote\"test",L"C:\\trailing\\",L"phone; & not-a-shell",L"مسار عربي"};
 int count=0;wchar_t**parsed=CommandLineToArgvW(command(inputs).c_str(),&count);
 check(parsed&&count==static_cast<int>(inputs.size()));
 if(parsed){for(int i=0;i<count;++i)check(parsed[i]==inputs[static_cast<size_t>(i)]);LocalFree(parsed);}
 check(sizeof(void*)==8);
 std::wstring s=L"{\"product\":\"LATCHI Mirror Original\",\"version\":\"1.0.0\",\"arch\":\"x64\",\"checks\":"+std::to_wstring(checks)+L",\"failures\":"+std::to_wstring(failed)+L",\"stock_usb_uhid_only\":true}\n";
 return write(path,s)&&!failed?0:1;
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
 wchar_t module[32768];DWORD n=GetModuleFileNameW(nullptr,module,32768);
 if(!n||n>=32768)return 1;
 base=std::wstring(module,n);base.resize(base.find_last_of(L"\\/"));
 int argc=0;wchar_t**argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 for(int i=1;argv&&i<argc;++i){std::wstring s=argv[i];
  if(s.rfind(L"--self-test=",0)==0){int r=self_test(s.substr(12));LocalFree(argv);return r;}
  if(s.rfind(L"--test-child=",0)==0){DWORD r=run({join(base,L"scrcpy.exe"),L"--version"},s.substr(13),true);LocalFree(argv);return static_cast<int>(r);}
 }
 if(argv)LocalFree(argv);
 wchar_t local[MAX_PATH];if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,local)))return 1;
 std::wstring dir=join(local,L"LATCHI");CreateDirectoryW(dir.c_str(),nullptr);dir=join(dir,L"MirrorOriginal");CreateDirectoryW(dir.c_str(),nullptr);
 std::wstring log=join(dir,L"last-session.log");DWORD code=run(session_args(),log,false);
 if(code){
  std::wstring message=L"La session USB/UHID s'est arretee.\n\nExtrayez tout le ZIP, connectez le telephone par USB et acceptez l'autorisation.\nLa manette doit etre connectee au PC. Android doit autoriser UHID et l'application doit prendre en charge les manettes.\n\nAucune modification de ROM ni reprise automatique.\nOuvrir le journal LOCAL ? Il peut contenir le numero de serie du telephone.";
  if(MessageBoxW(nullptr,message.c_str(),L"LATCHI Mirror Original 1.0.0",MB_YESNO|MB_ICONWARNING)==IDYES)
   ShellExecuteW(nullptr,L"open",L"notepad.exe",quote(log).c_str(),nullptr,SW_SHOW);
 }
 return static_cast<int>(code);
}
