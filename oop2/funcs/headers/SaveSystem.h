#ifndef SAVE_SYSTEM_H
#define SAVE_SYSTEM_H

#include "Game.h"
#include <iosfwd>
#include <string>

class SaveSystem {
 public:
  static bool Save(const IGame& game, const std::string& path, std::string& message);
  static std::unique_ptr<IGame> Load(const std::string& path, std::string& message);

 private:
  static void WriteRobot(std::ostream&, const Robot&);
  static std::unique_ptr<Robot> ReadRobot(std::istream&);
  static void WriteAbility(std::ostream&, const IAbility&);
  static std::unique_ptr<IAbility> ReadAbility(std::istream&);
  static void WriteStatus(std::ostream&, const IStatus&);
  static std::unique_ptr<IStatus> ReadStatus(std::istream&);
  static void WriteItem(std::ostream&, const IItem&);
  static std::unique_ptr<IItem> ReadItem(std::istream&);
  static void WriteLevel(std::ostream&, const Level&);
  static std::unique_ptr<Level> ReadLevel(std::istream&);
};

#endif
