// LATCHI Mirror Original 1.1.0 — deterministic connection policy, Apache-2.0.
// No processes, network, device mutation, credentials, or implicit device choice.
#ifndef LATCHI_CONNECTION_H
#define LATCHI_CONNECTION_H
#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <vector>
namespace latchi {
inline std::string trim(const std::string &s) {
    auto b=s.find_first_not_of(" \t\r\n");
    return b==std::string::npos?"":s.substr(b,s.find_last_not_of(" \t\r\n")-b+1);
}
inline std::vector<std::string> lines(const std::string &s) {
    std::vector<std::string> out; std::istringstream in(s); std::string line;
    while(std::getline(in,line))out.push_back(trim(line));
    return out;
}
struct Endpoint { std::string text,ip; unsigned port=0; bool valid=false; };
inline Endpoint endpoint(const std::string &raw) {
    Endpoint e; e.text=trim(raw); auto colon=e.text.find(':');
    if(colon==std::string::npos||e.text.find(':',colon+1)!=std::string::npos)return e;
    e.ip=e.text.substr(0,colon); auto p=e.text.substr(colon+1);
    if(p.empty()||p.size()>5||!std::all_of(p.begin(),p.end(),[](unsigned char c){return std::isdigit(c);}))return e;
    e.port=static_cast<unsigned>(std::stoul(p)); if(!e.port||e.port>65535)return e;
    unsigned oct[4]={}; std::istringstream in(e.ip); std::string part; unsigned n=0;
    while(std::getline(in,part,'.')) {
        if(n==4||part.empty()||part.size()>3||!std::all_of(part.begin(),part.end(),[](unsigned char c){return std::isdigit(c);}))return e;
        if(part.size()>1&&part[0]=='0')return e; // unambiguous dotted decimal only
        oct[n]=static_cast<unsigned>(std::stoul(part)); if(oct[n++]>255)return e;
    }
    if(n!=4||e.ip.back()=='.'||oct[3]==0||oct[3]==255)return e;
    e.valid=oct[0]==10||(oct[0]==172&&oct[1]>=16&&oct[1]<=31)||(oct[0]==192&&oct[1]==168);
    return e; // private LAN IPv4 only; no DNS, URL, shell, or public endpoint
}
struct Identity {
    std::string serial,device,maker;
    bool valid() const {
        if(serial.empty()||device.empty()||maker.empty()||serial.size()>128)return false;
        std::string lower=serial;std::transform(lower.begin(),lower.end(),lower.begin(),[](unsigned char c){return std::tolower(c);});
        if(lower=="unknown"||lower=="null"||lower=="none"||lower=="0123456789abcdef")return false;
        return serial.find_first_not_of('0')!=std::string::npos;
    }
    bool operator==(const Identity &b) const {return valid()&&b.valid()&&serial==b.serial&&device==b.device&&maker==b.maker;}
};
struct Device {std::string serial,state,label;bool usb=false;};
inline std::vector<Device> devices(const std::string &s) {
    std::vector<Device> out;
    for(const auto &line:lines(s)) {
        std::istringstream in(line);Device d;in>>d.serial>>d.state;
        if(d.serial.empty()||d.state.empty()||d.serial=="List"||d.serial[0]=='*')continue;
        if(d.state!="device"&&d.state!="offline"&&d.state!="unauthorized"&&d.state!="recovery"&&d.state!="sideload")continue;
        std::getline(in,d.label);d.label=trim(d.label);
        d.usb=d.serial.find(':')==std::string::npos&&d.serial.find("._adb-tls-")==std::string::npos&&d.serial.rfind("emulator-",0)!=0;
        out.push_back(d);
    }return out;
}
struct Service {std::string name,address;};
inline std::vector<Service> tls_services(const std::string &s) {
    std::vector<Service> out;
    for(const auto &line:lines(s)) {
        std::istringstream in(line);std::string name,type,addr;in>>name>>type>>addr;
        if(type=="_adb-tls-connect._tcp"&&endpoint(addr).valid)out.push_back({name,addr});
    }return out;
}
enum class Transport {none,usb,wifi};
struct Candidate {Transport type;std::string serial;Identity identity;bool authorized;};
inline Candidate choose(const Identity &locked,bool wifi_prepared,const std::vector<Candidate> &routes) {
    for(auto type:{Transport::usb,Transport::wifi}) {
        if(type==Transport::wifi&&!wifi_prepared)continue;
        for(const auto &r:routes)if(r.type==type&&r.authorized&&r.identity==locked)return r;
    }return {Transport::none,"",{},false};
}
inline bool recoverable(unsigned exit_code,bool transport_present,bool user_stop) {
    return !user_stop&&(exit_code==2||(exit_code!=0&&!transport_present));
}
}
#endif
