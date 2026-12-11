// LATCHI Mirror Original 1.1.0 — native Windows x64 session manager, Apache-2.0.
// No telemetry, media tuning, phone security changes, implicit device selection,
// legacy adb tcpip, shared adb shutdown, or shell interpolation of user input.
#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commctrl.h>
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include "connection.h"
using namespace latchi;
static std::wstring base,localdir,ini,sessionlog,diaglog;
static HWND mainwin;
static HINSTANCE instance;
static HFONT normalfont,titlefont,smallfont;
static HANDLE worker_handle,diag_handle;
static bool busy,diagnosing,close_pending,session_mode;
static std::atomic<bool> stop_requested{false},closing{false};
static CRITICAL_SECTION route_lock;
static std::string active_serial;
static double scale=1;
static std::wstring ui_smoke;
static constexpr UINT UPDATE=WM_APP+1,DONE=WM_APP+2,DIAG_DONE=WM_APP+3;
enum Id {USB=101,REFRESH,START,STOP,PAIR,PREPARE,DIAG,LOG,SOUND,HELP,ADDRESS,PAIR_ADDRESS,CODE,FALLBACK,STATUS};
struct Config {std::string usb,address,service;Identity phone;bool prepared=false,automatic=true;};
static Config config;
static std::vector<Device> listed;
static std::wstring join(const std::wstring&a,const std::wstring&b){return a+L"\\"+b;}
static std::wstring wide(const std::string&s) {
    if(s.empty())return L"";
    int n=MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0);
    std::wstring out(static_cast<size_t>(n),L'\0');
    MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),out.data(),n);return out;
}
static std::string utf8(const std::wstring&s) {
    if(s.empty())return "";
    int n=WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0,nullptr,nullptr);
    std::string out(static_cast<size_t>(n),'\0');
    WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),out.data(),n,nullptr,nullptr);return out;
}
static std::wstring quote(const std::wstring&s) {
    std::wstring out=L"\"";size_t n=0;
    for(wchar_t c:s){if(c==L'\\'){++n;continue;}out.append(c==L'\"'?n*2+1:n,L'\\');n=0;out+=c;}
    out.append(n*2,L'\\');return out+L'\"';
}
static std::wstring command(const std::vector<std::wstring>&args) {
    std::wstring out;for(const auto&a:args){if(!out.empty())out+=L' ';out+=quote(a);}return out;
}
static bool write_file(const std::wstring&path,const std::string&data,bool append=false) {
    HANDLE h=CreateFileW(path.c_str(),append?FILE_APPEND_DATA:GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,
                         nullptr,append?OPEN_ALWAYS:CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    DWORD done=0;bool ok=WriteFile(h,data.data(),static_cast<DWORD>(data.size()),&done,nullptr)&&done==data.size();
    CloseHandle(h);return ok;
}
static void logline(const std::string&s){write_file(sessionlog,s+"\r\n",true);}
static void status(const std::wstring&s) {
    if(!mainwin)return;
    auto text=new std::wstring(s);if(!PostMessageW(mainwin,UPDATE,0,reinterpret_cast<LPARAM>(text)))delete text;
}
static std::wstring get_text(int id) {
    HWND control=GetDlgItem(mainwin,id);int n=GetWindowTextLengthW(control);
    std::wstring s(static_cast<size_t>(n)+1,L'\0');GetWindowTextW(control,s.data(),n+1);s.resize(static_cast<size_t>(n));return s;
}
static std::wstring read_ini(const wchar_t*key) {
    wchar_t value[1024];GetPrivateProfileStringW(L"Connection",key,L"",value,1024,ini.c_str());return value;
}
static Config load_config() {
    Config c;c.usb=utf8(read_ini(L"USB"));c.address=utf8(read_ini(L"Address"));c.service=utf8(read_ini(L"TLSService"));
    c.phone={utf8(read_ini(L"Serial")),utf8(read_ini(L"Device")),utf8(read_ini(L"Maker"))};
    c.prepared=read_ini(L"Prepared")==L"1"&&c.phone.valid()&&endpoint(c.address).valid;
    c.automatic=read_ini(L"Automatic")!=L"0";return c;
}
static void save_config(const Config&c) {
    if(GetFileAttributesW(ini.c_str())==INVALID_FILE_ATTRIBUTES)write_file(ini,std::string("\xff\xfe",2));
    for(const auto &kv:std::vector<std::pair<std::wstring,std::string>>{{L"USB",c.usb},{L"Address",c.address},{L"TLSService",c.service},
        {L"Serial",c.phone.serial},{L"Device",c.phone.device},{L"Maker",c.phone.maker},{L"Prepared",c.prepared?"1":"0"},{L"Automatic",c.automatic?"1":"0"}})
        WritePrivateProfileStringW(L"Connection",kv.first.c_str(),wide(kv.second).c_str(),ini.c_str());
}
struct Result {DWORD code=1;std::string text;bool timeout=false;};
// Direct CreateProcess argument vector, bounded output, cancellation/timeout.
// A pairing code, when supplied, goes to stdin and is erased, never argv/log/INI.
static Result capture(const std::vector<std::wstring>&args,DWORD timeout=8000,
                      std::string input="",bool diagnostic=false) {
    Result r;SECURITY_ATTRIBUTES sa={sizeof(sa),nullptr,TRUE};HANDLE rd=nullptr,wr=nullptr,ir=nullptr,iw=nullptr;
    if(!CreatePipe(&rd,&wr,&sa,0))return r;
    SetHandleInformation(rd,HANDLE_FLAG_INHERIT,0);
    if(!CreatePipe(&ir,&iw,&sa,0)){CloseHandle(rd);CloseHandle(wr);return r;}
    SetHandleInformation(iw,HANDLE_FLAG_INHERIT,0);
    STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;
    si.hStdInput=ir;si.hStdOutput=si.hStdError=wr;PROCESS_INFORMATION pi{};
    std::wstring cmd=command(args);
    BOOL ok=CreateProcessW(args[0].c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,base.c_str(),&si,&pi);
    CloseHandle(wr);CloseHandle(ir);
    if(!ok){CloseHandle(rd);CloseHandle(iw);return r;}
    CloseHandle(pi.hThread);
    if(!input.empty()){DWORD done=0;WriteFile(iw,input.data(),static_cast<DWORD>(input.size()),&done,nullptr);SecureZeroMemory(input.data(),input.size());}
    CloseHandle(iw);
    ULONGLONG start=GetTickCount64();bool terminated=false;
    for(;;) {
        if(!terminated&&(closing.load()||(!diagnostic&&stop_requested.load())||GetTickCount64()-start>timeout)) {
            r.timeout=GetTickCount64()-start>timeout;TerminateProcess(pi.hProcess,1);terminated=true;
        }
        DWORD available=0;bool pipe=PeekNamedPipe(rd,nullptr,0,nullptr,&available,nullptr);
        if(pipe&&available) {
            char buf[4096];DWORD got=0;
            if(ReadFile(rd,buf,static_cast<DWORD>(std::min<size_t>(sizeof(buf),available)),&got,nullptr)&&got)
                if(r.text.size()<1024*1024)r.text.append(buf,std::min<size_t>(got,1024*1024-r.text.size()));
            continue;
        }
        if(WaitForSingleObject(pi.hProcess,20)==WAIT_OBJECT_0)break;
        if(!terminated&&(closing.load()||(!diagnostic&&stop_requested.load())||GetTickCount64()-start>timeout)) {
            r.timeout=GetTickCount64()-start>timeout;TerminateProcess(pi.hProcess,1);terminated=true;
        }
    }
    // Drain bytes written immediately before process exit, without waiting for
    // a persistent shared adb server to close inherited handles.
    for(;;){DWORD n=0;if(!PeekNamedPipe(rd,nullptr,0,nullptr,&n,nullptr)||!n)break;char buf[4096];DWORD got=0;
        if(!ReadFile(rd,buf,std::min<DWORD>(sizeof(buf),n),&got,nullptr)||!got)break;
        if(r.text.size()<1024*1024)r.text.append(buf,std::min<size_t>(got,1024*1024-r.text.size()));}
    GetExitCodeProcess(pi.hProcess,&r.code);CloseHandle(pi.hProcess);CloseHandle(rd);return r;
}
static Result adb(const std::vector<std::wstring>&a,DWORD timeout=8000,bool diag=false) {
    std::vector<std::wstring> v={join(base,L"adb.exe")};v.insert(v.end(),a.begin(),a.end());return capture(v,timeout,"",diag);
}
struct Phone {Identity identity;std::string android,sdk,tls;};
static Phone phone(const std::string&serial,bool diag=false) {
    // Constant shell program only; serial is a separate adb argument.
    auto r=adb({L"-s",wide(serial),L"shell",L"getprop ro.serialno; getprop ro.product.device; getprop ro.product.manufacturer; getprop ro.build.version.release; getprop ro.build.version.sdk; getprop service.adb.tls.port"},6000,diag);
    auto l=lines(r.text);if(r.code||l.size()<6)return {};
    return {{l[0],l[1],l[2]},l[3],l[4],l[5]};
}
static bool online(const std::string&serial){auto r=adb({L"-s",wide(serial),L"get-state"},3500);return !r.code&&trim(r.text)=="device";}
static std::vector<Device> get_devices(bool diag=false){auto r=adb({L"devices",L"-l"},6000,diag);return r.code?std::vector<Device>{}:devices(r.text);}
static std::vector<Service> get_services(){auto r=adb({L"mdns",L"services"},5000);return r.code?std::vector<Service>{}:tls_services(r.text);}
static bool tls_verified(const std::string&addr,const Phone&p,const std::vector<Service>&services) {
    auto e=endpoint(addr);if(!e.valid||!p.identity.valid())return false;
    if(p.tls==std::to_string(e.port))return true;
    for(const auto&s:services)if(s.address==addr)return true;
    return false;
}
static void set_active(const std::string&s){EnterCriticalSection(&route_lock);active_serial=s;LeaveCriticalSection(&route_lock);}
static std::string get_active(){EnterCriticalSection(&route_lock);auto s=active_serial;LeaveCriticalSection(&route_lock);return s;}
static std::vector<std::wstring> session_args(const std::string&serial) {
    return {join(base,L"scrcpy.exe"),L"--serial="+wide(serial),L"--gamepad=uhid",L"--window-title=LATCHI Mirror Original 1.1.0"};
}
struct CloseWindows {DWORD pid;};
static BOOL CALLBACK close_child_window(HWND w,LPARAM param){DWORD pid=0;GetWindowThreadProcessId(w,&pid);if(pid==reinterpret_cast<CloseWindows*>(param)->pid)PostMessageW(w,WM_CLOSE,0,0);return TRUE;}
static void end_child(PROCESS_INFORMATION&pi) {
    CloseWindows c{pi.dwProcessId};EnumWindows(close_child_window,reinterpret_cast<LPARAM>(&c));
    PostThreadMessageW(pi.dwThreadId,WM_QUIT,0,0);
    if(WaitForSingleObject(pi.hProcess,5000)==WAIT_TIMEOUT){logline("Own client did not stop in 5 s; terminating that client only.");TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,2000);}
}
static Candidate usb_route(const Config&c,const Identity&locked) {
    for(const auto&d:get_devices())if(d.usb&&d.state=="device"&&d.serial==c.usb) {
        auto p=phone(d.serial);if(p.identity==locked)return {Transport::usb,d.serial,p.identity,true};
    }return {Transport::none,"",{},false};
}
static Candidate wifi_route(Config&c,const Identity&locked) {
    if(!c.prepared||!c.automatic||!(c.phone==locked)||!endpoint(c.address).valid)return {Transport::none,"",{},false};
    auto services=get_services();std::string addr=c.address;
    for(const auto&s:services)if(!c.service.empty()&&s.name==c.service){addr=s.address;break;}
    if(!online(addr)){auto r=adb({L"connect",wide(addr)},5500);if(r.code||stop_requested.load())return {Transport::none,"",{},false};}
    auto p=phone(addr);
    if(!(p.identity==locked)||!tls_verified(addr,p,services)) {
        logline("Wi-Fi candidate rejected: same-phone identity/TLS not verified. No mirror session started on it.");
        return {Transport::none,"",{},false};
    }
    c.address=addr;return {Transport::wifi,addr,p.identity,true};
}
static Candidate recover(Config&c,const Identity&locked,bool wait) {
    ULONGLONG end=GetTickCount64()+(wait?120000:1);
    do {
        if(stop_requested.load()||closing.load())break;
        auto u=usb_route(c,locked);if(u.type!=Transport::none)return u;
        if(stop_requested.load())break;
        auto w=wifi_route(c,locked);if(w.type!=Transport::none)return w;
        if(!wait)break;
        status(L"Téléphone déconnecté. Recherche du MÊME téléphone : USB prioritaire, puis Wi-Fi sécurisé déjà validé.\r\nLa reprise peut interrompre image, son et manette plusieurs secondes. Arrêter pour annuler (délai maximal 120 s).\r\nNe désactivez pas la sécurité Android. Si le port Wi-Fi a changé sans découverte mDNS, rebranchez l'USB et validez la nouvelle adresse.");
        for(unsigned i=0;i<20&&!stop_requested.load();++i)Sleep(100);
    }while(GetTickCount64()<end);
    return {Transport::none,"",{},false};
}
static std::wstring run_session(Config&c) {
    write_file(sessionlog,"LATCHI Mirror Original 1.1.0 — local session log\r\nNo telemetry. May contain phone identifiers/IP; do not publish without review.\r\nMedia/encoder/decoder/audio-buffer defaults unchanged. Effects OFF on each new client.\r\n");
    Identity locked;
    for(const auto&d:get_devices())if(d.usb&&d.state=="device"&&d.serial==c.usb){locked=phone(d.serial).identity;break;}
    if(!locked.valid()) {
        if(!c.prepared||!c.automatic||!c.phone.valid())return L"Aucun téléphone USB autorisé sélectionné. Actualisez, choisissez votre téléphone et acceptez sa demande de débogage. Le même Wi-Fi seul ne prépare pas ADB sans fil.";
        locked=c.phone;
    }
    if(c.prepared&&!(c.phone==locked)){c.prepared=false;logline("Prepared Wi-Fi belongs to a different phone; fallback disabled for this session.");}
    auto route=recover(c,locked,false);
    if(route.type==Transport::none)return L"Connexion impossible : aucun chemin USB ou Wi-Fi sécurisé vérifié pour ce téléphone. Vérifiez l'autorisation USB ou préparez le Wi-Fi avant de retirer le câble.";
    for(;;) {
        if(stop_requested.load())break;
        set_active(route.serial);
        logline(std::string("Starting explicit ")+(route.type==Transport::usb?"USB":"TLS Wi-Fi")+" transport: "+route.serial);
        std::wstring mode=route.type==Transport::usb?L"USB prioritaire":L"Wi-Fi sécurisé";
        status(L"Session active : "+mode+L".\r\n"+(c.prepared&&c.phone==locked&&c.automatic?L"Repli Wi-Fi préautorisé pour ce téléphone. Une coupure de quelques secondes est possible.":L"Wi-Fi de secours NON prêt pour ce téléphone : préparez-le en USB avant de débrancher.")+L"\r\nMenu flottant : plein écran étiré, effets PC optionnels OFF. Fermer la fenêtre vidéo arrête la session. Le son suit la sortie Windows.");
        SECURITY_ATTRIBUTES sa={sizeof(sa),nullptr,TRUE};
        HANDLE out=CreateFileW(sessionlog.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        HANDLE in=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(out==INVALID_HANDLE_VALUE||in==INVALID_HANDLE_VALUE){if(out!=INVALID_HANDLE_VALUE)CloseHandle(out);if(in!=INVALID_HANDLE_VALUE)CloseHandle(in);return L"Impossible d'ouvrir le journal local.";}
        STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;si.hStdInput=in;si.hStdOutput=si.hStdError=out;
        PROCESS_INFORMATION pi{};auto args=session_args(route.serial);auto cmd=command(args);
        BOOL ok=CreateProcessW(args[0].c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,base.c_str(),&si,&pi);
        CloseHandle(out);CloseHandle(in);if(!ok)return L"Le client scrcpy.exe n'a pas pu démarrer. Réinstallez le Setup complet; consultez le journal. Ne désactivez pas votre antivirus.";
        CloseHandle(pi.hThread);bool usb_return=false;ULONGLONG next=GetTickCount64()+2500;
        while(WaitForSingleObject(pi.hProcess,150)==WAIT_TIMEOUT) {
            if(stop_requested.load()||closing.load()){end_child(pi);break;}
            if(route.type==Transport::wifi&&GetTickCount64()>=next) {
                auto u=usb_route(c,locked);next=GetTickCount64()+2500;
                if(u.type!=Transport::none){logline("Verified same-phone USB returned: restarting own client on USB.");usb_return=true;end_child(pi);break;}
            }
        }
        DWORD code=1;GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hProcess);set_active("");
        logline("Client exit code: "+std::to_string(code));
        if(stop_requested.load()||closing.load())break;
        if(!usb_return&&!recoverable(code,online(route.serial),false)) {
            if(!code)return L"Session terminée par l'utilisateur. Aucun redémarrage automatique après fermeture volontaire.";
            return L"Le client s'est arrêté alors que le transport est encore présent. Pas de boucle de relance aveugle : ouvrez le journal pour les erreurs serveur/UHID/audio. L'application Android doit accepter les manettes.";
        }
        status(L"Transport perdu ou USB revenu : reconnexion au même téléphone uniquement…");
        route=recover(c,locked,true);if(route.type==Transport::none) {
            if(stop_requested.load())break;
            return L"Reprise non établie après 120 s. Aucun autre téléphone n'a été sélectionné. Rebranchez l'USB, autorisez ADB et vérifiez l'adresse/port Wi-Fi. Les restrictions du réseau ou d'Android restent possibles.";
        }
    }
    set_active("");return L"Session arrêtée. Le serveur ADB partagé et les autres appareils n'ont pas été arrêtés. Les paramètres de capture et de son du téléphone n'ont pas été modifiés.";
}
static std::wstring prepare_wifi(Config&c) {
    c.prepared=false;
    if(c.usb.empty())return L"Sélectionnez d'abord un téléphone USB autorisé.";
    if(!endpoint(c.address).valid)return L"Adresse de connexion attendue : IPv4 privée:port, par exemple 192.168.1.9:37231. Utilisez le port de CONNEXION du débogage sans fil, pas le port d'appairage.";
    bool found=false;for(const auto&d:get_devices())if(d.usb&&d.state=="device"&&d.serial==c.usb)found=true;
    if(!found)return L"Le téléphone sélectionné n'est pas disponible en USB autorisé. Rebranchez-le pour valider la même identité sur les deux chemins.";
    auto u=phone(c.usb);if(!u.identity.valid())return L"Identité matérielle stable non lisible en ADB. Par sécurité, le repli automatique n'est pas activé; le miroir USB reste utilisable.";
    unsigned sdk=0;try{sdk=static_cast<unsigned>(std::stoul(u.sdk));}catch(...){return L"Version Android non vérifiable; aucune supposition de version n'est appliquée.";}
    if(sdk<30)return L"Android détecté : "+wide(u.android)+L". Cette préparation utilise le débogage sans fil sécurisé Android 11+. Aucun mode TCP non chiffré n'a été activé.";
    status(L"Android détecté : "+wide(u.android)+L" (API "+wide(u.sdk)+L"). Validation USB ↔ Wi-Fi du même téléphone…");
    auto connect=adb({L"connect",wide(c.address)},10000);if(connect.code)return L"ADB ne se connecte pas. Activez Débogage sans fil Android, appairez ce PC, puis saisissez l'adresse:port de connexion. Aucun adb tcpip 5555 n'est exécuté.";
    auto services=get_services();auto w=phone(c.address);
    if(!(u.identity==w.identity))return L"REFUS : l'identité du téléphone Wi-Fi ne correspond pas à celle de l'USB (ou n'est pas lisible). Aucun repli ni miroir vers ce candidat n'est autorisé.";
    if(!tls_verified(c.address,w,services))return L"Le service ADB TLS sécurisé n'a pas pu être vérifié. Vérifiez le port affiché par Débogage sans fil; un ancien port TCP non chiffré n'est pas accepté.";
    c.phone=u.identity;c.prepared=true;c.service.clear();for(const auto&s:services)if(s.address==c.address)c.service=s.name;
    return L"Wi-Fi sécurisé PRÊT pour ce téléphone. Android "+wide(u.android)+L" / API "+wide(u.sdk)+L".\r\nL'identité a été comparée en USB et Wi-Fi. L'USB reste prioritaire; retirer le câble peut interrompre brièvement image, son et manette avant reprise.\r\nSi Android change de port et que mDNS est bloqué, revalidez la nouvelle adresse. Aucune continuité sans coupure n'est garantie.";
}
static std::wstring pair_phone(const std::string&address,std::wstring &code) {
    if(!endpoint(address).valid)return L"Adresse d'appairage invalide : utilisez l'IPv4 privée et le port affichés dans Associer avec un code sur Android.";
    if(code.size()!=6||!std::all_of(code.begin(),code.end(),[](wchar_t c){return c>=L'0'&&c<=L'9';}))return L"Le code d'appairage doit contenir 6 chiffres. Il n'est jamais enregistré.";
    std::string input=utf8(code)+"\n";SecureZeroMemory(code.data(),code.size()*sizeof(wchar_t));code.clear();
    status(L"Appairage sécurisé Android en cours. Le code temporaire ne sera pas conservé…");
    auto r=capture({join(base,L"adb.exe"),L"pair",wide(address)},20000,input);SecureZeroMemory(input.data(),input.size());
    if(r.code||r.text.find("Successfully paired")==std::string::npos)return L"Appairage non confirmé. Le code/port a peut-être expiré. Gardez le dialogue Android ouvert et recommencez. Le code n'a pas été écrit au journal. Cette étape seule ne valide pas encore le repli.";
    return L"Appairage confirmé. Fermez la fenêtre de code sur Android, relevez l'ADRESSE DE CONNEXION (port différent), saisissez-la puis cliquez Valider Wi-Fi en gardant l'USB branché.";
}
static std::wstring diagnostic(const Config&c) {
    std::string report="LATCHI Mirror Original 1.1.0 LOCAL DIAGNOSTIC\r\nMay contain hardware/phone identifiers/IP. Review before sharing. No upload.\r\nNo physical compatibility or latency certification.\r\n\r\n";
    DISPLAY_DEVICEW display{};display.cb=sizeof(display);for(DWORD i=0;EnumDisplayDevicesW(nullptr,i,&display,0);++i){report+="Windows display adapter: "+utf8(display.DeviceString)+"\r\n";display={};display.cb=sizeof(display);}
    wchar_t value[256];DWORD size=sizeof(value);if(RegGetValueW(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",L"CurrentBuildNumber",RRF_RT_REG_SZ,nullptr,value,&size)==ERROR_SUCCESS)report+="Windows build: "+utf8(value)+"\r\n";
    status(L"Diagnostic LOCAL : bougez les sticks et appuyez sur la manette pendant 5 secondes. Les valeurs des boutons ne sont pas enregistrées. La reconnaissance Android sera lue si un téléphone explicite est disponible.");
    auto pc=capture({join(base,L"controller-check.exe")},12000,"",true);report+="\r\n--- PC / SDL ---\r\n"+pc.text+"\r\nPC checker exit: "+std::to_string(pc.code)+"\r\n";
    std::string serial=get_active();if(serial.empty())serial=c.usb;
    if(!serial.empty()) {
        auto p=phone(serial,true);report+="\r\nAndroid release: "+p.android+" / API "+p.sdk+"\r\nProduct: "+p.identity.maker+" "+p.identity.device+"\r\n";
        auto r=adb({L"-s",wide(serial),L"shell",L"dumpsys",L"input"},10000,true);report+="\r\n--- Android input devices (read-only; search Microsoft X-Box 360 Pad) ---\r\n"+r.text;
    } else report+="\r\nNo explicitly selected/active phone: Android input layer not queried.\r\n";
    report+="\r\n--- Interpretation ---\r\nNo PC joystick: Windows joy.cpl/cable/driver. Unmapped joystick: use supported controller mode/mapping.\r\nUHID_CREATE/UHID_INPUT in last-session.log means queued, NOT acknowledged by Android/game.\r\nNo Android X-Box device or UHID permission error: phone kernel/security support is required; no root/security bypass provided.\r\nAndroid sees HID but game ignores it: app support/settings required; GameHub not guaranteed.\r\nAudio: stock SDL3 logical SYSTEM DEFAULT. Choose TV/HDMI in Windows sound settings. Apps may refuse audio capture. No demonstrated HDMI root cause.\r\n";
    if(!write_file(diaglog,report))return L"Le diagnostic n'a pas pu être enregistré dans LocalAppData.";
    return L"Diagnostic local enregistré. Il distingue PC/SDL, messages UHID du journal et reconnaissance Android. Aucune donnée envoyée. Le fichier peut contenir des identifiants : relisez-le avant de le partager.";
}
enum class Work {refresh,prepare,pair,session,diagnose};
struct Job {Work mode;Config cfg;std::string pair_address;std::wstring code;};
struct Reply {Work mode;Config cfg;std::vector<Device> devices;std::wstring text;bool save=false;};
static DWORD WINAPI work(void*ptr) {
    std::unique_ptr<Job> j(static_cast<Job*>(ptr));auto r=new Reply{};r->mode=j->mode;r->cfg=j->cfg;
    switch(j->mode) {
        case Work::refresh: {
            auto detected=adb({L"devices",L"-l"},8000);
            if(detected.code) {
                logline("ADB enumeration failed, exit "+std::to_string(detected.code)+": "+detected.text);
                r->text=L"ADB n'a pas pu terminer la détection (code "+std::to_wstring(detected.code)+L"). Ce n'est pas une preuve de panne du téléphone. Consultez le journal local; réinstallez le Setup complet si un fichier manque. Aucun périphérique n'est choisi.";
            } else {
                r->devices=devices(detected.text);
                r->text=L"Liste ADB actualisée. Choisissez un USB autorisé; acceptez l'autorisation sur l'écran du téléphone.\r\nWi-Fi : appairage sécurisé puis validation préalable obligatoires. Aucune sélection automatique d'un autre téléphone pendant une reprise.";
                if(r->devices.empty())r->text+=L"\r\nAucun appareil ADB listé. Un pilote USB OEM peut être nécessaire sur Windows.";
            }
            break;
        }
        case Work::prepare:r->text=prepare_wifi(r->cfg);r->save=true;break;
        case Work::pair:r->text=pair_phone(j->pair_address,j->code);break;
        case Work::session:r->text=run_session(r->cfg);r->save=true;break;
        case Work::diagnose:r->text=diagnostic(r->cfg);break;
    }
    if(!j->code.empty())SecureZeroMemory(j->code.data(),j->code.size()*sizeof(wchar_t));
    if(!PostMessageW(mainwin,j->mode==Work::diagnose?DIAG_DONE:DONE,0,reinterpret_cast<LPARAM>(r)))delete r;
    return 0;
}
static Config snapshot() {
    auto c=config;LRESULT sel=SendDlgItemMessageW(mainwin,USB,CB_GETCURSEL,0,0);
    c.usb=sel>0&&static_cast<size_t>(sel)<=listed.size()?listed[static_cast<size_t>(sel)-1].serial:"";
    c.address=trim(utf8(get_text(ADDRESS)));c.automatic=SendDlgItemMessageW(mainwin,FALLBACK,BM_GETCHECK,0,0)==BST_CHECKED;
    // Editing the endpoint never silently confers readiness for a new address.
    if(c.address!=config.address)c.prepared=false;
    return c;
}
static void controls() {
    for(int id:{USB,REFRESH,START,PAIR,PREPARE,ADDRESS,PAIR_ADDRESS,CODE,FALLBACK})EnableWindow(GetDlgItem(mainwin,id),!busy);
    EnableWindow(GetDlgItem(mainwin,STOP),busy);
    EnableWindow(GetDlgItem(mainwin,DIAG),!diagnosing&&(!busy||session_mode));
}
static void start_job(Work mode) {
    bool diag=mode==Work::diagnose;if((diag&&diagnosing)||(!diag&&busy))return;
    auto j=new Job{mode,snapshot(),utf8(get_text(PAIR_ADDRESS)),get_text(CODE)};
    if(mode==Work::pair)SetDlgItemTextW(mainwin,CODE,L"");
    if(!diag){stop_requested=false;busy=true;session_mode=mode==Work::session;}else diagnosing=true;
    controls();status(mode==Work::session?L"Vérification de l'identité et du transport explicite…":L"Opération locale en cours…");
    HANDLE h=CreateThread(nullptr,0,work,j,0,nullptr);
    if(!h){delete j;if(diag)diagnosing=false;else busy=false;controls();return;}
    if(diag)diag_handle=h;else worker_handle=h;
}
static int px(int x){return static_cast<int>(x*scale+.5);}
static HWND control(const wchar_t*cls,const wchar_t*text,int id,int x,int y,int w,int h,DWORD style=0) {
    HWND c=CreateWindowExW(!wcscmp(cls,L"EDIT")?WS_EX_CLIENTEDGE:0,cls,text,WS_CHILD|WS_VISIBLE|style,
                           px(x),px(y),px(w),px(h),mainwin,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),instance,nullptr);
    SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(normalfont),TRUE);return c;
}
static void ui_create() {
    control(L"STATIC",L"",0,0,0,0,0);
    HWND title=control(L"STATIC",L"LATCHI MIRROR",201,88,17,520,32);SendMessageW(title,WM_SETFONT,reinterpret_cast<WPARAM>(titlefont),TRUE);
    control(L"STATIC",L"ORIGINAL 1.1.0   /   WINDOWS INTEL · AMD x64",202,90,56,650,25);
    control(L"STATIC",L"USB d'abord. Votre téléphone, votre écran, vos commandes.",203,24,100,770,26);
    control(L"BUTTON",L"1  Téléphone USB",0,20,130,780,80,BS_GROUPBOX);
    control(L"COMBOBOX",L"",USB,36,160,570,180,CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL);
    control(L"BUTTON",L"Actualiser",REFRESH,620,158,160,30,WS_TABSTOP);
    SendDlgItemMessageW(mainwin,USB,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Choisir un téléphone USB autorisé"));SendDlgItemMessageW(mainwin,USB,CB_SETCURSEL,0,0);
    control(L"BUTTON",L"2  Préparer le Wi-Fi sécurisé (Android 11+)",0,20,220,780,184,BS_GROUPBOX);
    control(L"STATIC",L"Connexion IPv4:port",0,36,247,190,20);
    control(L"EDIT",wide(config.address).c_str(),ADDRESS,226,242,280,27,ES_AUTOHSCROLL|WS_TABSTOP);
    control(L"BUTTON",L"Valider Wi-Fi (USB)",PREPARE,522,241,258,30,WS_TABSTOP);
    control(L"STATIC",L"Appairage IPv4:port",0,36,285,190,20);
    control(L"EDIT",L"",PAIR_ADDRESS,226,280,174,27,ES_AUTOHSCROLL|WS_TABSTOP);
    control(L"EDIT",L"",CODE,410,280,96,27,ES_PASSWORD|ES_NUMBER|WS_TABSTOP);SendDlgItemMessageW(mainwin,CODE,EM_SETLIMITTEXT,6,0);
    control(L"BUTTON",L"Appairer (code 6 chiffres)",PAIR,522,279,258,30,WS_TABSTOP);
    control(L"BUTTON",L"Repli Wi-Fi automatique après validation du même téléphone",FALLBACK,36,318,740,25,BS_AUTOCHECKBOX|WS_TABSTOP);
    SendDlgItemMessageW(mainwin,FALLBACK,BM_SETCHECK,config.automatic?BST_CHECKED:BST_UNCHECKED,0);
    HWND note=control(L"STATIC",L"Sur Android : Options développeur → Débogage sans fil → Associer avec un code.\r\nLes ports d'appairage et de connexion sont différents. Aucun mode TCP non chiffré activé.",0,36,350,740,43);
    SendMessageW(note,WM_SETFONT,reinterpret_cast<WPARAM>(smallfont),TRUE);
    control(L"BUTTON",L"DÉMARRER",START,22,420,192,42,WS_TABSTOP|BS_OWNERDRAW);
    control(L"BUTTON",L"Arrêter",STOP,224,420,116,42,WS_TABSTOP);
    control(L"BUTTON",L"Tester manette / Android",DIAG,350,420,250,42,WS_TABSTOP);
    control(L"BUTTON",L"Sortie son Windows",SOUND,610,420,188,42,WS_TABSTOP);
    control(L"EDIT",config.prepared?L"Wi-Fi prévalidé enregistré pour un téléphone. L'identité et le service sécurisé seront revérifiés à la connexion. L'USB reste prioritaire.":L"Branchez le téléphone en USB, autorisez le débogage puis actualisez. Préparez le Wi-Fi AVANT de retirer le câble. Les effets PC sont OFF à chaque session; plein écran = étirement automatique.",STATUS,22,480,776,103,ES_READONLY|ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL);
    control(L"BUTTON",L"Journal de session (local)",LOG,22,599,250,30,WS_TABSTOP);
    control(L"BUTTON",L"Guide / limites / licences",HELP,286,599,250,30,WS_TABSTOP);
    HWND privacy=control(L"STATIC",L"Aucun envoi de diagnostics",0,548,605,250,22);SendMessageW(privacy,WM_SETFONT,reinterpret_cast<WPARAM>(smallfont),TRUE);
    controls();
}
static LRESULT CALLBACK wndproc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
        case WM_CREATE:mainwin=w;ui_create();return 0;
        case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT r;GetClientRect(w,&r);r.bottom=px(88);HBRUSH b=CreateSolidBrush(RGB(12,29,53));FillRect(dc,&r,b);DeleteObject(b);DrawIconEx(dc,px(22),px(17),LoadIconW(instance,MAKEINTRESOURCEW(1)),px(52),px(52),0,nullptr,DI_NORMAL);EndPaint(w,&ps);return 0;}
        case WM_CTLCOLORSTATIC:{int id=GetDlgCtrlID(reinterpret_cast<HWND>(lp));HDC dc=reinterpret_cast<HDC>(wp);if(id==201||id==202){SetTextColor(dc,RGB(228,244,249));SetBkColor(dc,RGB(12,29,53));static HBRUSH b=CreateSolidBrush(RGB(12,29,53));return reinterpret_cast<LRESULT>(b);}break;}
        case WM_DRAWITEM:{auto d=reinterpret_cast<DRAWITEMSTRUCT*>(lp);if(d->CtlID==START){bool enabled=!(d->itemState&ODS_DISABLED);HBRUSH b=CreateSolidBrush(enabled?RGB(18,115,105):RGB(135,148,151));FillRect(d->hDC,&d->rcItem,b);DeleteObject(b);SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,RGB(255,255,255));SelectObject(d->hDC,normalfont);DrawTextW(d->hDC,L"DÉMARRER",-1,&d->rcItem,DT_CENTER|DT_VCENTER|DT_SINGLELINE);if(d->itemState&ODS_FOCUS)DrawFocusRect(d->hDC,&d->rcItem);return TRUE;}break;}
        case WM_COMMAND:switch(LOWORD(wp)) {
            case REFRESH:start_job(Work::refresh);break;
            case START:start_job(Work::session);break;
            case PREPARE:start_job(Work::prepare);break;
            case PAIR:start_job(Work::pair);break;
            case DIAG:start_job(Work::diagnose);break;
            case STOP:stop_requested=true;SetDlgItemTextW(w,STATUS,L"Arrêt demandé. Fermeture du client de cette session uniquement…");break;
            case LOG:ShellExecuteW(w,L"open",L"notepad.exe",quote(sessionlog).c_str(),nullptr,SW_SHOW);break;
            case HELP:ShellExecuteW(w,L"open",join(base,L"START-HERE.html").c_str(),nullptr,nullptr,SW_SHOW);break;
            case SOUND:if(reinterpret_cast<INT_PTR>(ShellExecuteW(w,L"open",L"ms-settings:sound",nullptr,nullptr,SW_SHOW))<=32)ShellExecuteW(w,L"open",L"control.exe",L"mmsys.cpl",nullptr,SW_SHOW);break;
        }return 0;
        case UPDATE:{std::unique_ptr<std::wstring> s(reinterpret_cast<std::wstring*>(lp));SetDlgItemTextW(w,STATUS,s->c_str());return 0;}
        case DONE:case DIAG_DONE:{std::unique_ptr<Reply> r(reinterpret_cast<Reply*>(lp));
            if(msg==DIAG_DONE){diagnosing=false;if(diag_handle){CloseHandle(diag_handle);diag_handle=nullptr;}}
            else {busy=false;session_mode=false;if(worker_handle){CloseHandle(worker_handle);worker_handle=nullptr;}}
            if(r->mode==Work::refresh){listed.clear();for(auto d:r->devices)if(d.usb)listed.push_back(d);SendDlgItemMessageW(w,USB,CB_RESETCONTENT,0,0);SendDlgItemMessageW(w,USB,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Choisir un téléphone USB autorisé"));unsigned selected=0,allowed=0,last=0;
                for(size_t i=0;i<listed.size();++i){auto text=wide(listed[i].serial+"  ["+listed[i].state+"]  "+listed[i].label);SendDlgItemMessageW(w,USB,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));if(listed[i].serial==config.usb)selected=static_cast<unsigned>(i)+1;if(listed[i].state=="device"){++allowed;last=static_cast<unsigned>(i)+1;}}
                if(!selected&&allowed==1)selected=last;
                SendDlgItemMessageW(w,USB,CB_SETCURSEL,selected,0);
            }
            if(r->save){config=r->cfg;save_config(config);SetDlgItemTextW(w,ADDRESS,wide(config.address).c_str());}
            SetDlgItemTextW(w,STATUS,r->text.c_str());controls();
            if(msg==DIAG_DONE&&!close_pending)ShellExecuteW(w,L"open",L"notepad.exe",quote(diaglog).c_str(),nullptr,SW_SHOW);
            if(close_pending&&!busy&&!diagnosing)DestroyWindow(w);
            return 0;}
        case WM_TIMER:if(!ui_smoke.empty()){KillTimer(w,1);write_file(ui_smoke,"{\"ui_created\":true,\"version\":\"1.1.0\",\"arch\":\"x64\",\"physical_device_tested\":false}\n");DestroyWindow(w);}return 0;
        case WM_CLOSE:closing=true;stop_requested=true;if(busy||diagnosing){close_pending=true;SetDlgItemTextW(w,STATUS,L"Fermeture après arrêt des opérations locales en cours…");return 0;}DestroyWindow(w);return 0;
        case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
