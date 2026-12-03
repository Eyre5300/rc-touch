#include "network_policy.h"
#include <cassert>
#include <iostream>

constexpr uint32_t ip(unsigned a,unsigned b,unsigned c,unsigned d) { return a<<24|b<<16|c<<8|d; }
int main() {
  using rc::usableLease;
  const auto mask=ip(255,255,255,0), gateway=ip(192,168,50,1), host=ip(192,168,50,240);
  assert(usableLease(host,mask,gateway));
  assert(!usableLease(ip(169,254,111,128),ip(255,255,0,0),ip(169,254,1,1)));
  assert(!usableLease(0,mask,gateway));
  assert(!usableLease(host,mask,0));
  assert(!usableLease(host,mask,host));
  assert(!usableLease(host,mask,ip(192,168,4,1)));
  assert(!usableLease(host,ip(255,0,255,0),gateway));
  assert(!usableLease(ip(192,168,50,255),mask,gateway));
  assert(!usableLease(ip(192,168,50,0),mask,gateway));
  assert(!usableLease(host,mask,ip(192,168,50,255)));
  assert(!usableLease(host,mask,ip(192,168,50,0)));
  assert(!usableLease(ip(127,0,0,2),ip(255,0,0,0),ip(127,0,0,1)));
  assert(!usableLease(ip(224,0,0,2),mask,ip(224,0,0,1)));

  rc::ReconnectPolicy p;p.start(0);
  assert(!p.tick(59999,false,false,true,false).retry);
  auto first=p.tick(60000,false,false,true,false);
  assert(first.retry && first.openPortal && first.resetStation && p.attempts==2);
  assert(!p.tick(60001,false,true,true,false).openPortal);
  assert(p.tick(120000,false,true,true,false).retry && p.attempts==3);
  // A newly associated station gets uninterrupted time to finish DHCP.
  auto held=p.tick(180000,false,true,true,true);
  assert(!held.retry && !held.openPortal);
  assert(p.tick(180001,false,true,true,false).retry && p.attempts==4);
  assert(!p.tick(240001,false,true,true,false).retry);
  assert(p.retryIn(240001)==30000);
  assert(p.tick(270001,false,true,true,false).retry);
  unsigned recovery=0;
  for(uint32_t t=270002;t<=3600000;t++) {
    auto d=p.tick(t,false,true,true,false);
    if(d.retry)++recovery;
    assert(!d.closePortal && !d.openPortal);
  }
  assert(recovery==36); // at most one retry per 90 seconds after initial attempts
  assert(!p.tick(3600001,true,true,true,false).closePortal);
  assert(!p.tick(3605000,true,true,true,false).closePortal);
  assert(p.tick(3605001,true,true,true,false).closePortal && p.attempts==0);
  assert(!p.tick(3605002,true,true,false,false).closePortal);
  // A previously good connection starts recovery promptly after loss.
  assert(p.tick(3606000,false,false,true,false).retry);
  p.start(0);held=p.tick(120000,false,false,true,true);
  assert(!held.retry && !held.openPortal);
  assert(p.tick(120001,false,false,true,false).retry);
  p.tick(130000,true,true,true,false);
  assert(!p.tick(136000,true,true,true,true).closePortal);
  assert(p.tick(136001,true,true,true,false).closePortal);
  p.start(0xfffffff0u);
  assert(!p.tick(uint32_t(0xfffffff0u+59999u),false,false,true,false).retry);
  assert(p.tick(uint32_t(0xfffffff0u+60000u),false,false,true,false).retry);
  p.start(0);p.tick(60000,false,true,true,false);p.tick(61000,true,true,true,false);
  assert(!p.tick(62000,false,true,true,true).closePortal && p.attempts==2);
  std::cout << "PASS: valid lease checks, minute-long connection window, DHCP/OTA hold, bounded 1-hour outage, immediate recovery after link loss, stable AP exit, manual AP, millis wrap\n";
}
