// Verification-only fault injector. Never bundled as the application engine.
#include <windows.h>
#include <cstdio>
#include <string>
#include <cwchar>
static std::wstring env(const wchar_t *key){wchar_t b[32768];DWORD n=GetEnvironmentVariableW(key,b,32768);return std::wstring(b,n);}
static void append(const std::wstring&path,const std::wstring&line){
 int n=WideCharToMultiByte(CP_UTF8,0,line.data(),static_cast<int>(line.size()),nullptr,0,nullptr,nullptr);
 std::string b(static_cast<size_t>(n),'\0');WideCharToMultiByte(CP_UTF8,0,line.data(),static_cast<int>(line.size()),b.data(),n,nullptr,nullptr);
 HANDLE h=CreateFileW(path.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)ExitProcess(99);
 DWORD written;WriteFile(h,b.data(),static_cast<DWORD>(b.size()),&written,nullptr);CloseHandle(h);
}
int wmain(int argc,wchar_t**argv){
 bool probe=false;std::wstring args;
 for(int i=1;i<argc;++i){if(!wcscmp(argv[i],L"--list-encoders"))probe=true;args+=L" "+std::wstring(argv[i]);}
 std::wstring scenario=env(L"LATCHI_FAULT_SCENARIO"),path=env(L"LATCHI_FAULT_RECEIPT");
 puts("LATCHI_DEVICE_SERIAL=ONEPLUS-TEST123");fflush(stdout);
 append(path,(probe?L"PROBE":L"RUN")+args+L"\n");
 if(probe){
  if(scenario==L"probe-permission"){puts("ERROR: unauthorized");return 1;}
  puts("--video-codec=h264 --video-encoder='OMX.qcom.video.encoder.avc'\n--video-codec=h264 --video-encoder='c2.qti.avc.encoder'\n--video-codec=h265 --video-encoder='c2.qti.hevc.encoder'");return 0;
 }
 std::wstring state=env(L"LATCHI_FAULT_COUNTER");int count=0;
 FILE *f=_wfopen(state.c_str(),L"r");if(f){if(fscanf(f,"%d",&count)!=1)count=0;fclose(f);}++count;
 f=_wfopen(state.c_str(),L"w");if(!f)return 98;fprintf(f,"%d",count);fclose(f);
 if(scenario==L"hang"&&count==1){
  WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=DefWindowProcW;cls.lpszClassName=L"LATCHIFaultWindow";
  RegisterClassW(&cls);CreateWindowW(cls.lpszClassName,L"LATCHI verification ONLY - deliberate hung fixture",WS_OVERLAPPEDWINDOW|WS_VISIBLE,0,0,320,200,nullptr,nullptr,cls.hInstance,nullptr);
  Sleep(45000);return 97; // Intentionally no message pump. The actual launcher must recover.
 }
 if(scenario==L"always75"||(scenario==L"recover-two"&&count<=2)){puts("LATCHI: requesting renderer/session recovery");return 75;}
 if(scenario==L"permission"){puts("ERROR: unauthorized / INJECT_EVENTS SecurityException");return 1;}
 if(scenario==L"crash"&&count==1)ExitProcess(0xC0000005UL);
 puts("LATCHI fixture: normal user exit");return 0;
}
