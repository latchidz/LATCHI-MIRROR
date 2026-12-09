// LATCHI Mirror 1.2.0. New code Apache-2.0; native Windows x64 only.
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cwchar>

namespace {
constexpr int ID_PROFILE=101, ID_FIT=102, ID_FULLSCREEN=103, ID_AUDIO=104,
 ID_RENDER=105, ID_USB=106, ID_GUARD=107, ID_SERIAL=108, ID_START=110,
 ID_DEMO=111, ID_LOG=112, ID_HELP=113, ID_DEVICE=114, ID_INPUT=115,
 ID_DEADZONE=116, ID_RECOVER=117, ID_STOCK=118;
constexpr unsigned MAX_RETRIES=3;
const wchar_t *CLASS_NAME=L"LATCHI_Mirror_Launcher_x64_1_2";
HWND window,profileBox,fitBox,renderBox,fullBox,audioBox,usbBox,guardBox,
 serialEdit,startButton,demoButton,stockButton,deviceBox,inputBox,deadzoneBox,recoverBox,statusLabel;
HBRUSH background;
HFONT normalFont,headingFont,smallFont;
HANDLE child=nullptr;
DWORD childPid=0;
ULONGLONG lastHangCheck=0,hangBegan=0;
std::wstring baseDir,dataDir,logPath,iniPath,probePath;
int dpi=96;
bool headless=false;
DWORD finalCode=0;
enum class Phase { Idle, Probe, Runtime, RetryDelay };
Phase phase=Phase::Idle;
ULONGLONG phaseStarted=0;
struct Profile { const wchar_t *name,*size,*fps,*bitrate; bool audio; };
const Profile profiles[]={
 {L"Rapide / jeu - 960 / 60 fps / 4 Mb/s",L"960",L"60",L"4M",true},
 {L"Ultra leger - 640 / 30 fps / 1.5 Mb/s",L"640",L"30",L"1500K",false},
 {L"Equilibre - 1280 / 60 fps / 6 Mb/s",L"1280",L"60",L"6M",true},
 {L"Qualite - 1920 / 60 fps / 10 Mb/s",L"1920",L"60",L"10M",true},
};
const int deadzones[]={12,8,18,24,0};
struct Settings {
 int profile=0,fit=0,renderer=0,input=0,deadzone=12;
 bool full=true,audio=true,usb=true,stats=true,recover=false,oneplus=false,official=false;
 std::wstring serial,encoder;
};
Settings active;
std::vector<std::wstring> detectedEncoders;
unsigned retryCount=0;
bool demonstration=false;

int scale(int n){return MulDiv(n,dpi,96);}
std::wstring join(const std::wstring&a,const std::wstring&b){return a+L"\\"+b;}
bool exists(const std::wstring&p){DWORD a=GetFileAttributesW(p.c_str());return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);}
std::wstring quote(const std::wstring&s){
 std::wstring out=L"\"";size_t slashes=0;
 for(wchar_t c:s){if(c==L'\\'){++slashes;continue;}
  out.append(c==L'\"'?slashes*2+1:slashes,L'\\');slashes=0;out+=c;}
 out.append(slashes*2,L'\\');out+=L'\"';return out;
}
std::wstring command(const std::vector<std::wstring>&args){
 std::wstring out;for(const auto&a:args){if(!out.empty())out+=L' ';out+=quote(a);}return out;
}
bool writeUtf8(const std::wstring&path,const std::wstring&s){
 int n=WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0,nullptr,nullptr);
 std::string bytes(static_cast<size_t>(n),'\0');
 WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),bytes.data(),n,nullptr,nullptr);
 HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return false;
 DWORD done=0;bool ok=WriteFile(h,bytes.data(),static_cast<DWORD>(bytes.size()),&done,nullptr)&&done==bytes.size();
 CloseHandle(h);return ok;
}
std::string readLog(const std::wstring&path){
 HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return {};
 LARGE_INTEGER size{};if(!GetFileSizeEx(h,&size)){CloseHandle(h);return {};}
 // Inspect only the tail of a long local diagnostic log, never upload it.
 DWORD length=static_cast<DWORD>(std::min<LONGLONG>(size.QuadPart,1024*1024));
 if(size.QuadPart>length){LARGE_INTEGER offset{};offset.QuadPart=size.QuadPart-length;SetFilePointerEx(h,offset,nullptr,FILE_BEGIN);}
 std::string out(length,'\0');DWORD got=0;
 if(!ReadFile(h,out.data(),length,&got,nullptr))got=0;
 CloseHandle(h);out.resize(got);return out;
}
void appendNote(const std::wstring&path,const std::string&text){
 HANDLE h=CreateFileW(path.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h!=INVALID_HANDLE_VALUE){DWORD done=0;WriteFile(h,text.data(),static_cast<DWORD>(text.size()),&done,nullptr);CloseHandle(h);}
}
void initializePaths(){
 wchar_t path[32768];DWORD n=GetModuleFileNameW(nullptr,path,32768);
 baseDir=std::wstring(path,n);baseDir.resize(baseDir.find_last_of(L"\\/"));
 wchar_t local[MAX_PATH];
 if(SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,local)))dataDir=join(local,L"LATCHI");
 else{GetTempPathW(MAX_PATH,local);dataDir=join(local,L"LATCHI");}
 CreateDirectoryW(dataDir.c_str(),nullptr);dataDir=join(dataDir,L"Mirror");CreateDirectoryW(dataDir.c_str(),nullptr);
 logPath=join(dataDir,L"last-session.log");iniPath=join(dataDir,L"launcher.ini");probePath=join(dataDir,L"encoder-probe.log");
}
int pref(const wchar_t*key,int fallback){return static_cast<int>(GetPrivateProfileIntW(L"Launcher",key,fallback,iniPath.c_str()));}
int choice(const wchar_t*key,int fallback,int count){int n=pref(key,fallback);return n>=0&&n<count?n:fallback;}
void savePref(const wchar_t*key,int value){wchar_t v[24];swprintf(v,24,L"%d",value);WritePrivateProfileStringW(L"Launcher",key,v,iniPath.c_str());}
int selection(HWND w,int fallback=0){LRESULT n=SendMessageW(w,CB_GETCURSEL,0,0);return n==CB_ERR?fallback:static_cast<int>(n);}
bool checked(HWND w){return SendMessageW(w,BM_GETCHECK,0,0)==BST_CHECKED;}
void showError(const std::wstring&message){
 if(headless){appendNote(logPath,"\nLATCHI: headless session failed; open launcher / Journal for details.\n");return;}
 MessageBoxW(window,message.c_str(),L"LATCHI Mirror 1.2.0",MB_OK|MB_ICONWARNING);
}
void targetArgs(std::vector<std::wstring>&a,const Settings&s){
 if(!s.serial.empty()){a.push_back(L"--serial");a.push_back(s.serial);}else if(s.usb)a.push_back(L"--select-usb");
}
std::vector<std::wstring> arguments(Settings s){
 if(s.profile<0||s.profile>3)s.profile=0;
 const auto&p=profiles[s.profile];
 std::vector<std::wstring>a={join(baseDir,s.official?L"scrcpy-official.exe":L"scrcpy.exe"),L"--video-codec=h264",
  std::wstring(L"--max-size=")+p.size,std::wstring(L"--max-fps=")+p.fps,
  std::wstring(L"--video-bit-rate=")+p.bitrate,L"--video-buffer=0",
  L"--no-mipmaps",
  L"--no-window-aspect-ratio-lock",L"--no-terminal-title",
  s.official?L"--window-title=scrcpy officiel / comparaison":L"--window-title=LATCHI Mirror 1.2.0"};
 // The original engine has no LATCHI cover/HUD extensions.
 if(!s.official)a.push_back(s.fit==1?L"--render-fit=cover":s.fit==2?L"--render-fit=stretched":L"--render-fit=letterbox");
 if(s.renderer==1){a.push_back(L"--render-driver=opengl");a.push_back(L"--hwdec=disabled");}
 else if(s.renderer==2){a.push_back(L"--render-driver=software");a.push_back(L"--hwdec=disabled");}
 else if(s.renderer==3||s.renderer==4){a.push_back(L"--render-driver=direct3d11");a.push_back(s.renderer==3?L"--hwdec=disabled":L"--hwdec=auto");}
 else a.push_back(L"--hwdec=auto"); // Let SDL/upstream select the renderer, do not force D3D11.
 if(s.full)a.push_back(L"--fullscreen");
 if(!s.audio)a.push_back(L"--no-audio"); // Preserve the official audio defaults.
 if(s.stats)a.push_back(L"--print-fps");
 if(s.input!=1)a.push_back(L"--no-mouse-hover");
 if(s.input==0)a.push_back(L"--gamepad=uhid");
 else if(s.input==1)a.push_back(L"--no-control");
 else a.push_back(L"--gamepad=disabled");
 // No synthetic keep-active input, forced codec options, screen-off or
 // vendor encoder by default. The phone/OS chooses its own encoder.
 a.push_back(L"--no-clipboard-autosync");
 if(!s.encoder.empty())a.push_back(L"--video-encoder="+s.encoder);
 targetArgs(a,s);return a;
}
std::vector<std::wstring> parseEncoders(const std::string&log){
 std::vector<std::wstring> result;
 size_t begin=0;
 while(begin<log.size()){
  size_t end=log.find('\n',begin);if(end==std::string::npos)end=log.size();
  std::string line=log.substr(begin,end-begin);begin=end+1;
  if(line.find("--video-codec=h264")==std::string::npos)continue;
  const std::string marker="--video-encoder=";size_t pos=line.find(marker);if(pos==std::string::npos)continue;
  pos+=marker.size();char delimiter=pos<line.size()&&(line[pos]=='\''||line[pos]=='\"')?line[pos++]:0;
  std::string name;
  while(pos<line.size()){
   char c=line[pos++];if((delimiter&&c==delimiter)||(!delimiter&&(c==' '||c=='\r'||c=='\t')))break;
   name+=c;
  }
  if(name.empty()||name.size()>127||name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-")!=std::string::npos)continue;
  std::wstring wide(name.begin(),name.end());
  if(std::find(result.begin(),result.end(),wide)==result.end())result.push_back(wide);
 }
 // Select Qualcomm only when the PHONE actually listed it. Other SoCs keep Auto.
 auto rank=[](const std::wstring&n){return n==L"c2.qti.avc.encoder"?0:n==L"OMX.qcom.video.encoder.avc"?1:2;};
 std::stable_sort(result.begin(),result.end(),[&](const auto&a,const auto&b){return rank(a)<rank(b);});
 result.erase(std::remove_if(result.begin(),result.end(),[&](const auto&n){return rank(n)>1;}),result.end());
 return result;
}
std::wstring parseSerial(const std::string&log){
 const std::string marker="LATCHI_DEVICE_SERIAL=";size_t pos=log.find(marker);
 if(pos==std::string::npos)return {};
 pos+=marker.size();size_t end=log.find_first_of(" \t\r\n",pos);
 std::string value=log.substr(pos,end==std::string::npos?std::string::npos:end-pos);
 if(value.empty()||value.size()>200||value.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._:-[]%")!=std::string::npos)return {};
 return std::wstring(value.begin(),value.end());
}
bool retryable(DWORD code,const std::string&log,unsigned used,bool enabled){
 if(!enabled||used>=MAX_RETRIES||code==0)return false;
 if(code==75||code==2||code>=0xC0000000UL)return true;
 for(const auto*text:{"unauthorized","more than one","INJECT_EVENTS","no devices","No Android devices","Could not find any","SecurityException"})
  if(log.find(text)!=std::string::npos)return false;
 for(const auto*text:{"Decoder error","Decoding (video) failed","Frame update failed","Could not render",
   "render presentation failed","Could not create renderer","Capture/encoding error","Video encoding error",
   "Encoding error","Could not open codec","Could not create video encoder","Unknown encoder","Demuxer error"})
  if(log.find(text)!=std::string::npos)return true;
 return false;
}
void applyFallback(Settings&s,unsigned attempt,const std::vector<std::wstring>&encoders){
 if(attempt==1){if(s.renderer==0)s.renderer=3;}
 else if(attempt==2){s.renderer=1;if(s.profile!=1)s.profile=0;s.encoder=encoders.size()>1?encoders[1]:L"";}
 else if(attempt>=3){s.renderer=2;s.profile=1;s.encoder=L"";}
}
bool run(const std::vector<std::wstring>&args,const std::wstring&output,bool append){
 if(child)return false;
 for(const wchar_t*file:{L"scrcpy.exe",L"scrcpy-server",L"SDL3.dll",L"adb.exe"})
  if(!exists(join(baseDir,file))){showError(std::wstring(L"Fichier manquant: ")+file+L"\nExtrayez TOUT le ZIP avant de lancer l'application.");return false;}
 // Retire the old catch-up code completely; decoder.c/h are upstream exact.
 SetEnvironmentVariableW(L"LATCHI_LATENCY_GUARD",L"0");
 SetEnvironmentVariableW(L"LATCHI_AUTO_RECOVER",active.recover&&!active.official?L"1":L"0");
 SetEnvironmentVariableW(L"LATCHI_GAMEPAD_DEADZONE",std::to_wstring(active.deadzone).c_str());
 SetEnvironmentVariableW(L"ADB",join(baseDir,L"adb.exe").c_str());
 SetEnvironmentVariableW(L"SCRCPY_SERVER_PATH",join(baseDir,L"scrcpy-server").c_str());
 SECURITY_ATTRIBUTES sa={sizeof(sa),nullptr,TRUE};
 HANDLE log=CreateFileW(output.c_str(),append?FILE_APPEND_DATA:GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,append?OPEN_ALWAYS:CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(log==INVALID_HANDLE_VALUE||input==INVALID_HANDLE_VALUE){if(log!=INVALID_HANDLE_VALUE)CloseHandle(log);if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);showError(L"Impossible de creer le journal local.");return false;}
 STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;si.hStdInput=input;si.hStdOutput=log;si.hStdError=log;
 PROCESS_INFORMATION pi{};std::wstring cmd=command(args);
 BOOL ok=CreateProcessW(args[0].c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,baseDir.c_str(),&si,&pi);
 DWORD error=GetLastError();CloseHandle(log);CloseHandle(input);
 if(!ok){showError(L"Impossible de lancer le moteur x64. Erreur Windows: "+std::to_wstring(error));return false;}
 child=pi.hProcess;childPid=pi.dwProcessId;lastHangCheck=hangBegan=0;
 CloseHandle(pi.hThread);phaseStarted=GetTickCount64();return true;
}
void finish(DWORD code){
 phase=Phase::Idle;KillTimer(window,1);finalCode=code;
 EnableWindow(startButton,TRUE);EnableWindow(demoButton,TRUE);EnableWindow(stockButton,TRUE);
 SetWindowTextW(statusLabel,code?L"Session interrompue : consultez Journal. Aucun changement de ROM requis.":L"Pret / aucune telemetrie / journaux uniquement sur ce PC.");
 if(headless){DestroyWindow(window);return;}
 ShowWindow(window,SW_SHOW);SetForegroundWindow(window);
 if(code)showError(L"La session est interrompue. Les reprises automatiques sont limitees (3 maximum).\n\nGardez le telephone deverrouille et son ecran allume. Verifiez le cable/port USB et l'autorisation RSA.\n\nManette sur le telephone: choisissez 'Telephone / image seule'. Manette sur PC: choisissez UHID.\n\nJournal peut aider a identifier la cause; il ne prouve pas un diagnostic. Ne partagez pas le journal sans masquer les identifiants du telephone.");
}
bool startRuntime(){
 phase=Phase::Runtime;
 if(!run(demonstration?std::vector<std::wstring>{join(baseDir,L"scrcpy.exe"),L"--mirror-demo"}:arguments(active),logPath,retryCount>0))return false;
 if(!headless)ShowWindow(window,SW_HIDE);
 return true;
}
struct ChildWindowSearch { DWORD pid; HWND found; };
BOOL CALLBACK findChildWindow(HWND h,LPARAM param){
 auto *search=reinterpret_cast<ChildWindowSearch*>(param);DWORD pid=0;
 GetWindowThreadProcessId(h,&pid);
 if(pid==search->pid&&IsWindowVisible(h)&&GetWindow(h,GW_OWNER)==nullptr){search->found=h;return FALSE;}
 return TRUE;
}
void checkHungChild(){
 ULONGLONG now=GetTickCount64();
 if(phase!=Phase::Runtime||demonstration||!active.recover||now-phaseStarted<8000||now-lastHangCheck<2000)return;
 lastHangCheck=now;ChildWindowSearch search{childPid,nullptr};EnumWindows(findChildWindow,reinterpret_cast<LPARAM>(&search));
 if(!search.found){hangBegan=0;return;} // No mirror window yet, not evidence of a hang.
 DWORD_PTR result=0;SetLastError(0);
 if(SendMessageTimeoutW(search.found,WM_NULL,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,150,&result)){
  hangBegan=0;return;
 }
 if(GetLastError()!=ERROR_TIMEOUT)return;
 if(!hangBegan){hangBegan=now;return;}
 if(now-hangBegan>=6000)PostMessageW(search.found,WM_CLOSE,0,0);
 if(now-hangBegan>=8000){
  appendNote(logPath,"\nLATCHI: owned mirror window unresponsive for >=8s; graceful close did not answer. Rebuilding only this client.\n");
  // Never terminate adb, a game, another mirror or any process on the phone.
  TerminateProcess(child,75);hangBegan=0;
 }
}
void onTimer(){
 if(phase==Phase::RetryDelay){
  if(GetTickCount64()-phaseStarted>=1500&&!startRuntime())finish(1);
  return;
 }
 if(!child)return;
 DWORD state=WaitForSingleObject(child,0);
 if(state!=WAIT_OBJECT_0){
  checkHungChild();
  if(phase==Phase::Probe&&GetTickCount64()-phaseStarted>25000){
   // Only our finite encoder-query client, NEVER adb kill-server / global phone processes.
   TerminateProcess(child,1);WaitForSingleObject(child,2000);CloseHandle(child);child=nullptr;
   appendNote(logPath,"LATCHI: encoder discovery timed out (25s); no gameplay session started.\n");finish(1);
  }
  return;
 }
 DWORD code=1;GetExitCodeProcess(child,&code);CloseHandle(child);child=nullptr;
 if(phase==Phase::Probe){
  std::string probe=readLog(probePath);
  if(code){appendNote(logPath,"LATCHI: encoder discovery failed; no automatic input injected.\n"+probe);finish(code);return;}
  if(active.serial.empty())active.serial=parseSerial(probe);
  detectedEncoders=parseEncoders(probe);
  active.encoder=detectedEncoders.empty()?L"":detectedEncoders[0];
  if(!startRuntime())finish(1);
  return;
 }
 std::string log=readLog(logPath);
 if(active.serial.empty())active.serial=parseSerial(log);
 if(!demonstration&&!active.serial.empty()&&retryable(code,log,retryCount,active.recover)){
  ++retryCount;if(code!=2)applyFallback(active,retryCount,detectedEncoders);
  appendNote(logPath,"\nLATCHI: bounded recovery "+std::to_string(retryCount)+"/3, previous exit="+std::to_string(code)+".\n");
  SetWindowTextW(statusLabel,L"Reprise de la session avec un chemin de compatibilite... (3 maximum)");
  if(!headless)ShowWindow(window,SW_SHOW);
  phase=Phase::RetryDelay;phaseStarted=GetTickCount64();return;
 }
 finish(code);
}
HWND control(const wchar_t*cls,const wchar_t*label,DWORD style,int id,int x,int y,int w,int h){
 HWND c=CreateWindowExW((style&WS_BORDER)?WS_EX_CLIENTEDGE:0,cls,label,WS_CHILD|WS_VISIBLE|style,scale(x),scale(y),scale(w),scale(h),window,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
 SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(normalFont),TRUE);return c;
}
void label(const wchar_t*s,int x,int y,int w,int h,bool small=false){HWND c=control(L"STATIC",s,SS_LEFT,0,x,y,w,h);if(small)SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(smallFont),TRUE);}
HWND checkbox(const wchar_t*s,int id,int x,int y,int w,bool value){HWND c=control(L"BUTTON",s,BS_AUTOCHECKBOX|WS_TABSTOP,id,x,y,w,25);SendMessageW(c,BM_SETCHECK,value?BST_CHECKED:BST_UNCHECKED,0);return c;}
HWND combo(int id,int x,int y,int w=532){return control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,id,x,y,w,220);}
void add(HWND c,const wchar_t*s){SendMessageW(c,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));}
void makeControls(){
 normalFont=CreateFontW(-scale(16),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 smallFont=CreateFontW(-scale(13),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 headingFont=CreateFontW(-scale(34),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 HWND title=control(L"STATIC",L"LATCHI  Mirror",SS_LEFT,0,28,18,520,47);SendMessageW(title,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont),TRUE);
 label(L"1.2.0 / VIDEO UPSTREAM / USB / WINDOWS X64",30,69,532,21,true);
 label(L"01 / Telephone et performance",28,102,532,23);
 deviceBox=combo(ID_DEVICE,28,131);add(deviceBox,L"Tous constructeurs - encodeur automatique du telephone (conseille)");add(deviceBox,L"Avance Qualcomm - essayer un encodeur reellement annonce");SendMessageW(deviceBox,CB_SETCURSEL,choice(L"DeviceV12",0,2),0);
 profileBox=combo(ID_PROFILE,28,170);for(const auto&p:profiles)add(profileBox,p.name);SendMessageW(profileBox,CB_SETCURSEL,choice(L"ProfileV12",0,4),0);
 label(L"02 / Manette et protection contre les commandes bloquees",28,216,532,23);
 inputBox=combo(ID_INPUT,28,245);add(inputBox,L"Manette sur PC - USB/Bluetooth PC vers UHID Android");add(inputBox,L"Manette sur le TELEPHONE - image seule, aucun controle PC");add(inputBox,L"Clavier / souris PC uniquement - manette PC desactivee");SendMessageW(inputBox,CB_SETCURSEL,choice(L"InputV11",0,3),0);
 label(L"Zone morte des sticks (anti-derive, sans tampon d'entree)",28,283,532,20,true);
 deadzoneBox=combo(ID_DEADZONE,28,308);for(const auto*s:{L"12 % - recommande",L"8 % - plus sensible",L"18 % - derive prononcee",L"24 % - derive forte",L"0 % - valeurs brutes"})add(deadzoneBox,s);SendMessageW(deadzoneBox,CB_SETCURSEL,choice(L"DeadzoneV11",0,5),0);
 label(L"03 / Affichage",28,354,532,23);
 fitBox=combo(ID_FIT,28,383);add(fitBox,L"Image entiere - proportions respectees (bordures possibles)");add(fitBox,L"Remplir - proportions respectees, bords coupes");add(fitBox,L"Etirer - remplit l'ecran mais deforme l'image");SendMessageW(fitBox,CB_SETCURSEL,choice(L"Fit",0,3),0);
 fullBox=checkbox(L"Plein ecran au demarrage",ID_FULLSCREEN,28,422,280,pref(L"Fullscreen",1)!=0);
 audioBox=checkbox(L"Son du telephone",ID_AUDIO,330,422,230,pref(L"Audio",1)!=0);
 label(L"04 / Compatibilite et reprise",28,465,532,23);
 renderBox=combo(ID_RENDER,28,494);add(renderBox,L"Auto officiel - rendu et decodage choisis comme scrcpy");add(renderBox,L"OpenGL + decodage logiciel - comparer les pilotes");add(renderBox,L"Secours CPU complet - lent, dernier recours seulement");add(renderBox,L"Direct3D 11 + decodage logiciel - isoler D3D11VA");add(renderBox,L"Direct3D 11 + decodage materiel auto - choix explicite");SendMessageW(renderBox,CB_SETCURSEL,choice(L"RendererV12",0,5),0);
 recoverBox=checkbox(L"Avance : reprise automatique (desactivee par defaut)",ID_RECOVER,28,533,532,pref(L"RecoverV12",0)!=0);
 guardBox=checkbox(L"FPS dans le journal local (sans envoi ni capture)",ID_GUARD,28,563,532,pref(L"StatsV12",1)!=0);
 usbBox=checkbox(L"USB uniquement (recommande pour jouer)",ID_USB,28,593,532,pref(L"USB",1)!=0);
 label(L"Serie ADB facultative (aucun shell, ne pas saisir de commande)",28,630,532,20,true);
 serialEdit=control(L"EDIT",L"",ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP,ID_SERIAL,28,655,532,28);SendMessageW(serialEdit,EM_SETLIMITTEXT,200,0);
 startButton=control(L"BUTTON",L"DEMARRER",BS_DEFPUSHBUTTON|WS_TABSTOP,ID_START,28,702,260,42);
 demoButton=control(L"BUTTON",L"Apercu hors ligne",WS_TABSTOP,ID_DEMO,300,702,260,42);
 control(L"BUTTON",L"Journal",WS_TABSTOP,ID_LOG,28,758,92,29);control(L"BUTTON",L"Guide",WS_TABSTOP,ID_HELP,130,758,82,29);
 stockButton=control(L"BUTTON",L"Comparer avec scrcpy officiel",WS_TABSTOP,ID_STOCK,224,758,336,29);
 label(L"F6 liberer / F7 image / F8 couleurs / F9 format / F11 plein ecran",28,805,540,20,true);
 statusLabel=control(L"STATIC",L"Telephone deverrouille, ecran allume. Pas de latence zero garantie.",SS_LEFT,0,28,833,532,35);SendMessageW(statusLabel,WM_SETFONT,reinterpret_cast<WPARAM>(smallFont),TRUE);
}
void start(bool demo,bool official=false){
 if(phase!=Phase::Idle)return;
 active.profile=selection(profileBox);active.fit=selection(fitBox);active.renderer=selection(renderBox);
 active.input=selection(inputBox);active.deadzone=deadzones[selection(deadzoneBox)];active.oneplus=selection(deviceBox)==1;active.official=official;
 active.full=checked(fullBox);active.audio=checked(audioBox);active.usb=checked(usbBox);active.stats=checked(guardBox);active.recover=!official&&checked(recoverBox);
 wchar_t serial[201];GetWindowTextW(serialEdit,serial,201);active.serial=serial;active.encoder.clear();
 // New performance keys deliberately ignore1.1 forced/CPU fallback prefs.
 savePref(L"ProfileV12",active.profile);savePref(L"Fit",active.fit);savePref(L"RendererV12",active.renderer);savePref(L"DeviceV12",selection(deviceBox));
 savePref(L"InputV11",active.input);savePref(L"DeadzoneV11",selection(deadzoneBox));savePref(L"RecoverV12",checked(recoverBox));
 savePref(L"Fullscreen",active.full);savePref(L"Audio",active.audio);savePref(L"USB",active.usb);savePref(L"StatsV12",active.stats);
 retryCount=0;detectedEncoders.clear();demonstration=demo;
 EnableWindow(startButton,FALSE);EnableWindow(demoButton,FALSE);EnableWindow(stockButton,FALSE);
 writeUtf8(logPath,L"LATCHI Mirror 1.2.0 / local-only diagnostic, may identify the device.\r\n"
  L"USB selection is the default; no internet is needed for USB mirroring.\r\n"
  L"Decoder: official unmodified queue, no packet pruning, no forced slice workers.\r\n");
 appendNote(logPath,std::string("Engine=")+(official?"official original5.0.1":"LATCHI1.2.0")+
  " profile="+std::to_string(active.profile)+" renderer="+std::to_string(active.renderer)+
  " encoder="+(active.oneplus?"explicit Qualcomm discovery":"Android default")+
  " automatic-recovery="+(active.recover?"enabled":"off")+"\n");
 if(!demo&&!official&&active.oneplus){
  std::vector<std::wstring>a={join(baseDir,L"scrcpy.exe"),L"--list-encoders",L"--no-audio",L"--no-terminal-title"};targetArgs(a,active);
  phase=Phase::Probe;SetWindowTextW(statusLabel,L"Detection des encodeurs du telephone... acceptez l'autorisation RSA.");
  if(!run(a,probePath,false)){finish(1);return;}
 }else if(!startRuntime()){finish(1);return;}
 SetTimer(window,1,200,nullptr);
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_CREATE:window=h;makeControls();return 0;
 case WM_COMMAND:
  switch(LOWORD(wp)){
   case ID_START:start(false);return 0;
   case ID_DEMO:start(true);return 0;
   case ID_STOCK:start(false,true);return 0;
   case ID_LOG:if(!exists(logPath))writeUtf8(logPath,L"Aucune session demarree.\r\n");ShellExecuteW(h,L"open",L"notepad.exe",quote(logPath).c_str(),nullptr,SW_SHOW);return 0;
   case ID_HELP:ShellExecuteW(h,L"open",join(baseDir,L"START-HERE.html").c_str(),nullptr,baseDir.c_str(),SW_SHOW);return 0;
   case ID_PROFILE:if(HIWORD(wp)==CBN_SELCHANGE)SendMessageW(audioBox,BM_SETCHECK,profiles[selection(profileBox)].audio?BST_CHECKED:BST_UNCHECKED,0);return 0;
  }break;
 case WM_TIMER:onTimer();return 0;
 case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:{HDC dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,RGB(214,231,239));SetBkColor(dc,RGB(17,25,38));return reinterpret_cast<LRESULT>(background);}
 case WM_ERASEBKGND:{RECT r;GetClientRect(h,&r);FillRect(reinterpret_cast<HDC>(wp),&r,background);return 1;}
 case WM_CLOSE:
  if(child||phase==Phase::RetryDelay){showError(L"Une session est en cours. Fermez la fenetre miroir (Alt+F4) pour terminer proprement.");return 0;}
  DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(static_cast<int>(finalCode));return 0;
 }
 return DefWindowProcW(h,msg,wp,lp);
}
int exportCommands(const std::wstring&path){
 std::wstring json=L"[";bool first=true;
 auto js=[](const std::wstring&s){std::wstring out=L"\"";for(wchar_t c:s){if(c==L'\\'||c==L'\"')out+=L'\\';out+=c;}return out+L"\"";};
 for(int stock=0;stock<2;++stock)for(int p=0;p<4;++p)for(int renderer=0;renderer<5;++renderer)for(int input=0;input<3;++input){
  Settings s;s.official=stock!=0;s.profile=p;s.renderer=renderer;s.input=input;s.audio=profiles[p].audio;
  if(!first){json+=L",";}
  first=false;json+=L"[";
  auto args=arguments(s);for(size_t i=0;i<args.size();++i){if(i)json+=L",";json+=js(args[i]);}json+=L"]";
 }
 return writeUtf8(path,json+L"]\n")?0:1;
}
int selfTest(const std::wstring&path){
 int failed=0,tests=0;auto check=[&](bool ok){++tests;if(!ok)++failed;};
 for(int p=0;p<4;++p)for(int renderer=0;renderer<5;++renderer)for(int input=0;input<3;++input){
  Settings s;s.profile=p;s.renderer=renderer;s.input=input;
  auto cmd=command(arguments(s));
  check(cmd.find(L"--video-buffer=0")!=std::wstring::npos);check(cmd.find(L"--video-codec=h264")!=std::wstring::npos);
  check(cmd.find(L"--fullscreen")!=std::wstring::npos);check(cmd.find(L"--select-usb")!=std::wstring::npos);
  check(cmd.find(L"--turn-screen-off")==std::wstring::npos);check(cmd.find(L"--stay-awake")==std::wstring::npos);
  check(cmd.find(L"--keep-active")==std::wstring::npos);check(cmd.find(L"--video-codec-options=")==std::wstring::npos);
  check(cmd.find(L"--audio-buffer=")==std::wstring::npos);check(cmd.find(L"--video-encoder=")==std::wstring::npos);
  check((cmd.find(L"--render-driver=")==std::wstring::npos)==(renderer==0));
  s.official=true;auto stockCmd=command(arguments(s));
  check(stockCmd.find(L"scrcpy-official.exe")!=std::wstring::npos);check(stockCmd.find(L"--render-fit=")==std::wstring::npos);
  check((cmd.find(L"--gamepad=uhid")!=std::wstring::npos)==(input==0));check((cmd.find(L"--no-control")!=std::wstring::npos)==(input==1));
 }
 std::vector<std::wstring> tricky={L"C:\\a folder\\app.exe",L"",L"a b",L"quote\"test",L"C:\\trailing\\",L"phone; & not-a-shell",L"مسار عربي"};
 int n=0;wchar_t**parsed=CommandLineToArgvW(command(tricky).c_str(),&n);check(parsed&&n==static_cast<int>(tricky.size()));
 if(parsed){for(int i=0;i<n;++i)check(parsed[i]==tricky[static_cast<size_t>(i)]);LocalFree(parsed);}
 auto enc=parseEncoders("--video-codec=h265 --video-encoder='c2.qti.hevc.encoder'\n--video-codec=h264 --video-encoder='OMX.qcom.video.encoder.avc'\n--video-codec=h264 --video-encoder='c2.qti.avc.encoder'\n--video-codec=h264 --video-encoder='c2.qti.avc.encoder'\n--video-codec=h264 --video-encoder='bad;name'\n");
 check(enc.size()==2);check(enc[0]==L"c2.qti.avc.encoder");check(enc[1]==L"OMX.qcom.video.encoder.avc");
 check(parseEncoders("--video-codec=h264 --video-encoder='c2.mtk.avc.encoder'\n").empty());
 check(parseEncoders("garbage / not an encoder listing").empty());
 check(parseSerial("INFO: LATCHI_DEVICE_SERIAL=ONEPLUS-TEST123\r\n")==L"ONEPLUS-TEST123");
 check(parseSerial("LATCHI_DEVICE_SERIAL=192.0.2.1:5555\n")==L"192.0.2.1:5555");
 check(parseSerial("LATCHI_DEVICE_SERIAL=bad;name\n").empty());
 check(parseSerial("no structured identity").empty());
 for(unsigned i=0;i<3;++i){check(retryable(75,"",i,true));check(retryable(2,"",i,true));check(!retryable(0,"",i,true));}
 check(!retryable(75,"",3,true));check(!retryable(75,"",0,false));check(!retryable(1,"unauthorized",0,true));
 check(!retryable(1,"SecurityException: INJECT_EVENTS",0,true));check(retryable(1,"Decoder error",0,true));check(retryable(0xC0000005UL,"",0,true));
 Settings s;s.serial=L"ABC 123";s.fit=1;check(command(arguments(s)).find(L"--select-usb")==std::wstring::npos);check(command(arguments(s)).find(L"--render-fit=cover")!=std::wstring::npos);
 applyFallback(s,1,enc);check(s.renderer==3);applyFallback(s,2,enc);check(s.renderer==1&&s.encoder==enc[1]);applyFallback(s,3,enc);check(s.renderer==2&&s.profile==1&&s.encoder.empty());
 Settings defaults;check(!defaults.recover&&!defaults.oneplus&&!defaults.official&&defaults.stats);
 check(command(arguments(defaults)).find(L"--render-driver=")==std::wstring::npos);
 check(sizeof(void*)==8);
 std::wstring json=L"{\"launcher\":\"LATCHI Mirror 1.2.0\",\"arch\":\"x64\",\"checks\":"+std::to_wstring(tests)+L",\"failures\":"+std::to_wstring(failed)+L"}\n";
 return writeUtf8(path,json)&&!failed?0:1;
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
 initializePaths();int argc=0;wchar_t**argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 int chosen=choice(L"ProfileV12",0,4),chosenInput=choice(L"InputV11",0,3),chosenRenderer=choice(L"RendererV12",0,5);
 bool generic=false,qualcomm=false,noRecovery=false,enableRecovery=false,stock=false;
 for(int i=1;i<argc;++i){std::wstring arg=argv[i];
  if(arg.rfind(L"--self-test=",0)==0){int code=selfTest(arg.substr(12));LocalFree(argv);return code;}
  if(arg.rfind(L"--export-test-commands=",0)==0){int code=exportCommands(arg.substr(23));LocalFree(argv);return code;}
  if(arg==L"--quick")headless=true;
  if(arg==L"--profile=fast")chosen=0;
  if(arg==L"--profile=lite")chosen=1;
  if(arg==L"--profile=balanced")chosen=2;
  if(arg==L"--profile=quality")chosen=3;
  if(arg==L"--input=pc")chosenInput=0;
  if(arg==L"--input=phone")chosenInput=1;
  if(arg==L"--input=keyboard")chosenInput=2;
  if(arg==L"--renderer=auto")chosenRenderer=0;
  if(arg==L"--renderer=opengl")chosenRenderer=1;
  if(arg==L"--renderer=software")chosenRenderer=2;
  if(arg==L"--renderer=d3d-software")chosenRenderer=3;
  if(arg==L"--renderer=d3d-auto")chosenRenderer=4;
  if(arg==L"--stock")stock=true;
  if(arg==L"--qualcomm")qualcomm=true;
  if(arg==L"--recover")enableRecovery=true;
  if(arg==L"--generic")generic=true;
  if(arg==L"--no-recover")noRecovery=true;
  if(arg.rfind(L"--test-runtime=",0)==0){std::wstring output=arg.substr(15);bool ok=run({join(baseDir,L"scrcpy.exe"),L"--version"},output,false);DWORD code=1;
   if(ok){if(WaitForSingleObject(child,30000)!=WAIT_OBJECT_0)TerminateProcess(child,1);GetExitCodeProcess(child,&code);CloseHandle(child);child=nullptr;}
   LocalFree(argv);return static_cast<int>(code);}
 }
 LocalFree(argv);
 INITCOMMONCONTROLSEX icc={sizeof(icc),ICC_STANDARD_CLASSES};InitCommonControlsEx(&icc);SetProcessDPIAware();
 HDC screenDC=GetDC(nullptr);dpi=GetDeviceCaps(screenDC,LOGPIXELSX);ReleaseDC(nullptr,screenDC);
 RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);int available=work.bottom-work.top-64;
 if(scale(884)>available&&available>300)dpi=MulDiv(dpi,available,scale(884));
 background=CreateSolidBrush(RGB(17,25,38));WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=proc;wc.hInstance=instance;
 wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=background;wc.lpszClassName=CLASS_NAME;wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));wc.hIconSm=wc.hIcon;
 if(!RegisterClassExW(&wc))return 1;
 RECT r={0,0,scale(590),scale(884)};AdjustWindowRectEx(&r,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE,0);
 int x=(GetSystemMetrics(SM_CXSCREEN)-(r.right-r.left))/2,y=(GetSystemMetrics(SM_CYSCREEN)-(r.bottom-r.top))/2;
 HWND h=CreateWindowExW(0,CLASS_NAME,L"LATCHI Mirror 1.2.0 - USB / Windows x64",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,x,y,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
 if(!h)return 1;
 SendMessageW(profileBox,CB_SETCURSEL,chosen,0);SendMessageW(inputBox,CB_SETCURSEL,chosenInput,0);SendMessageW(renderBox,CB_SETCURSEL,chosenRenderer,0);
 if(generic)SendMessageW(deviceBox,CB_SETCURSEL,0,0);
 if(qualcomm)SendMessageW(deviceBox,CB_SETCURSEL,1,0);
 if(enableRecovery)SendMessageW(recoverBox,BM_SETCHECK,BST_CHECKED,0);
 if(noRecovery)SendMessageW(recoverBox,BM_SETCHECK,BST_UNCHECKED,0);
 if(headless){SendMessageW(audioBox,BM_SETCHECK,profiles[chosen].audio?BST_CHECKED:BST_UNCHECKED,0);start(false,stock);}
 else{ShowWindow(h,show);UpdateWindow(h);}
 MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){if(!IsDialogMessageW(h,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
 DeleteObject(normalFont);DeleteObject(headingFont);DeleteObject(smallFont);DeleteObject(background);return static_cast<int>(m.wParam);
}
