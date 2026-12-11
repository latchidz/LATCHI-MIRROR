// TEST FIXTURE ONLY, Apache-2.0. Never included as a runtime in the installer.
// Simulated adb + client exercise the REAL session manager process flow.
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
namespace fs=std::filesystem;
static fs::path dir;
static std::string read(const char*name){std::ifstream in(dir/name);std::string s;std::getline(in,s);return s;}
static void write(const char*name,const std::string&s){std::ofstream(dir/name)<<s;}
static void record(const std::string&s){std::ofstream(dir/"events.log",std::ios::app)<<s<<"\n";}
static std::string narrow(const std::wstring&s){return std::string(s.begin(),s.end());}
int wmain(int argc,wchar_t**argv){
 wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);fs::path path(exe);dir=path.parent_path();
 std::vector<std::string>a;for(int i=1;i<argc;++i)a.push_back(narrow(argv[i]));
 std::string mode=read("mode.txt");int phase=0;try{phase=std::stoi(read("phase.txt"));}catch(...){}
 if(path.filename()==L"scrcpy.exe"){
  std::string serial;bool hid=false;
  for(auto s:a){if(s.rfind("--serial=",0)==0)serial=s.substr(9);else if(s=="--gamepad=uhid")hid=true;else if(s.rfind("--window-title=",0)!=0){record("FORBIDDEN-ARG "+s);return 1;}}
  if(!hid||serial.empty()){record("BAD-ARGS");return 1;}
  record("CLIENT "+serial);
  if(phase==0&&serial=="USB-TARGET"){write("phase.txt","1");return 2;}
  if(phase==1&&serial=="192.168.1.9:37001"){
   MSG msg;PeekMessageW(&msg,nullptr,WM_USER,WM_USER,PM_NOREMOVE);write("phase.txt","2");
   while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;
  }
  if(phase==2&&serial=="USB-TARGET")return 0;
  record("WRONG-CLIENT");return 1;
 }
 if(a==std::vector<std::string>{"devices","-l"}){
  std::cout<<"List of devices attached\nUSB-OTHER device product:other\n";
  if(phase!=1)std::cout<<"USB-TARGET device product:ace5\n";
  if(read("connected.txt")=="1")std::cout<<"192.168.1.9:37001 device\n";
  return 0;
 }
 if(a==std::vector<std::string>{"mdns","services"}){std::cout<<"List of discovered mdns services\nadb-TEST-PHONE _adb-tls-connect._tcp 192.168.1.9:37001\nother _adb-tls-connect._tcp 192.168.1.8:38001\n";return 0;}
 if(a.size()==2&&a[0]=="connect"){record("CONNECT "+a[1]);write("connected.txt","1");std::cout<<"connected to "<<a[1]<<"\n";return 0;}
 if(a.size()>=3&&a[0]=="-s"){
  auto serial=a[1];if(serial=="USB-OTHER"||serial=="192.168.1.8:38001")record("WRONG-DEVICE-QUERIED");
  bool present=(serial=="USB-TARGET"&&phase!=1)||(serial=="192.168.1.9:37001"&&read("connected.txt")=="1");
  if(!present){std::cout<<"error: device not found\n";return 1;}
  if(a[2]=="get-state"){std::cout<<"device\n";return 0;}
  if(a[2]=="shell"){
   std::cout<<((mode=="mismatch"&&serial.find(':')!=std::string::npos)?"DIFFERENT":"STABLE-TARGET")<<"\nace5\nOnePlus\n14\n34\n37001\n";return 0;
  }
 }
 std::cout<<"unsupported fixture command\n";return 1;
}
