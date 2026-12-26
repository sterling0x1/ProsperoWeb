// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <arpa/inet.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>
#include <chrono>
#include <string>
#include <algorithm>
#include "pages.hpp"
namespace pwremote {
using std::string;
using Clock=std::chrono::steady_clock;
class Server {
  int listener=-1, client=-1;
  string token, input, output;
  bool local=false;
  Clock::time_point deadline{}, expiry{}, retry{};
  void reset(){
    if(client>=0) close(client);
    client=-1; input.clear(); output.clear();
  }
  bool start(){
    int fd=socket(AF_INET,SOCK_STREAM,0);
    if(fd<0) return false;
    sockaddr_in a{};
#ifdef __FreeBSD__
    a.sin_len=sizeof(a);
#endif
    a.sin_family=AF_INET; a.sin_port=htons(8791);
    int yes=1;
    setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
    if(fcntl(fd,F_SETFL,O_NONBLOCK)<0 || bind(fd,(sockaddr*)&a,sizeof(a)) || listen(fd,8)){
      close(fd); return false;
    }
    listener=fd; return true;
  }
  void reply(bool ok,const string& body=""){
    output=string("HTTP/1.1 ")+(ok?"200 OK":"403 Forbidden")+
      "\r\nConnection: close\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nX-Frame-Options: DENY\r\nContent-Length: "+std::to_string(body.size())+"\r\n\r\n"+body;
  }
  template<class Callback> void route(Callback dispatch){
    auto n=input.find("\r\n\r\n");
    if(n==string::npos) return;
    string h=input.substr(0,n+2);
    for(auto& c:h) if(c>='A'&&c<='Z') c+='a'-'A';
    auto field=[&](string key){
      auto p=h.find("\r\n"+key+":");
      if(p==string::npos) return string{};
      p+=key.size()+3; while(p<h.size() && h[p]==' ') ++p;
      return h.substr(p,h.find("\r\n",p)-p);
    };
    bool tv=local && field("host")=="127.0.0.1:8791";
    if(h.starts_with("get / http/")) return reply(true,phone);
    if(tv && h.starts_with("get /pair http/")) return reply(true,pairpage);
    if(field("origin")!="http://"+field("host") || field("x-pw")!="1") return reply(false);
    string len=field("content-length");
    if(len.empty()||len.size()>4||len.find_first_not_of("0123456789")!=string::npos) return reply(false);
    size_t size=0; for(char c:len) size=size*10+c-'0';
    if(size>4096) return reply(false);
    if(input.size()<n+4+size) return;
    string body=input.substr(n+4,size);
    if(tv && h.starts_with("post /pair http/")){
      if(!body.empty() && (size!=32 || body.find_first_not_of("0123456789abcdef")!=string::npos)) return reply(false);
      token=body;expiry=Clock::now()+std::chrono::minutes(30);return reply(true);
    }
    if(!h.starts_with("post /control http/") || token.empty() || Clock::now()>expiry ||
       field("x-key")!=token || body.find('\0')!=string::npos) return reply(false);
    expiry=Clock::now()+std::chrono::minutes(30);
    reply(true,dispatch(body)?"ok":"busy");
  }
public:
  ~Server(){reset();if(listener>=0)close(listener);}
  template<class Callback> void tick(Callback dispatch){
    auto now=Clock::now();
    if(listener<0){
      if(now<retry) return;
      retry=now+std::chrono::seconds(5);
      if(!start())return;
    }
    if(client>=0 && now>deadline) reset();
    if(client<0){
      sockaddr_in peer{};socklen_t size=sizeof(peer);
      client=accept(listener,(sockaddr*)&peer,&size);
      if(client<0)return;
      if(fcntl(client,F_SETFL,O_NONBLOCK)<0)return reset();
      local=ntohl(peer.sin_addr.s_addr)==INADDR_LOOPBACK;
      deadline=now+std::chrono::seconds(2);
    }
    if(output.empty()){
      char buf[8192];auto r=recv(client,buf,sizeof(buf),0);
      if(r<0)return;
      if(!r || input.size()+r>12288)return reset();
      input.append(buf,r);route(dispatch);
    }
    if(!output.empty()){
      auto sent=send(client,output.data(),output.size(),MSG_NOSIGNAL);
      if(sent>0)output.erase(0,sent);
      if(output.empty())reset();
    }
  }
};
}
