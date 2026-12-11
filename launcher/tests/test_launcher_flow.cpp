// Apache-2.0. Includes the actual production manager, with FAKE adjacent
// processes in a dedicated temporary test directory. No physical devices.
#define wWinMain latchi_unused_gui_entry
#include "../launcher.cpp"
#undef wWinMain
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAIL "<<__LINE__<<": "<<#x<<"\n";return 1;}}while(0)
static std::string file_text(const fs::path&p){std::ifstream in(p);return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};}
int wmain(int argc,wchar_t**argv){
 CHECK(argc==2);base=argv[1];fs::path folder(base);CHECK(fs::is_regular_file(folder/"adb.exe")&&fs::is_regular_file(folder/"scrcpy.exe"));
 sessionlog=(folder/"session.log").wstring();InitializeCriticalSection(&route_lock);
 std::ofstream(folder/"phase.txt")<<"0";std::ofstream(folder/"mode.txt")<<"normal";std::ofstream(folder/"connected.txt")<<"0";std::ofstream(folder/"events.log")<<"";
 Config c;c.usb="USB-TARGET";c.phone={"STABLE-TARGET","ace5","OnePlus"};c.prepared=c.automatic=true;c.address="192.168.1.9:37111";c.service="adb-TEST-PHONE";
 auto result=run_session(c);auto events=file_text(folder/"events.log");std::cout<<events;
 CHECK(result.find(L"terminée par l'utilisateur")!=std::wstring::npos);
 CHECK(events=="CLIENT USB-TARGET\nCONNECT 192.168.1.9:37001\nCLIENT 192.168.1.9:37001\nCLIENT USB-TARGET\n");
 CHECK(c.address=="192.168.1.9:37001");CHECK(get_active().empty());
 std::ofstream(folder/"phase.txt")<<"1";std::ofstream(folder/"mode.txt")<<"mismatch";
 CHECK(wifi_route(c,c.phone).type==Transport::none); // IP belongs to another identity -> refuse
 c.automatic=false;CHECK(wifi_route(c,c.phone).type==Transport::none);
 c.automatic=true;c.prepared=false;CHECK(wifi_route(c,c.phone).type==Transport::none);
 c.prepared=true;CHECK(wifi_route(c,Identity{"OTHER","ace5","OnePlus"}).type==Transport::none);
 stop_requested=true;CHECK(recover(c,c.phone,true).type==Transport::none);stop_requested=false;
 CHECK(file_text(folder/"events.log").find("WRONG-")==std::string::npos);
 DeleteCriticalSection(&route_lock);
 std::cout<<"launcher flow: "<<checks<<" checks PASS; REAL manager + FAKE processes: USB loss -> authorized same-phone TLS Wi-Fi/mDNS port refresh -> USB priority -> user close, wrong-phone/cancel/no-preparation refusals. NOT physical network testing.\n";
 return 0;
}
