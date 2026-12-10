// SPDX-License-Identifier: MIT
#pragma once
#include "SoulDialHost.h"
namespace SoulDialProtocol {
// One bounded directed action. Target fields are confirmed before lifelink.
// Retrying an absolute value/revision never adds the damage a second time.
struct Directed {
 struct Input {int amount=0;bool poison=false,commander=true,lifelink=false;int amount2=0;bool poison2=false,commander2=true,lifelink2=false,partnerMode=false;};
 struct Field {uint8_t seat=0,type=254,ref=255;int delta=0,desired=0;uint16_t revision=0;};
 Field fields[5]{};Input options;unsigned source=0,target=0,total=0,step=0,attempts=0;
 uint32_t targetOwner=0,began=0,sentAt=0,probeAt=0;uint8_t probes=0;bool active=false,prepared=false,waiting=false,confirmed=false,uncertain=false,success=false;
 const char* status="";
 static Client::Counter* counter(Client& c,Host* h,unsigned seat,unsigned type,unsigned ref){return h?h->counter(c,seat,type,ref):c.counterFor(seat,type,ref);}
 static int value(Client& c,Host* h,const Field& f){return f.type==254?c.life[f.seat]:counter(c,h,f.seat,f.type,f.ref)->value;}
 static int desired(const Field& f,int old){const int v=old+f.delta;if(f.type==0)return v>10?(old>10?old:10):v;if(f.type==10)return v>21?(old>21?old:21):v;return v;}
 void fail(const char* text,bool partial=false){active=false;status=text;uncertain=partial;waiting=false;}
 bool begin(Client& c,Host* h,unsigned seat,const Input& input,uint32_t now){
  if(active)return false;if(uncertain){status="Unconfirmed damage. Check totals.";return false;}
  *this=Directed{};
  if(c.phase!=Client::Joined||!c.started||c.recovering||c.selected<0||c.owner[c.selected]!=c.id||seat>=c.seats||seat==unsigned(c.selected)||!c.owner[seat]||input.amount<0||input.amount>999||input.amount2<0||input.amount2>999||(!input.amount&&(!input.partnerMode||!input.amount2))){status="Damage unavailable. Check link.";return false;}
  source=c.selected;target=seat;targetOwner=c.owner[seat];options=input;began=now;active=true;status="Preparing damage...";tick(c,h,now);return active||success;
 }
 bool ready(Client& c,Host* h,uint32_t now){
  if(!c.lifeReady[source]||!c.lifeReady[target])return false;
  const unsigned types[3]={0,10,10};bool all=true;
  for(unsigned n=0;n<3;++n){if((n==0&&!(options.poison||(options.partnerMode&&options.poison2)))||(n==1&&!options.commander)||(n==2&&(!options.partnerMode||!options.commander2)))continue;
   const unsigned ref=n?source+(n==2?6:0):255;const auto* found=counter(c,h,target,types[n],ref);if(found&&found->known)continue;all=false;
   if(!h&&probes<3&&c.count<6&&(!probes||uint32_t(now-probeAt)>=3000)){
    Packet p=c.base(11,16);p.body[0]=c.seats;p.body[1]=c.activePlayer;p.body[2]=ref;p.body[3]=types[n];p.body[4]=target;c.queue(p);c.requestState();
   }
  }
  if(!all&&(!probes||uint32_t(now-probeAt)>=3000)){++probes;probeAt=now;}
  return all;
 }
 void prepare(){
  total=0;int normal=0,poison=0,gain=0;unsigned cmd[2]={};
  for(unsigned i=0;i<(options.partnerMode?2u:1u);++i){int amount=i?options.amount2:options.amount;bool infect=i?options.poison2:options.poison,commander=i?options.commander2:options.commander,link=i?options.lifelink2:options.lifelink;
   if(infect)poison+=amount;else normal+=amount;if(commander)cmd[i]=amount;if(link)gain+=amount;
  }
  Field f{};f.seat=target;if(normal){f.type=254;f.delta=-normal;fields[total++]=f;}if(poison){f.type=0;f.delta=poison;fields[total++]=f;}
  for(unsigned i=0;i<2;++i)if(cmd[i]){f.type=10;f.ref=source+6*i;f.delta=cmd[i];fields[total++]=f;}
  if(gain){f=Field{};f.seat=source;f.delta=gain;fields[total++]=f;}
  prepared=true;
 }
 void observe(const Client& c,const Packet& p){
  if(!active||!waiting||p.senderId!=c.host||p.sessionKey!=c.key)return;
  for(unsigned i=0;i<3;++i)if(p.context[i]!=c.context[i])return;
  if(p.type!=17&&p.type!=18&&p.type!=20)return;const auto& f=fields[step];const unsigned kind=p.flags&7;
  if(p.body[0]!=f.seat||(f.type==254?(kind!=1||p.body[1]||p.body[2]):(kind!=2||(p.flags&8)||p.body[1]!=f.type||p.body[2]!=f.ref)))return;
  if(int16_t(le16(p.body+3)-f.revision)>=0&&int16_t(le16(p.body+5))==f.desired)confirmed=true;
 }
 bool send(Client& c,Field& f,bool retry){
  if(c.count>4)return false;
  Packet p=c.base(16,f.type==254?1:2);p.body[0]=f.seat;p.body[1]=f.type==254?0:f.type;p.body[2]=f.type==254?0:f.ref;
  if(!retry){f.revision=c.nextRevision();sentAt=0;}
  put16(p.body+3,f.revision);put16(p.body+5,uint16_t(f.desired));put16(p.body+7,uint16_t(value(c,nullptr,f)));
  c.queue(p);p.type=17;c.queue(p);c.queue(p);c.queue(p);return true;
 }
 void tick(Client& c,Host* h,uint32_t now){
  if(!active)return;
  if(c.owner[target]!=targetOwner){fail("Target changed. Check totals.",step>0||waiting);return;}
  if(c.phase!=Client::Joined||c.recovering||c.selected!=int(source)){if(uint32_t(now-began)>=12000)fail("Link lost. Check totals.",step>0||waiting);return;}
  if(!prepared){if(!ready(c,h,now)){status="Loading target counters...";if(uint32_t(now-began)>=10000)fail("Counters unavailable. Retry.");return;}prepare();for(unsigned i=0;i<total;++i){const int next=desired(fields[i],value(c,h,fields[i]));if(next<-999||next>999){fail("Damage exceeds counter limits.");return;}}}
  if(h){
   unsigned writes=0;for(unsigned i=0;i<total;++i){auto& f=fields[i];f.desired=desired(f,value(c,h,f));if(f.desired<-999||f.desired>999){fail("Damage exceeds counter limits.");return;}writes+=f.desired!=value(c,h,f);}
   if(c.count+writes>8){fail("Radio busy. Retry damage.");return;}
   for(unsigned i=0;i<total;++i){const auto& f=fields[i];const int delta=f.desired-value(c,h,f);if(delta)h->edit(c,f.seat,f.type,f.ref,delta,false);}
   active=false;success=true;status="Damage confirmed";return;
  }
  if(waiting){
   if(confirmed){waiting=confirmed=false;++step;attempts=0;}
   else {if(uint32_t(now-sentAt)>=1500){if(attempts>=3){fail("Not confirmed. Check totals.",true);return;}if(send(c,fields[step],true)){++attempts;sentAt=now;}}return;}
  }
  while(step<total){auto& f=fields[step];const int old=value(c,nullptr,f);f.desired=desired(f,old);
   if(f.desired<-999||f.desired>999){fail("Damage exceeds counter limits.",step>0);return;}
   if(f.desired==old){++step;continue;}
   if(send(c,f,false)){waiting=true;confirmed=false;attempts=1;sentAt=now;status="Sending damage...";}return;
  }
  active=false;success=true;status="Damage confirmed";
 }
};
}
