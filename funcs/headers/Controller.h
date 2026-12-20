#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "Input.h"
#include "Game.h"

class Controller {
 public:
  void Run();
 private:
  bool Play(std::unique_ptr<IGame>& game);
  Input input_;
};

#endif
