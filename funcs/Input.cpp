#include "Input.h"
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#ifdef __unix__
#include <termios.h>
#include <unistd.h>
#endif

namespace {
struct Binding { const char* name; char key; CommandType command; };
const Binding defaults[] = {
  {"up",'w',CommandType::kUp}, {"down",'s',CommandType::kDown},
  {"left",'a',CommandType::kLeft}, {"right",'d',CommandType::kRight},
  {"wait",'x',CommandType::kWait},
  {"ability0",'0',CommandType::kAbility0}, {"ability1",'1',CommandType::kAbility1},
  {"ability2",'2',CommandType::kAbility2}, {"ability3",'3',CommandType::kAbility3},
  {"learn",'e',CommandType::kLearn}, {"upgrade",'u',CommandType::kUpgrade},
  {"item",'i',CommandType::kItem}, {"save",'k',CommandType::kSave},
  {"load",'l',CommandType::kLoad}, {"menu",'q',CommandType::kMenu}
};
}

bool Input::LoadConfig(const std::string& path) {
  std::ifstream in(path);
  std::map<char,CommandType> parsed;
  std::set<CommandType> seen;
  std::string line;
  bool valid = (bool)in;
  while (valid && std::getline(in,line)) {
    std::istringstream row(line);
    std::string name,key,extra;
    if (!(row >> name)) continue;
    if (!(row >> key) || key.size()!=1 || (row >> extra) ||
        key[0]<33 || key[0]>126) { valid=false; break; }
    bool found=false;
    for (auto b : defaults) {
      if (name==b.name) {
        found=true;
        if (!seen.insert(b.command).second || !parsed.emplace(key[0],b.command).second)
          valid=false;
        break;
      }
    }
    if (!found) valid=false;
  }
  if (seen.size()!=sizeof(defaults)/sizeof(defaults[0])) valid=false;
  if (valid) keys_=std::move(parsed);
  else {
    keys_.clear();
    for (auto b : defaults) keys_[b.key]=b.command;
  }
  return valid;
}

std::string Input::Describe() const {
  std::string text;
  for (auto b : defaults)
    for (auto [key,command] : keys_)
      if (command==b.command) text+=std::string(1,key)+"="+b.name+"  ";
  return text;
}

Command Input::ReadCommand() const {
  char key=0;
  bool read_key=false;
#ifdef __unix__
  if (isatty(STDIN_FILENO)) {
    termios old{}, current{};
    if (tcgetattr(STDIN_FILENO,&old)==0) {
      current=old;
      current.c_lflag &= ~(ICANON | ECHO);
      current.c_cc[VMIN]=1; current.c_cc[VTIME]=0;
      if (tcsetattr(STDIN_FILENO,TCSANOW,&current)==0) {
        std::cin.get(key);
        read_key=true;
        tcsetattr(STDIN_FILENO,TCSANOW,&old);
      }
    }
  }
#endif
  if (!read_key) {
    std::string line;
    if (!std::getline(std::cin,line)) return {CommandType::kQuit};
    if (line.size()!=1) return {};
    key=line[0];
  }
  if (!std::cin) return {CommandType::kQuit};
  auto pos=keys_.find(key);
  return pos==keys_.end() ? Command{} : Command{pos->second};
}

bool Input::ReadNumber(int& result) const {
  std::string line, extra;
  if (!std::getline(std::cin,line)) return false;
  std::istringstream in(line);
  return (bool)(in >> result) && !(in >> extra);
}

bool Input::ReadPair(int& x, int& y) const {
  std::string line,extra;
  if (!std::getline(std::cin,line)) return false;
  std::istringstream in(line);
  return (bool)(in >> x >> y) && !(in >> extra);
}
bool Input::IsEnd() const { return std::cin.eof(); }
