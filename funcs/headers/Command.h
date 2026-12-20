#ifndef COMMAND_H
#define COMMAND_H

enum class CommandType {
  kUp, kDown, kLeft, kRight, kWait,
  kAbility0, kAbility1, kAbility2, kAbility3,
  kLearn, kUpgrade, kItem, kSave, kLoad, kMenu, kUnknown, kQuit
};

struct Command {
  CommandType type = CommandType::kUnknown;
  int x = 0;
  int y = 0;
  int index = 0;
};

#endif
