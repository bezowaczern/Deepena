#pragma once
#include "login_page.h"
#include "browser_md5.h"

struct BrowserSession { String id; uint32_t last; };
static BrowserSession sessions[4];
static bool challengeOpen;
static uint32_t challengeAt;
static void invalidateSessions() {
  for(auto &s:sessions) s.id="";
  challengeOpen=false;
}
static String cookie(const char *name) {
  String all=webserver.header("Cookie");
  int start=0;
  while(start<int(all.length())) {
    int stop=all.indexOf(';',start);
    if(stop<0) stop=all.length();
    String pair=all.substring(start,stop);
    pair.trim();
    if(pair.startsWith(name)) return pair.substring(strlen(name));
    start=stop+1;
  }
  return "";
}
bool webEnglish() { return cookie("dpLang=")!="pl"; }
static BrowserSession *currentSession() {
  String id=cookie("dpSession=");
  if(id.length()!=32) return nullptr;
  for(auto &s:sessions) {
    if(s.id!=id) continue;
    if(millis()-s.last>=1800000UL) {s.id="";return nullptr;}
    s.last=millis();
    return &s;
  }
  return nullptr;
}
static void sessionRoutes() {
  const char *headers[]={"Cookie"};
  webserver.collectHeaders(headers,1);
  webserver.on("/digest.js",HTTP_GET,[](){webserver.send_P(200,"application/javascript",digestScript);});
  webserver.on("/challenge",HTTP_GET,[](){
    challengeOpen=true;
    challengeAt=millis();
    webserver.sendHeader("Cache-Control","no-store");
    webserver.requestAuthentication(DIGEST_AUTH,"Deepena");
  });
  webserver.on("/session",HTTP_POST,[](){
    webserver.sendHeader("Cache-Control","no-store");
    bool fresh=challengeOpen && millis()-challengeAt<30000;
    challengeOpen=false;
    if(!fresh || !webserver.header("Authorization").startsWith("Digest ") ||
       !webserver.authenticate("deepena",passwordSaved()?webPassword.c_str():debugPin()))
      return webserver.send(403,"text/plain","");
    auto *slot=&sessions[0];
    uint32_t now=millis();
    for(auto &s:sessions) {
      if(!s.id.length()) {slot=&s;break;}
      if(now-s.last>now-slot->last) slot=&s;
    }
    char id[33];
    for(int i=0;i<4;i++) snprintf(id+i*8,9,"%08lx",(unsigned long)esp_random());
    slot->id=id;
    slot->last=now;
    webserver.sendHeader("Set-Cookie",String("dpSession=")+id+"; Path=/; HttpOnly; SameSite=Strict");
    webserver.send(200,"text/plain","OK");
  });
  webserver.on("/logout",HTTP_POST,[](){
    if(auto *s=currentSession()) s->id="";
    webserver.sendHeader("Set-Cookie","dpSession=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict");
    webserver.sendHeader("Location","/");
    webserver.send(303,"text/plain","");
  });
}
