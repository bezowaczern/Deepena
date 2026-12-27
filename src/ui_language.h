#pragma once
namespace UI {
extern bool polish;
inline const char *tr(const char *en,const char *pl) {return polish?pl:en;}
inline const char *pty(bool us,unsigned n) {
  static const char *const eu[]={
    "Brak","Wiadomości","Aktualności","Informacje","Sport","Edukacja","Słuchowisko","Kultura",
    "Nauka","Rozmaitości","Pop","Rock","Lekka","Lekka klasyka","Klasyka","Inna muzyka",
    "Pogoda","Finanse","Dla dzieci","Społeczne","Religia","Telefony","Podróże","Rozrywka",
    "Jazz","Country","Krajowa","Dawne hity","Folk","Dokument","Test alarmu","Alarm"};
  static const char *const usa[]={
    "Brak","Wiadomości","Informacje","Sport","Rozmowy","Rock","Klasyka rocka","Przeboje",
    "Soft rock","Top 40","Country","Dawne hity","Łagodna","Nostalgia","Jazz","Klasyka",
    "R&B","Soft R&B","Obcojęzyczne","Muz. religijna","Religia","Osobowości","Publiczne","Studenckie",
    "Hiszp. słowo","Hiszp. muzyka","Hip-hop","--","--","Pogoda","Test","Alarm"};
  return n<32?(us?usa:eu)[n]:"--";
}
}
