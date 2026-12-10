// SPDX-License-Identifier: MIT
#pragma once
#include "SoulDialClient.h"

// Didget-only control frames. Native Soul Dial frames and their room identity
// remain unchanged. No physical player's identity is borrowed for coordination.
namespace SoulDialProtocol {
struct LeaseFrame {
 static constexpr unsigned Size=52;
 uint8_t kind=0;bool ready=false;uint16_t key=0,stamp=0;uint8_t term[3]{},uuid[16]{};
 uint32_t room=0,sender=0,coordinator=0,generation=0;
 static uint16_t checksum(const uint8_t* b){unsigned a=0,c=0;for(unsigned i=0;i<50;++i){a=(a+b[i])%255;c=(c+a)%255;}return (c<<8)|a;}
 void encode(uint8_t* b)const{
  for(unsigned i=0;i<Size;++i)b[i]=0;b[0]='D';b[1]='G';b[2]='M';b[3]='H';b[4]=1;b[5]=kind;put16(b+6,key);put32(b+8,room);put16(b+12,stamp);
  for(unsigned i=0;i<3;++i)b[14+i]=term[i];b[17]=ready?1:0;put32(b+18,sender);put32(b+22,coordinator);put32(b+26,generation);for(unsigned i=0;i<16;++i)b[34+i]=uuid[i];put16(b+50,checksum(b));
 }
 static bool decode(const uint8_t* b,unsigned n,LeaseFrame& out){
  if(!b||n!=Size||b[0]!='D'||b[1]!='G'||b[2]!='M'||b[3]!='H'||b[4]!=1||b[5]>2||b[17]>1||le32(b+30)||le16(b+50)!=checksum(b))return false;
  LeaseFrame f;f.kind=b[5];f.key=le16(b+6);f.room=le32(b+8);f.stamp=le16(b+12);f.ready=b[17];f.sender=le32(b+18);f.coordinator=le32(b+22);f.generation=le32(b+26);for(unsigned i=0;i<3;++i)f.term[i]=b[14+i];for(unsigned i=0;i<16;++i)f.uuid[i]=b[34+i];
  if(!f.sender||!f.room||!f.key||!f.stamp||!f.coordinator||!f.generation)return false;out=f;return true;
 }
};
struct Lease {
 struct Peer{uint32_t id=0,seen=0;bool ready=false;};Peer peers[4]{};
 bool managed=false,released=false;uint32_t coordinator=0,generation=0,lastLease=0,lastSend=0;
 static constexpr uint32_t Timeout=4000,PeerTimeout=3500;
 void start(Client& c,uint32_t now){*this=Lease{};managed=c.managedRoom=true;coordinator=c.id;generation=1;lastLease=now;released=false;}
 bool same(const Client& c,const LeaseFrame& f)const{return f.room==c.host&&f.key==c.key&&f.stamp==c.stamp&&f.term[0]==c.context[0]&&f.term[1]==c.context[1]&&f.term[2]==c.context[2];}
 uint32_t candidate(const Client& c,uint32_t now,bool localReady)const{
  uint32_t pick=localReady?c.id:0;for(const auto& p:peers)if(p.id&&p.id!=coordinator&&c.isPeer(p.id)&&p.ready&&uint32_t(now-p.seen)<PeerTimeout&&(!pick||p.id<pick))pick=p.id;return pick;
 }
 bool observe(Client& c,const LeaseFrame& f,uint32_t now,bool trustedCoordinator,bool restoring){
  if(!same(c,f)||f.sender==c.id)return false;
  if(!managed&&(f.kind!=1||f.sender!=f.coordinator||!trustedCoordinator))return false;
  const bool restore=restoring&&c.managedRoom&&f.kind==1&&f.sender==f.coordinator;
  if(!restore&&!c.isPeer(f.sender))return false;
  if(c.uuidKnown){for(unsigned i=0;i<16;++i)if(c.roomUuid[i]!=f.uuid[i])return false;}
  else {for(unsigned i=0;i<16;++i)c.roomUuid[i]=f.uuid[i];c.uuidKnown=true;c.uuidParts=15;}
  Peer* slot=nullptr;for(auto& p:peers)if(p.id==f.sender){slot=&p;break;}if(!slot)for(auto& p:peers)if(!p.id||!c.isPeer(p.id)){slot=&p;break;}
  if(!slot)return false;managed=c.managedRoom=true;slot->id=f.sender;slot->seen=now;slot->ready=f.ready;
  if(f.kind==0)return true;
  if(f.sender!=f.coordinator)return false;
  if(f.kind==2){if(f.coordinator==coordinator&&f.generation==generation){released=true;slot->ready=false;}return true;}
  // Higher generations win; equal generations have a deterministic tie break.
  // A recovering saved device has no generation yet, but must match its room.
  if(f.generation<generation||(f.generation==generation&&coordinator&&f.coordinator>coordinator))return false;
  coordinator=f.coordinator;generation=f.generation;lastLease=now;released=false;return true;
 }
 bool elect(Client& c,uint32_t now,bool ready){
  if(!managed||!c.started||(c.recovering&&!c.continuityReady)||c.phase!=Client::Joined||!ready||coordinator==c.id)return false;
  if(!released&&uint32_t(now-lastLease)<Timeout)return false;
  if(candidate(c,now,ready)!=c.id)return false;
  coordinator=c.id;if(!++generation)generation=1;lastLease=now;released=false;return true;
 }
 LeaseFrame frame(const Client& c,bool ready,uint8_t kind)const{LeaseFrame f;f.kind=kind;f.ready=ready;f.key=c.key;f.stamp=c.stamp;f.room=c.host;f.sender=c.id;f.coordinator=coordinator;f.generation=generation;for(unsigned i=0;i<3;++i)f.term[i]=c.context[i];for(unsigned i=0;i<16;++i)f.uuid[i]=c.roomUuid[i];return f;}
};
}
