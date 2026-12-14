#include "control.h"
#include <cassert>
#include <iostream>
#include <random>
#include <string>
#include <vector>
static uint16_t output;
static bool power;
static std::vector<uint16_t> transitions;
void mask(uint16_t m){output=m;transitions.push_back(m);}
void supply(bool p){power=p;}
uint32_t rng(){return 7;}
rc::Program parsed(const char* cmd){rc::Program p;assert(rc::parse(cmd,p)==nullptr);return p;}
int main(){
  auto p=parsed("NOW_0S01,fD1f4,aL64-1f4_10");
  assert(p.count==3 && p.repeat==10 && p.steps[1].channel==15 && p.steps[1].low==500);
  assert(p.steps[2].low==100 && p.steps[2].high==500);
  assert(parsed("NOW__0").stop);
  assert(parsed("NOW_0S3e7fc18_65535").steps[0].low==65535000);
  const char* invalid[]={"", "NOW_", "NOW_0S01_0", "NOW_0S0_1", "NOW_0S01_a", "NOW_0S01_65536", "NOW_gS01_1", "NOW_0X01_1", "NOW_cU01_1", "NOW_fN01_1", "NOW_0S01,_1", "NOW_,0S01_1", "NOW_0S01__1", "NOW_0Sff-01_1", "NOW_0S3e7fc19_1", "NOW_0Sffffffff_1", "NOW_0S01_1junk", "NOW_0S0x1_1", "NOW_0S01_-1"};
  for(auto s:invalid){rc::Program bad;assert(rc::parse(s,bad)!=nullptr);}
  std::string oversized="NOW_"+std::string(250,'0')+"_1";rc::Program bad;assert(rc::parse(oversized.c_str(),bad));
  rc::Engine e(mask,supply,rng);
  e.start(parsed("NOW_0S01_1"),0);assert(output==1);
  e.tick(99);assert(output==1);e.tick(100);assert(output==0 && e.running());
  e.tick(200);assert(e.running());e.tick(201);assert(e.state==rc::State::Completed && output==0 && e.completedLoops==1);
  transitions.clear();e.start(parsed("NOW_fD01_1"),0);
  e.tick(85);e.tick(305);e.tick(375);e.tick(475);e.tick(476);
  assert((transitions==std::vector<uint16_t>{32768,0,32768,0,0}));assert(e.state==rc::State::Completed);
  e.start(parsed("NOW_aL01_1"),0);e.tick(999);assert(output==1024);e.tick(1000);assert(output==0);e.tick(1100);e.tick(1101);assert(!e.running());
  e.start(parsed("NOW_0S01,1S01_2"),0);for(unsigned t=0;t<=804;t++)e.tick(t);
  assert(e.state==rc::State::Completed && e.completedLoops==2 && output==0);
  for(unsigned t:{0,50,100,201,350,475}){e.start(parsed("NOW_fD01_5"),0);e.tick(t);e.cancel("test");assert(output==0 && e.state==rc::State::Cancelled);e.tick(t+99999);assert(output==0);}
  e.start(parsed("NOW_0S01_1"),0xfffffff0u);e.tick(0x53);assert(output==1);e.tick(0x54);assert(output==0);e.tick(0xb8);e.tick(0xb9);assert(e.state==rc::State::Completed);
  e.start(parsed("NOW_0P01,0Q01_1"),0);assert(!power);for(unsigned t=0;t<=102;t++)e.tick(t);assert(power && e.state==rc::State::Completed);
  transitions.clear();e.start(parsed("NOW_0U0a_1"),0);for(unsigned t=1;t<=1110;t++)e.tick(t);
  assert((transitions==std::vector<uint16_t>{1,3,2,6,4,12,8,24,16,0,0}));assert(e.state==rc::State::Completed);
  transitions.clear();e.start(parsed("NOW_bN0a_1"),0);for(unsigned t=1;t<=1110;t++)e.tick(t);
  assert((transitions==std::vector<uint16_t>{32768,49152,16384,24576,8192,12288,4096,6144,2048,0,0}));
  e.start(parsed("NOW_0S64-6e_1"),0);e.tick(100);e.tick(200);e.tick(306);assert(e.running());e.tick(307);assert(!e.running());
  e.start(parsed("NOW_0S3e7fc18_1"),0);e.tick(100);e.tick(200);e.tick(65535199);assert(e.running());e.tick(65535200);assert(!e.running());
  // Zero wait must not collapse contact phases or produce a busy loop.
  transitions.clear();e.start(parsed("NOW_0U00_1"),0);
  for(unsigned t=0;t<300;t++)e.tick(t);
  assert(e.running() && !output);e.tick(300);
  assert(!e.running() && (transitions==std::vector<uint16_t>{1,3,2,6,4,12,8,24,16,0,0}));
  transitions.clear();e.start(parsed("NOW_bN00_1"),0xfffffff0u);
  for(unsigned t=0;t<=300;t++)e.tick(0xfffffff0u+t);
  assert(!e.running() && (transitions==std::vector<uint16_t>{32768,49152,16384,24576,8192,12288,4096,6144,2048,0,0}));
  e.start(parsed("NOW_0S00,1S00_2"),0);
  for(unsigned t=0;t<=800;t++)e.tick(t);
  assert(!e.running() && !output && e.completedLoops==2);
  e.start(parsed("NOW_0U00_65535"),0);e.tick(30);assert(output==3);
  e.cancel("test");e.tick(6000);assert(!e.running() && !output);
  e.start(parsed("NOW_0U1e_1"),0);for(unsigned t=0;t<1330;t++)e.tick(t);
  assert(e.running() && !output);e.tick(1330);assert(!e.running());
  // Parser robustness under ASan/UBSan, including high-bit and embedded NUL inputs.
  std::mt19937 random(20261130);for(int n=0;n<100000;n++){std::string s;for(unsigned j=0,k=random()%300;j<k;j++)s+=char(random()%256);rc::parse(s.c_str(),bad);}
  std::cout<<"PASS: grammar, bounds, pulse timing, channels, loops, cancellation, power, random delays, millis wrap, 100000 parser fuzz cases\n";
}
