// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include "OpenLifeCounterMultiplayer.h"

namespace OpenLifeCounter {
// Arduino-ESP32 3.x adapter, one instance per radio. Does not connect to an AP.
// The callback only copies bounded frames. All parsing/state runs in poll().
class EspNowRadio {
public:
  struct Lobby {bool used=false;Packet announcement{};uint8_t mac[6]{};uint8_t channel=1;uint32_t seen=0;};
  Lobby lobbies[8]{};uint32_t drops=0;
  bool begin(uint8_t channel=1){
    if(instance_||channel<1||channel>11||WiFi.status()==WL_CONNECTED)return false;
    if(!WiFi.mode(WIFI_STA))return false;
    WiFi.setAutoReconnect(false);WiFi.disconnect(false,false);
    if(esp_wifi_set_ps(WIFI_PS_NONE)!=ESP_OK||esp_wifi_set_channel(channel,WIFI_SECOND_CHAN_NONE)!=ESP_OK)return false;
    if(esp_now_init()!=ESP_OK)return false;
    instance_=this;channel_=channel;esp_now_peer_info_t p{};
    memset(p.peer_addr,255,6);p.ifidx=WIFI_IF_STA;p.channel=0;p.encrypt=false;
    if(esp_now_add_peer(&p)!=ESP_OK||esp_now_register_recv_cb(onReceive)!=ESP_OK){end();return false;}
    return true;
  }
  void end(){if(instance_==this){esp_now_unregister_recv_cb();esp_now_deinit();instance_=nullptr;}}
  uint32_t deviceId()const{uint8_t mac[6];if(esp_wifi_get_mac(WIFI_IF_STA,mac)!=ESP_OK)return 0;
    uint32_t id=0x44470000u^(uint32_t(mac[2])<<24)^(uint32_t(mac[3])<<16)^(uint32_t(mac[4])<<8)^mac[5];return id?id:1;}
  static bool send(const uint8_t* b,size_t n,void* context){auto* self=static_cast<EspNowRadio*>(context);
    if(!self||instance_!=self)return false;const uint8_t all[6]={255,255,255,255,255,255};return esp_now_send(all,b,n)==ESP_OK;}
  bool join(Session& s,unsigned index,uint32_t now){
    if(index>=8||!lobbies[index].used||uint32_t(now-lobbies[index].seen)>=15000)return false;
    auto& l=lobbies[index];if(!setChannel(l.channel))return false;
    if(!s.join(l.announcement,now))return false;memcpy(hostMac_,l.mac,6);clearBindings();return true;
  }
  bool restore(Session& s,const SoulDialProtocol::ResumeTicket& t,uint32_t now){
    if(!SoulDialProtocol::validResume(t)||!setChannel(t.channel)||!s.restore(t,now))return false;
    memcpy(hostMac_,t.mac,6);clearBindings();return true;
  }
  bool ticket(const Session& s,SoulDialProtocol::ResumeTicket& t)const{
    if(!s.ticket(t))return false;t.channel=channel_;memcpy(t.mac,hostMac_,6);return SoulDialProtocol::validResume(t);}
  // Discover channels 1..11 only while idle. After joining/hosting stay fixed.
  void poll(Session& s,uint32_t now){
    Frame f;while(pop(f)){
      if(f.length==28){Packet p;if(SoulDialProtocol::decode(f.bytes,f.length,p)!=SoulDialProtocol::Result::Ok)continue;
        if(!s.active()&&p.type==2){observeLobby(p,f,now);continue;}
        if(!checkBinding(p.senderId,f.mac))continue;
        if(!s.isCoordinator()&&p.senderId==s.state.host&&memcmp(f.mac,hostMac_,6))continue;
        const bool accepted=s.receive(f.bytes,f.length,now,!memcmp(f.mac,hostMac_,6));
        if(accepted&&(s.state.isPeer(p.senderId)||(s.isCoordinator()&&s.coordinator.admitted(p.senderId))))bind(p.senderId,f.mac);
      }else{
        SoulDialProtocol::LeaseFrame lease;
        if(!SoulDialProtocol::LeaseFrame::decode(f.bytes,f.length,lease)||!checkBinding(lease.sender,f.mac))continue;
        if(s.receive(f.bytes,f.length,now,!memcmp(f.mac,hostMac_,6))&&lease.kind==1&&s.lease.coordinator==lease.sender)
          memcpy(hostMac_,f.mac,6);
      }
    }
    for(auto& l:lobbies)if(l.used&&uint32_t(now-l.seen)>=15000)l.used=false;
    if(!s.active()&&uint32_t(now-hopAt_)>=450){setChannel(channel_>=11?1:channel_+1);hopAt_=now;}
    s.tick(now);
  }
  // Host must be on channel 1 before creating a room.
  bool host(Session& s,unsigned seats,uint16_t code,int life,bool turns,uint32_t now){
    if(s.active()||!setChannel(1))return false;clearBindings();memset(hostMac_,0,6);
    return s.host(seats,code,life,turns,esp_random(),now);
  }
  bool codeSeen(uint16_t code,uint32_t now)const{for(const auto& l:lobbies)if(l.used&&l.announcement.sessionKey==code&&uint32_t(now-l.seen)<15000)return true;return false;}
private:
  struct Frame{uint8_t bytes[52],mac[6],length=0,channel=1;};
  struct Binding{uint32_t id=0;uint8_t mac[6]{};};Binding bindings_[4]{};
  Frame frames_[24]{};unsigned head_=0,tail_=0,count_=0;uint8_t hostMac_[6]{},channel_=1;uint32_t hopAt_=0;
  portMUX_TYPE mux_=portMUX_INITIALIZER_UNLOCKED;
  static EspNowRadio* instance_;
  static void onReceive(const esp_now_recv_info_t* info,const uint8_t* b,int n){
    auto* self=instance_;if(!self||!info||!info->src_addr||!b||(n!=28&&n!=52))return;
    portENTER_CRITICAL(&self->mux_);
    if(self->count_==24){++self->drops;portEXIT_CRITICAL(&self->mux_);return;}
    auto& f=self->frames_[self->head_];memcpy(f.bytes,b,n);memcpy(f.mac,info->src_addr,6);f.length=n;f.channel=info->rx_ctrl?info->rx_ctrl->channel:1;
    self->head_=(self->head_+1)%24;++self->count_;portEXIT_CRITICAL(&self->mux_);
  }
  bool pop(Frame& f){portENTER_CRITICAL(&mux_);if(!count_){portEXIT_CRITICAL(&mux_);return false;}
    f=frames_[tail_];tail_=(tail_+1)%24;--count_;portEXIT_CRITICAL(&mux_);return true;}
  bool setChannel(uint8_t ch){if(esp_wifi_set_channel(ch,WIFI_SECOND_CHAN_NONE)!=ESP_OK)return false;channel_=ch;return true;}
  void clearBindings(){for(auto& b:bindings_)b=Binding{};}
  bool checkBinding(uint32_t id,const uint8_t* mac)const{for(const auto& b:bindings_)if(b.id==id)return !memcmp(b.mac,mac,6);return true;}
  void bind(uint32_t id,const uint8_t* mac){for(auto& b:bindings_)if(b.id==id)return;for(auto& b:bindings_)if(!b.id){b.id=id;memcpy(b.mac,mac,6);return;}}
  void observeLobby(const Packet& p,const Frame& f,uint32_t now){
    if(!SoulDialProtocol::Client::validSeats(p.body[0])||f.channel<1||f.channel>11)return;
    unsigned slot=8;for(unsigned i=0;i<8;++i)if(lobbies[i].used&&lobbies[i].announcement.senderId==p.senderId&&lobbies[i].announcement.sessionKey==p.sessionKey){slot=i;break;}
    if(slot==8)for(unsigned i=0;i<8;++i)if(!lobbies[i].used||uint32_t(now-lobbies[i].seen)>=15000){slot=i;break;}
    if(slot==8)return;auto& l=lobbies[slot];l.used=true;l.announcement=p;l.channel=f.channel;l.seen=now;memcpy(l.mac,f.mac,6);
  }
};
}
