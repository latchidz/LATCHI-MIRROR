// Apache-2.0. Policy/unit regressions, NOT physical ADB/Wi-Fi/device tests.
#include "connection.h"
#include <cstdio>
#include <cstdlib>
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::abort();}}while(0)
int main(){
 using namespace latchi;
 for(auto ip:{"192.168.1.9","10.0.0.7","172.16.2.3","172.31.254.1"})for(auto p:{1,5555,37231,65535})CHECK(endpoint(std::string(ip)+":"+std::to_string(p)).valid);
 for(auto s:{"","localhost:5555","127.0.0.1:5555","8.8.8.8:5555","192.168.1.9:0","192.168.1.9:65536","192.168.1.9:-1","192.168.1.9:5x","192.168.1.9:5555;evil","192.168.1.9:5555 &","192.168.1.9:5555:9","[::1]:5555","192.168.1:5555","192.168.1.256:5555","192.168.1.0:5555","192.168.1.255:5555","192.168.01.9:5555","192.168.1.9.:5555","172.15.1.1:5555","172.32.1.1:5555","192.168.1.9:99999999999999999999999999"})CHECK(!endpoint(s).valid);
 auto d=devices("List of devices attached\r\nABC device product:phone model:Ace5 transport_id:1\nOTHER unauthorized\n192.168.1.9:37231 device\nadb-ABC-random._adb-tls-connect._tcp device\nemulator-5554 device\nBAD offline\n* daemon started successfully *\n");
 CHECK(d.size()==6);CHECK(d[0].usb&&d[1].usb&&d[5].usb);CHECK(!d[2].usb&&!d[3].usb&&!d[4].usb);CHECK(d[1].state=="unauthorized");
 auto s=tls_services("List of discovered mdns services\nadb-ABC-random _adb-tls-connect._tcp 192.168.1.9:37231\nother _adb-tls-pairing._tcp 192.168.1.9:32341\nlegacy _adb._tcp 192.168.1.10:5555\npublic _adb-tls-connect._tcp 1.2.3.4:4000\n");CHECK(s.size()==1&&s[0].name=="adb-ABC-random");
 Identity a={"ABC123","ace5","OnePlus"},b={"XYZ456","other","Other"};CHECK(a.valid()&&b.valid()&&!(a==b));
 for(auto serial:{"","unknown","UNKNOWN","null","0000000","0123456789abcdef"})CHECK(!(Identity{serial,"p","m"}).valid());
 // Every ordering and authorization combination: same-phone only, USB first.
 for(unsigned bits=0;bits<256;++bits)for(unsigned flip=0;flip<2;++flip)for(unsigned allow=0;allow<2;++allow){
  std::vector<Candidate> r={{Transport::usb,"usb-other",bits&1?a:b,!!(bits&2)}, {Transport::wifi,"wifi-other",bits&4?a:b,!!(bits&8)}, {Transport::usb,"usb",bits&16?a:b,!!(bits&32)}, {Transport::wifi,"wifi",bits&64?a:b,!!(bits&128)}};
  if(flip)std::reverse(r.begin(),r.end());
  auto selected=choose(a,allow,r);
  bool usb=false,wifi=false;for(auto c:r)if(c.authorized&&c.identity==a){usb|=c.type==Transport::usb;wifi|=c.type==Transport::wifi;}
  CHECK(selected.type==(usb?Transport::usb:allow&&wifi?Transport::wifi:Transport::none));
  CHECK(selected.type==Transport::none||(selected.authorized&&selected.identity==a));
  CHECK(choose({},true,r).type==Transport::none);
 }
 // User close never causes restart; failure with live transport is not retried.
 for(unsigned code=0;code<5;++code)for(unsigned live=0;live<2;++live)for(unsigned stop=0;stop<2;++stop)CHECK(recoverable(code,live,stop)==(!stop&&(code==2||(code!=0&&!live))));
 std::printf("connection policy: %u checks PASS; private endpoints, explicit locked identity, USB priority, TLS-only discovery, no wrong-phone fallback\n",checks);
}
