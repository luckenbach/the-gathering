// SPDX-License-Identifier: MIT
#include "compat/SoulDialHost.h"
#include "compat/SoulDialResume.h"

using namespace SoulDialProtocol;
#define CHECK(x) do{if(!(x))return __LINE__;}while(0)
uint8_t frames[4000][28];unsigned used=0;
extern "C" unsigned count(){return used;}
extern "C" unsigned byte(unsigned row,unsigned col){return frames[row][col];}
void record(Client& c){Packet p;while(c.pop(p)){if(used<4000)encode(p,frames[used++]);}}
extern "C" int run(){Host h;Client c;
// Synthetic state only; no device captures are included.
for(unsigned seats=2;seats<=4;++seats){CHECK(h.begin(c,42,seats,55,1000));h.snapshotAgain=false;unsigned completions=0;
for(unsigned n=0;n<300;++n){if(n%5==0)h.requestSnapshot(false);h.tick(c,1000+n*20);Packet p;while(c.pop(p)){if(p.type==5&&p.body[2]=='F')++completions;if(used<4000)encode(p,frames[used++]);}}
CHECK(completions>0);
for(unsigned i=1;i<seats;++i){c.owner[i]=100+i;h.peers[i-1].id=100+i;h.peers[i-1].seen=7100;}
CHECK(h.start(c,7100));h.snapshot=h.snapshotAgain=false;h.requestSnapshot();record(c);
c.extra[0][0].value=3;c.poison[0].value=2;c.life[0]=38;
for(unsigned n=0;n<250;++n){h.tick(c,7200+n*20);record(c);}CHECK(!h.snapshot);
h.requestSnapshot();for(unsigned n=0;n<10;++n){h.tick(c,14000+n*20);record(c);}c.life[0]=35;h.revision(c);h.requestSnapshot();
for(unsigned n=0;n<650;++n){h.tick(c,13200+n*20);record(c);}CHECK(!h.snapshot);
}
return 0;}
