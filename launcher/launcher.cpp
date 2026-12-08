// LATCHI Mirror launcher. New code licensed under Apache-2.0.
// Native Win32, x64 only: no browser engine, installer, telemetry or service.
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
#include <shlwapi.h>
#include <string>
#include <vector>
#include <cwchar>

namespace {
constexpr int ID_PROFILE=101, ID_FIT=102, ID_FULLSCREEN=103, ID_AUDIO=104,
 ID_RENDER=105, ID_USB=106, ID_GUARD=107, ID_SERIAL=108, ID_START=110,
 ID_DEMO=111, ID_LOG=112, ID_HELP=113;
const wchar_t *CLASS_NAME=L"LATCHI_Mirror_Launcher_x64_1";
HWND window, profileBox, fitBox, renderBox, fullBox, audioBox, usbBox, guardBox,
 serialEdit, startButton;
HBRUSH background, fieldBrush;
HFONT normalFont, headingFont, smallFont;
HANDLE child=nullptr;
std::wstring baseDir, dataDir, logPath, iniPath;
int dpi=96;
struct Profile { const wchar_t *name; const wchar_t *size; const wchar_t *fps;
 const wchar_t *bitrate; bool audio; };
const Profile profiles[]={
 {L"Rapide USB - 960 / 60 fps / 4 Mb/s",L"960",L"60",L"4M",true},
 {L"Ultra leger - 640 / 30 fps / 1.5 Mb/s",L"640",L"30",L"1500K",false},
 {L"Equilibre - 1280 / 60 fps / 6 Mb/s",L"1280",L"60",L"6M",true},
 {L"Qualite - 1920 / 60 fps / 10 Mb/s",L"1920",L"60",L"10M",true},
};
int scale(int n) { return MulDiv(n,dpi,96); }
std::wstring join(const std::wstring &a, const std::wstring &b) { return a+L"\\"+b; }
bool exists(const std::wstring &p) { DWORD a=GetFileAttributesW(p.c_str()); return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY); }
std::wstring quote(const std::wstring &s) {
 // The inverse of CommandLineToArgvW, including trailing backslashes.
 std::wstring out=L"\""; size_t slashes=0;
 for(wchar_t c:s) {
  if(c==L'\\') { ++slashes; continue; }
  if(c==L'\"') out.append(slashes*2+1,L'\\'); else out.append(slashes,L'\\');
  slashes=0; out+=c;
 }
 out.append(slashes*2,L'\\'); out+=L'\"'; return out;
}
std::wstring command(const std::vector<std::wstring> &args) {
 std::wstring out;
 for(const auto &a:args) { if(!out.empty())out+=L' '; out+=quote(a); }
 return out;
}
bool writeUtf8(const std::wstring &path,const std::wstring &s) {
 int n=WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0,nullptr,nullptr);
 std::string bytes(static_cast<size_t>(n),'\0');
 WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),bytes.data(),n,nullptr,nullptr);
 HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return false;
 DWORD done=0; bool ok=WriteFile(h,bytes.data(),static_cast<DWORD>(bytes.size()),&done,nullptr) && done==bytes.size();
 CloseHandle(h); return ok;
}
void initializePaths() {
 wchar_t path[32768]; DWORD n=GetModuleFileNameW(nullptr,path,32768);
 baseDir=std::wstring(path,n); baseDir.resize(baseDir.find_last_of(L"\\/"));
 wchar_t local[MAX_PATH];
 if(SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,local))) dataDir=join(local,L"LATCHI");
 else { GetTempPathW(MAX_PATH,local); dataDir=join(local,L"LATCHI"); }
 CreateDirectoryW(dataDir.c_str(),nullptr); dataDir=join(dataDir,L"Mirror");
 CreateDirectoryW(dataDir.c_str(),nullptr);
 logPath=join(dataDir,L"last-session.log"); iniPath=join(dataDir,L"launcher.ini");
}
int pref(const wchar_t *key,int fallback) { return static_cast<int>(GetPrivateProfileIntW(L"Launcher",key,fallback,iniPath.c_str())); }
int choice(const wchar_t *key,int fallback,int count) {
 int value=pref(key,fallback);return value>=0&&value<count?value:fallback;
}
void savePref(const wchar_t *key,int value) { wchar_t v[24]; swprintf(v,24,L"%d",value); WritePrivateProfileStringW(L"Launcher",key,v,iniPath.c_str()); }
int selection(HWND w,int fallback=0) { LRESULT n=SendMessageW(w,CB_GETCURSEL,0,0); return n==CB_ERR?fallback:static_cast<int>(n); }
bool checked(HWND w) { return SendMessageW(w,BM_GETCHECK,0,0)==BST_CHECKED; }
std::vector<std::wstring> arguments(int p,int fit,int renderer,bool full,bool audio,
 bool usb,const std::wstring &serial) {
 if(p<0||p>3)p=0;
 std::vector<std::wstring> a={join(baseDir,L"scrcpy.exe"),L"--video-codec=h264",
  std::wstring(L"--max-size=")+profiles[p].size,std::wstring(L"--max-fps=")+profiles[p].fps,
  std::wstring(L"--video-bit-rate=")+profiles[p].bitrate,L"--video-buffer=0",
  L"--video-codec-options=i-frame-interval=1",L"--no-mipmaps",
  L"--no-window-aspect-ratio-lock",L"--no-terminal-title",L"--window-title=LATCHI Mirror"};
 a.push_back(fit==1?L"--render-fit=cover":fit==2?L"--render-fit=stretched":L"--render-fit=letterbox");
 if(renderer==1) { a.push_back(L"--render-driver=opengl"); a.push_back(L"--hwdec=disabled"); }
 else if(renderer==2) { a.push_back(L"--render-driver=software"); a.push_back(L"--hwdec=disabled"); }
 else { a.push_back(L"--render-driver=direct3d11"); a.push_back(L"--hwdec=auto"); }
 if(full)a.push_back(L"--fullscreen");
 if(audio)a.push_back(L"--audio-buffer=40"); else a.push_back(L"--no-audio");
 if(!serial.empty()) { a.push_back(L"--serial"); a.push_back(serial); }
 else if(usb)a.push_back(L"--select-usb");
 return a;
}
void showError(const std::wstring &message) { MessageBoxW(window,message.c_str(),L"LATCHI Mirror",MB_OK|MB_ICONWARNING); }
bool run(const std::vector<std::wstring> &args,bool guard) {
 if(child)return false;
 for(const wchar_t *file:{L"scrcpy.exe",L"scrcpy-server",L"SDL3.dll",L"adb.exe"}) {
  if(!exists(join(baseDir,file))) {
   showError(std::wstring(L"Fichier manquant: ")+file+L"\nExtrayez TOUT le ZIP dans un dossier avant de lancer l'application.");
   return false;
  }
 }
 SetEnvironmentVariableW(L"LATCHI_LATENCY_GUARD",guard?L"1":L"0");
 SetEnvironmentVariableW(L"ADB",join(baseDir,L"adb.exe").c_str());
 SetEnvironmentVariableW(L"SCRCPY_SERVER_PATH",join(baseDir,L"scrcpy-server").c_str());
 SECURITY_ATTRIBUTES sa={sizeof(sa),nullptr,TRUE};
 HANDLE log=CreateFileW(logPath.c_str(),GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(log==INVALID_HANDLE_VALUE||input==INVALID_HANDLE_VALUE) {
  if(log!=INVALID_HANDLE_VALUE)CloseHandle(log);
  if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);
  showError(L"Impossible de creer le journal local dans AppData."); return false;
 }
 STARTUPINFOW si{}; si.cb=sizeof(si); si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=input;si.hStdOutput=log;si.hStdError=log;
 PROCESS_INFORMATION pi{}; std::wstring cmd=command(args);
 BOOL ok=CreateProcessW(args[0].c_str(),cmd.data(),nullptr,nullptr,TRUE,
  CREATE_NO_WINDOW,nullptr,baseDir.c_str(),&si,&pi);
 DWORD error=GetLastError(); CloseHandle(log);CloseHandle(input);
 if(!ok) { showError(L"Impossible de lancer le moteur x64. Erreur Windows: "+std::to_wstring(error)); return false; }
 child=pi.hProcess;CloseHandle(pi.hThread); return true;
}
HWND control(const wchar_t *cls,const wchar_t *label,DWORD style,int id,
 int x,int y,int w,int h) {
 HWND c=CreateWindowExW((style&WS_BORDER)?WS_EX_CLIENTEDGE:0,cls,label,
  WS_CHILD|WS_VISIBLE|style,scale(x),scale(y),scale(w),scale(h),window,
  reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
 SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(normalFont),TRUE);return c;
}
void label(const wchar_t *s,int x,int y,int w,int h,bool small=false) {
 HWND c=control(L"STATIC",s,SS_LEFT,0,x,y,w,h);
 if(small)SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(smallFont),TRUE);
}
HWND checkbox(const wchar_t *s,int id,int x,int y,int w,bool value) {
 HWND c=control(L"BUTTON",s,BS_AUTOCHECKBOX|WS_TABSTOP,id,x,y,w,25);
 SendMessageW(c,BM_SETCHECK,value?BST_CHECKED:BST_UNCHECKED,0);return c;
}
HWND combo(int id,int y) { return control(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,id,28,y,532,200); }
void add(HWND c,const wchar_t *s) { SendMessageW(c,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s)); }
void makeControls() {
 normalFont=CreateFontW(-scale(16),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
  OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 smallFont=CreateFontW(-scale(13),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
  OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 headingFont=CreateFontW(-scale(35),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
  OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 HWND title=control(L"STATIC",L"LATCHI  Mirror",SS_LEFT,0,28,22,520,48);
 SendMessageW(title,WM_SETFONT,reinterpret_cast<WPARAM>(headingFont),TRUE);
 label(L"ANDROID > WINDOWS  /  NATIVE X64  /  SCRCPY-BASED",30,76,530,22,true);
 label(L"01  /  Performance",28,114,520,24);
 profileBox=combo(ID_PROFILE,145);for(const auto &p:profiles)add(profileBox,p.name);
 SendMessageW(profileBox,CB_SETCURSEL,choice(L"Profile",0,4),0);
 label(L"La taille indique le cote le plus long, pas la hauteur garantie.",28,181,532,20,true);
 label(L"02  /  Affichage",28,218,520,24);
 fitBox=combo(ID_FIT,249);
 add(fitBox,L"Image entiere - respecte les proportions (bordures possibles)");
 add(fitBox,L"Remplir l'ecran - respecte les proportions, coupe les bords");
 add(fitBox,L"Etirer - remplit l'ecran mais deforme l'image");
 SendMessageW(fitBox,CB_SETCURSEL,choice(L"Fit",0,3),0);
 fullBox=checkbox(L"Ouvrir directement en plein ecran",ID_FULLSCREEN,28,286,530,pref(L"Fullscreen",1)!=0);
 label(L"03  /  Compatibilite",28,328,520,24);
 renderBox=combo(ID_RENDER,359);
 add(renderBox,L"Direct3D 11 + decodage materiel auto (repli si indisponible)");
 add(renderBox,L"Compatibilite OpenGL - decodage logiciel");
 add(renderBox,L"Secours CPU / sans acceleration - pour pilotes problematiques");
 SendMessageW(renderBox,CB_SETCURSEL,choice(L"Renderer",0,3),0);
 audioBox=checkbox(L"Son du telephone",ID_AUDIO,28,399,240,pref(L"Audio",1)!=0);
 usbBox=checkbox(L"USB uniquement (conseille)",ID_USB,286,399,280,pref(L"USB",1)!=0);
 guardBox=checkbox(L"Rattraper le retard a l'image cle si le PC sature",ID_GUARD,28,431,532,pref(L"Guard",1)!=0);
 label(L"Numero de serie ADB (facultatif, si plusieurs appareils):",28,471,530,22,true);
 serialEdit=control(L"EDIT",L"",ES_AUTOHSCROLL|WS_BORDER|WS_TABSTOP,ID_SERIAL,28,495,532,29);
 SendMessageW(serialEdit,EM_SETLIMITTEXT,200,0);
 startButton=control(L"BUTTON",L"DEMARRER",BS_DEFPUSHBUTTON|WS_TABSTOP,ID_START,28,546,260,43);
 control(L"BUTTON",L"Apercu hors ligne",WS_TABSTOP,ID_DEMO,300,546,260,43);
 control(L"BUTTON",L"Journal",WS_TABSTOP,ID_LOG,28,601,108,29);
 control(L"BUTTON",L"Guide",WS_TABSTOP,ID_HELP,148,601,108,29);
 label(L"F8 reglages  /  F9 format  /  F10 masquer  /  F11 plein ecran",28,647,540,21,true);
 label(L"Pas de latence zero garantie. Essayez USB + profil Rapide d'abord.",28,673,540,21,true);
}
void start(bool demo) {
 int p=selection(profileBox), f=selection(fitBox), renderer=selection(renderBox);
 savePref(L"Profile",p);savePref(L"Fit",f);savePref(L"Renderer",renderer);
 savePref(L"Fullscreen",checked(fullBox));savePref(L"Audio",checked(audioBox));
 savePref(L"USB",checked(usbBox));savePref(L"Guard",checked(guardBox));
 wchar_t serial[201]; GetWindowTextW(serialEdit,serial,201);
 auto args=demo?std::vector<std::wstring>{join(baseDir,L"scrcpy.exe"),L"--mirror-demo"}
  :arguments(p,f,renderer,checked(fullBox),checked(audioBox),checked(usbBox),serial);
 if(run(args,checked(guardBox))) { ShowWindow(window,SW_HIDE);SetTimer(window,1,400,nullptr); }
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
 switch(msg) {
 case WM_CREATE:window=h;makeControls();return 0;
 case WM_COMMAND:
  switch(LOWORD(wp)) {
  case ID_START:start(false);return 0;
  case ID_DEMO:start(true);return 0;
  case ID_LOG:if(!exists(logPath))writeUtf8(logPath,L"Aucune session demarree.\r\n");ShellExecuteW(h,L"open",L"notepad.exe",quote(logPath).c_str(),nullptr,SW_SHOW);return 0;
  case ID_HELP:ShellExecuteW(h,L"open",join(baseDir,L"START-HERE.html").c_str(),nullptr,baseDir.c_str(),SW_SHOW);return 0;
  case ID_PROFILE:
   if(HIWORD(wp)==CBN_SELCHANGE)SendMessageW(audioBox,BM_SETCHECK,profiles[selection(profileBox)].audio?BST_CHECKED:BST_UNCHECKED,0);
   return 0;
  }break;
 case WM_TIMER:
  if(child && WaitForSingleObject(child,0)==WAIT_OBJECT_0) {
   DWORD code=0;GetExitCodeProcess(child,&code);CloseHandle(child);child=nullptr;KillTimer(h,1);
   ShowWindow(h,SW_SHOW);SetForegroundWindow(h);
   if(code)showError(L"La session n'a pas pu demarrer ou a ete interrompue.\n\n1. Activez le debogage USB.\n2. Acceptez l'autorisation RSA sur le telephone.\n3. Essayez un autre cable/port USB ou le profil Ultra leger.\n\nLe bouton Journal affiche la cause exacte.");
  }return 0;
 case WM_CTLCOLORSTATIC:{HDC dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,RGB(214,231,239));SetBkColor(dc,RGB(17,25,38));return reinterpret_cast<LRESULT>(background);}
 case WM_CTLCOLORBTN:{HDC dc=reinterpret_cast<HDC>(wp);SetTextColor(dc,RGB(214,231,239));SetBkColor(dc,RGB(17,25,38));return reinterpret_cast<LRESULT>(background);}
 case WM_ERASEBKGND:{RECT r;GetClientRect(h,&r);FillRect(reinterpret_cast<HDC>(wp),&r,background);return 1;}
 case WM_CLOSE:DestroyWindow(h);return 0;
 case WM_DESTROY:if(child)CloseHandle(child);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,wp,lp);
}
int selfTest(const std::wstring &path) {
 int failed=0, tests=0;
 auto check=[&](bool ok){++tests;if(!ok)++failed;};
 for(int p=0;p<4;++p) {
  auto args=arguments(p,0,0,true,profiles[p].audio,true,L"");
  std::wstring cmd=command(args);
  check(cmd.find(L"--video-buffer=0")!=std::wstring::npos);
  check(cmd.find(L"--video-codec=h264")!=std::wstring::npos);
  check(cmd.find(L"--fullscreen")!=std::wstring::npos);
  check(cmd.find(L"--select-usb")!=std::wstring::npos);
 }
 std::vector<std::wstring> tricky={L"C:\\a folder\\app.exe",L"",L"a b",L"quote\"test",L"C:\\trailing\\",L"phone; & not-a-shell"};
 int n=0; wchar_t **parsed=CommandLineToArgvW(command(tricky).c_str(),&n);
 check(parsed && n==static_cast<int>(tricky.size()));
 if(parsed) { for(int i=0;i<n;++i)check(parsed[i]==tricky[static_cast<size_t>(i)]);LocalFree(parsed); }
 check(command(arguments(0,1,1,false,false,false,L"ABC 123")).find(L"--render-fit=cover")!=std::wstring::npos);
 check(command(arguments(0,2,2,false,false,true,L"ABC 123")).find(L"--select-usb")==std::wstring::npos);
 check(sizeof(void*)==8);
 std::wstring json=L"{\"launcher\":\"LATCHI Mirror 1.0.0\",\"arch\":\"x64\",\"checks\":"+std::to_wstring(tests)+L",\"failures\":"+std::to_wstring(failed)+L"}\n";
 return writeUtf8(path,json) && !failed?0:1;
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
 initializePaths();
 int argc=0; wchar_t **argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 bool quick=false;int chosen=choice(L"Profile",0,4);
 for(int i=1;i<argc;++i) {
  std::wstring arg=argv[i];
  if(arg.rfind(L"--self-test=",0)==0) {int code=selfTest(arg.substr(12));LocalFree(argv);return code;}
  if(arg==L"--quick")quick=true;
  if(arg==L"--profile=fast")chosen=0;
  if(arg==L"--profile=lite")chosen=1;
  if(arg==L"--profile=balanced")chosen=2;
  if(arg==L"--profile=quality")chosen=3;
  if(arg.rfind(L"--test-runtime=",0)==0) {
   logPath=arg.substr(15);
   bool ok=run({join(baseDir,L"scrcpy.exe"),L"--version"},true);
   DWORD code=1;if(ok){WaitForSingleObject(child,30000);GetExitCodeProcess(child,&code);CloseHandle(child);child=nullptr;}
   LocalFree(argv);return static_cast<int>(code);
  }
 }
 LocalFree(argv);
 if(quick) {
  auto args=arguments(chosen,choice(L"Fit",0,3),choice(L"Renderer",0,3),
    pref(L"Fullscreen",1)!=0,profiles[chosen].audio,pref(L"USB",1)!=0,L"");
  if(!run(args,pref(L"Guard",1)!=0))return 1;
  WaitForSingleObject(child,INFINITE);DWORD code=1;GetExitCodeProcess(child,&code);CloseHandle(child);
  if(code)showError(L"Connexion impossible. Ouvrez LATCHI Mirror.exe puis Journal pour voir le detail.");
  return static_cast<int>(code);
 }
 INITCOMMONCONTROLSEX icc={sizeof(icc),ICC_STANDARD_CLASSES};InitCommonControlsEx(&icc);
 SetProcessDPIAware();
 HDC screenDC=GetDC(nullptr);dpi=GetDeviceCaps(screenDC,LOGPIXELSX);ReleaseDC(nullptr,screenDC);
 RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
 int available=work.bottom-work.top-48;
 if(scale(718)>available && available>300)dpi=MulDiv(dpi,available,scale(718));
 background=CreateSolidBrush(RGB(17,25,38));fieldBrush=CreateSolidBrush(RGB(35,45,61));
 WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=proc;wc.hInstance=instance;
 wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=background;wc.lpszClassName=CLASS_NAME;
 wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));wc.hIconSm=wc.hIcon;
 if(!RegisterClassExW(&wc))return 1;
 RECT r={0,0,scale(590),scale(718)};
 AdjustWindowRectEx(&r,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE,0);
 int x=(GetSystemMetrics(SM_CXSCREEN)-(r.right-r.left))/2;
 int y=(GetSystemMetrics(SM_CYSCREEN)-(r.bottom-r.top))/2;
 HWND h=CreateWindowExW(0,CLASS_NAME,L"LATCHI Mirror - Windows x64",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
  x,y,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
 if(!h)return 1;
 ShowWindow(h,show);UpdateWindow(h);
 MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){if(!IsDialogMessageW(h,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
 DeleteObject(normalFont);DeleteObject(headingFont);DeleteObject(smallFont);DeleteObject(background);DeleteObject(fieldBrush);
 return static_cast<int>(m.wParam);
}
