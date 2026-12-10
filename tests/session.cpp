// SPDX-License-Identifier: MIT
#include "OpenLifeCounterMultiplayer.h"
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
using namespace OpenLifeCounter;
struct Frame {uint8_t b[52];unsigned n,from;};
Frame frames[512];unsigned head=0,tail=0,count=0;bool enabled[4]={true,true,true,true};
bool tx(const uint8_t* b,size_t n,void* tag){
  unsigned from=unsigned(reinterpret_cast<uintptr_t>(tag));
  if(count==512)return false;auto& f=frames[head];f.n=n;f.from=from;
  for(unsigned i=0;i<n;++i)f.b[i]=b[i];head=(head+1)%512;++count;return true;
}
Session a(101,tx,reinterpret_cast<void*>(0)),b(102,tx,reinterpret_cast<void*>(1)),c(103,tx,reinterpret_cast<void*>(2)),d(104,tx,reinterpret_cast<void*>(3));
Session* nodes[]={&a,&b,&c,&d};uint32_t now=100;
void pump(unsigned duration){for(unsigned i=0;i<duration;i+=20){now+=20;
 for(unsigned s=0;s<4;++s)if(enabled[s])nodes[s]->tick(now);
 unsigned budget=512;while(count&&budget--){Frame f=frames[tail];tail=(tail+1)%512;--count;
  for(unsigned s=0;s<4;++s)if(s!=f.from&&enabled[s])nodes[s]->receive(f.b,f.n,now,true);}
}}
extern "C" int run(){
 CHECK(!a.host(5,0x8428,40,true,77,now));CHECK(!a.host(4,0,40,true,77,now));
 a.labels("Alice","Deck A");b.labels("Bob","Deck B");
 CHECK(a.host(4,0x8428,40,true,77,now));
 auto announcement=a.coordinator.announce(a.state,now);
 CHECK(b.join(announcement,now)&&c.join(announcement,now)&&d.join(announcement,now));pump(2000);
 CHECK(b.claim(1,now)&&c.claim(2,now)&&d.claim(3,now));pump(6000);
 CHECK(b.state.selected==1&&c.state.selected==2&&d.state.selected==3);
 CHECK(a.coordinator.names[1][0]=='B'&&a.coordinator.decks[1][0]=='D');
 CHECK(a.start(now));pump(8000);
 CHECK(a.state.started&&b.state.started&&c.state.started&&d.state.started);
 CHECK(b.state.lifeReady[1]&&b.counter(1,Poison)->known);
 CHECK(b.adjust(Life,-3,now));pump(2000);CHECK(a.state.life[1]==37&&d.state.life[1]==37);
 CHECK(b.adjust(Energy,4,now));pump(2000);CHECK(a.counter(1,Energy)->value==4);
 CHECK(b.adjust(Experience,2,now));pump(2000);CHECK(a.counter(1,Experience)->value==2);
 CHECK(a.pass(now));pump(2000);CHECK(b.state.canPass());
 CHECK(b.pass(now));pump(2000);CHECK(c.state.canPass());
 CHECK(c.pass(now));pump(2000);CHECK(d.state.canPass());
 CHECK(d.pass(now));pump(2000);CHECK(a.state.canPass());
 CHECK(a.counter(1,Energy)->value==4&&a.counter(1,Experience)->value==2);
 CHECK(a.setTurnTracking(false,now));pump(2500);CHECK(!b.state.turnEnabled&&!c.state.turnEnabled);
 CHECK(b.setTurnTracking(true,now));pump(4000);CHECK(a.state.turnEnabled&&b.state.turnEnabled);
 CHECK(b.setPartner(true));pump(2000);CHECK(a.state.commanderCount[1]==2);
 Damage hit;hit.amount=2;hit.commander=true;hit.lifelink=true;
 CHECK(b.attack(2,hit,now));pump(6000);CHECK(b.damage.success);
 CHECK(a.state.life[2]==38&&a.state.life[1]==39);
 CHECK(a.counter(2,Commander,1)->value==2);
 // Unknown/corrupt envelopes do not enter a session.
 uint8_t bytes[28]{};CHECK(!b.receive(bytes,sizeof(bytes),now));
 SoulDialProtocol::ResumeTicket t;CHECK(b.ticket(t));t.mac[0]=2;
 uint8_t saved[32];CHECK(SoulDialProtocol::encodeResume(t,saved));
 auto oldLife=b.state.life[1];b.leave(now);pump(1000);
 CHECK(!b.active());CHECK(b.restore(t,now));pump(10000);
 CHECK(b.state.selected==1&&!b.state.recovering&&b.state.life[1]==oldLife);
 // Host disappears: a complete compatible backup elects a successor.
 pump(6000);CHECK(b.state.backupReady());enabled[0]=false;pump(10000);
 CHECK(b.isCoordinator()&&!c.isCoordinator()&&!d.isCoordinator());
 CHECK(b.state.life[1]==oldLife);CHECK(c.adjust(Life,-1,now));pump(4000);
 CHECK(b.state.life[2]==37&&d.state.life[2]==37);
 // Graceful release also promotes a complete backup, preserving virtual room.
 const uint32_t room=b.state.host;const int before=c.state.life[2];
 b.leave(now);enabled[1]=false;pump(10000);
 CHECK(c.isCoordinator()&&!d.isCoordinator()&&c.state.host==room);
 CHECK(c.state.life[2]==before);
 return 0;
}