static int self_test(const std::wstring&path) {
    unsigned checks=0,failures=0;auto check=[&](bool b){++checks;if(!b)++failures;};
    auto a=session_args("SERIAL selected & no shell");check(a.size()==4);check(a[1]==L"--serial=SERIAL selected & no shell");check(a[2]==L"--gamepad=uhid");
    auto cmd=command(a);for(const auto*s:{L"--video-",L"--audio-",L"--max-",L"--hwdec",L"--render-driver",L"--stay-awake",L"--keep-active",L"--tcpip",L"--select-usb"})check(cmd.find(s)==std::wstring::npos);
    std::vector<std::wstring> inputs={L"C:\\a folder\\app.exe",L"",L"hello world",L"quote\"test",L"C:\\trailing\\",L"phone; & not-a-shell",L"مسار عربي",L"\\\\\\\"",L"x\\\\\\"};
    int count=0;wchar_t**parsed=CommandLineToArgvW(command(inputs).c_str(),&count);check(parsed&&count==static_cast<int>(inputs.size()));
    if(parsed){for(int i=0;i<count;++i)check(parsed[i]==inputs[static_cast<size_t>(i)]);LocalFree(parsed);}
    Identity locked={"one","ace5","OnePlus"},other={"two","ace5","OnePlus"};
    check(choose(locked,true,{{Transport::usb,"wrong",other,true},{Transport::wifi,"correct",locked,true}}).serial=="correct");
    check(choose(locked,false,{{Transport::wifi,"correct",locked,true}}).type==Transport::none);
    check(choose(locked,true,{{Transport::wifi,"wifi",locked,true},{Transport::usb,"usb",locked,true}}).type==Transport::usb);
    check(endpoint("192.168.1.9:37231").valid);check(!endpoint("1.2.3.4:5555").valid);check(!recoverable(0,false,false));check(!recoverable(2,false,true));check(sizeof(void*)==8);
    std::string result="{\"product\":\"LATCHI Mirror Original\",\"version\":\"1.1.0\",\"arch\":\"x64\",\"checks\":"+std::to_string(checks)+",\"failures\":"+std::to_string(failures)+",\"explicit_serial_stock_media\":true,\"physical_hardware_tested\":false}\n";
    return write_file(path,result)&&!failures?0:1;
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int show) {
    instance=inst;InitializeCriticalSection(&route_lock);
    wchar_t module[32768];DWORD n=GetModuleFileNameW(nullptr,module,32768);if(!n||n>=32768)return 1;
    base=std::wstring(module,n);base.resize(base.find_last_of(L"\\/"));
    SetEnvironmentVariableW(L"ADB",join(base,L"adb.exe").c_str());SetEnvironmentVariableW(L"SCRCPY_SERVER_PATH",join(base,L"scrcpy-server").c_str());
    SetEnvironmentVariableW(L"SDL_GAMECONTROLLERCONFIG_FILE",join(base,L"gamecontrollerdb.txt").c_str());
    int argc=0;wchar_t**argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    for(int i=1;argv&&i<argc;++i){std::wstring s=argv[i];
        if(s.rfind(L"--self-test=",0)==0){int code=self_test(s.substr(12));LocalFree(argv);return code;}
        if(s.rfind(L"--test-child=",0)==0){auto r=capture({join(base,L"scrcpy.exe"),L"--version"},30000);bool ok=write_file(s.substr(13),r.text);LocalFree(argv);return ok?static_cast<int>(r.code):1;}
        if(s.rfind(L"--ui-smoke=",0)==0)ui_smoke=s.substr(11);
    }
    if(argv)LocalFree(argv);
    wchar_t local[MAX_PATH];if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,local)))return 1;
    localdir=join(local,L"LATCHI");CreateDirectoryW(localdir.c_str(),nullptr);localdir=join(localdir,L"MirrorOriginal");CreateDirectoryW(localdir.c_str(),nullptr);
    ini=join(localdir,L"settings.ini");sessionlog=join(localdir,L"last-session.log");diaglog=join(localdir,L"diagnostics.log");config=load_config();
    INITCOMMONCONTROLSEX icc={sizeof(icc),ICC_STANDARD_CLASSES};InitCommonControlsEx(&icc);
    HDC dc=GetDC(nullptr);scale=GetDeviceCaps(dc,LOGPIXELSX)/96.;ReleaseDC(nullptr,dc);
    RECT workarea;SystemParametersInfoW(SPI_GETWORKAREA,0,&workarea,0);scale=std::min(scale,(workarea.bottom-workarea.top-44)/650.);scale=std::max(.65,scale);
    normalfont=CreateFontW(-px(15),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    titlefont=CreateFontW(-px(28),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    smallfont=CreateFontW(-px(13),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    WNDCLASSW wc{};wc.lpfnWndProc=wndproc;wc.hInstance=inst;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);wc.lpszClassName=L"LATCHI Mirror Original 1.1";
    if(!RegisterClassW(&wc))return 1;
    DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT rect={0,0,px(820),px(650)};AdjustWindowRectEx(&rect,style,FALSE,0);
    HWND w=CreateWindowExW(0,wc.lpszClassName,L"LATCHI Mirror Original 1.1.0",style,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,inst,nullptr);if(!w)return 1;
    ShowWindow(w,show);UpdateWindow(w);
    if(!ui_smoke.empty())SetTimer(w,1,1500,nullptr);else start_job(Work::refresh);
    MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){if(!IsDialogMessageW(w,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}
    DeleteObject(normalfont);DeleteObject(titlefont);DeleteObject(smallfont);DeleteCriticalSection(&route_lock);return 0;
}
