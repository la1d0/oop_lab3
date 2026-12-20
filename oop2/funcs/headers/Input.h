#ifndef INPUT_H
#define INPUT_H

#include "Command.h"
#include <map>
#include <string>

class Input {
 public:
  bool LoadConfig(const std::string& path);
  std::string Describe() const;
  Command ReadCommand() const;
  bool ReadNumber(int& result) const;
  bool ReadPair(int& x, int& y) const;
  bool IsEnd() const;

 private:
  std::map<char,CommandType> keys_;
};

#endif
