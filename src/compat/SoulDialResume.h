// SPDX-License-Identifier: MIT
#pragma once
#include "SoulDialProtocol.h"
namespace SoulDialProtocol {
struct ResumeTicket {uint32_t self=0,host=0;uint16_t key=0,stamp=0;uint8_t term[3]{},seat=0,channel=1,mac[6]{},seats=2;bool mixedRoom=false,managedRoom=false;};
constexpr unsigned ResumeSize=32;
inline uint16_t resumeChecksum(const uint8_t* b){uint16_t a=0,c=0;for(unsigned i=0;i<30;++i){a=(a+b[i])%255;c=(c+a)%255;}return uint16_t(c<<8)|a;}
inline bool validResume(const ResumeTicket& t){bool mac=false;for(unsigned i=0;i<6;++i)mac|=t.mac[i]!=0;return (!t.managedRoom||t.mixedRoom)&&t.self&&t.host&&t.self!=t.host&&t.seats>=2&&t.seats<=4&&t.seat<t.seats&&t.channel>=1&&t.channel<=11&&mac&&!(t.mac[0]&1);}
inline bool encodeResume(const ResumeTicket& t,uint8_t* b){
 if(!b||!validResume(t))return false;for(unsigned i=0;i<ResumeSize;++i)b[i]=0;
 b[0]='S';b[1]='D';b[2]='R';b[3]=1;b[4]=t.seats;b[5]=t.seat;b[6]=t.channel;
 put32(b+8,t.self);put32(b+12,t.host);put16(b+16,t.key);put16(b+18,t.stamp);
 for(unsigned i=0;i<3;++i)b[20+i]=t.term[i];b[23]=(t.mixedRoom?1:0)|(t.managedRoom?2:0);for(unsigned i=0;i<6;++i)b[24+i]=t.mac[i];put16(b+30,resumeChecksum(b));return true;
}
inline bool decodeResume(const uint8_t* b,unsigned n,ResumeTicket& t){
 if(!b||n!=ResumeSize||b[0]!='S'||b[1]!='D'||b[2]!='R'||b[3]!=1||b[4]<2||b[4]>4||b[7]||b[23]>3||le16(b+30)!=resumeChecksum(b))return false;
 ResumeTicket v{};v.mixedRoom=b[23]&1;v.managedRoom=b[23]&2;v.seats=b[4];v.seat=b[5];v.channel=b[6];v.self=le32(b+8);v.host=le32(b+12);v.key=le16(b+16);v.stamp=le16(b+18);
 for(unsigned i=0;i<3;++i)v.term[i]=b[20+i];for(unsigned i=0;i<6;++i)v.mac[i]=b[24+i];if(!validResume(v))return false;t=v;return true;
}
}
