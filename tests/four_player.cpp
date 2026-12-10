// SPDX-License-Identifier: MIT
#include "compat/SoulDialHost.h"
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
using namespace SoulDialProtocol;
extern "C" int run(){
 for(unsigned seats=2;seats<=4;++seats){Host host;Client c;CHECK(host.begin(c,101,seats,77,100,0x8428,40,true));
  for(unsigned i=1;i<seats;++i){c.owner[i]=101+i;host.peers[i-1].id=101+i;host.peers[i-1].seen=100;}
  CHECK(host.start(c,100));Packet out;while(c.pop(out)){}
  for(unsigned target=0;target<seats;++target){CHECK(host.edit(c,target,254,255,-2));while(c.pop(out)){}CHECK(c.life[target]==38);}
  for(unsigned i=0;i<seats;++i){CHECK(host.counter(c,i,0,255));CHECK(!host.counter(c,seats,0,255));
    for(unsigned source=0;source<seats;++source){CHECK(host.counter(c,i,10,source));CHECK(host.counter(c,i,10,source+6));}}
  CHECK(!host.edit(c,seats,254,255,1));
 }
 Packet p{};p.type=17;p.flags=1;p.sessionKey=0x8428;p.senderId=101;p.sequence=7;
 p.body[0]=1;put16(p.body+3,8);put16(p.body+5,uint16_t(-12));uint8_t bytes[28];encode(p,bytes);
 CHECK(bytes[0]=='S'&&bytes[1]=='D'&&bytes[2]==5&&bytes[5]==0x28&&bytes[6]==0x84);
 Packet decoded{};CHECK(decode(bytes,28,decoded)==Result::Ok&&int16_t(le16(decoded.body+5))==-12);
 for(unsigned i=0;i<28;++i){bytes[i]^=1;CHECK(decode(bytes,28,decoded)!=Result::Ok);bytes[i]^=1;}
 CHECK(decode(bytes,27,decoded)==Result::Length);return 0;
}
