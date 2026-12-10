// SPDX-License-Identifier: MIT
#include "compat/SoulDialLease.h"
#include "compat/SoulDialResume.h"
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
using namespace SoulDialProtocol;
extern "C" int run(){
 for(unsigned seats=2;seats<=4;++seats){ResumeTicket t;t.self=101;t.host=900;t.key=0x8428;t.stamp=7;t.seats=seats;t.seat=seats-1;t.mac[0]=2;t.channel=11;t.mixedRoom=t.managedRoom=true;
  uint8_t bytes[32];CHECK(encodeResume(t,bytes));ResumeTicket got;CHECK(decodeResume(bytes,32,got)&&got.seat==seats-1&&got.managedRoom);
  for(unsigned i=0;i<32;++i){bytes[i]^=1;CHECK(!decodeResume(bytes,32,got));bytes[i]^=1;}
  Client c;CHECK(c.resume(got.self,got.host,got.key,got.stamp,got.term,got.seat,100,got.seats));CHECK(c.recovering&&c.phase==Client::Joining&&!c.known[got.seat]);
  CHECK(Client::tableTurnCount(1,0,seats)==1);CHECK(Client::tableTurnCount(2,0,seats)==seats+1);
 }
 LeaseFrame f;f.kind=1;f.sender=101;f.coordinator=101;f.room=900;f.key=0x8428;f.stamp=7;f.generation=1;f.ready=true;
 uint8_t bytes[52];f.encode(bytes);LeaseFrame got;CHECK(LeaseFrame::decode(bytes,52,got));
 for(unsigned i=0;i<52;++i){bytes[i]^=1;CHECK(!LeaseFrame::decode(bytes,52,got));bytes[i]^=1;}return 0;
}
