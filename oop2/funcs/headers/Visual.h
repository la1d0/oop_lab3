#ifndef VISUAL_H
#define VISUAL_H

#include <string>
class IGame;

class Visual {
 public:
  static void Render(const IGame& game);
  static void Menu();
  static void Message(const std::string& text);
  static void Prompt(const std::string& text);
};

#endif
