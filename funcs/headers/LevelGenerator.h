#ifndef LEVEL_GENERATOR_H
#define LEVEL_GENERATOR_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "Level.h"

using LevelNumber = std::uint64_t;
enum class GameMode { kFixed, kRandom, kEndless };

class FixedLevels {
 public:
  explicit FixedLevels(const std::string& path = "levels.txt");
  LevelNumber Count() const { return levels_.size(); }
  GameMode Mode() const { return GameMode::kFixed; }
  std::unique_ptr<Level> Generate(LevelNumber number) const;
 private:
  std::vector<std::vector<std::string>> levels_;
};

std::unique_ptr<Level> GenerateRandomLevel(LevelNumber number);

template <LevelNumber N>
class RandomLevels {
 public:
  static_assert(N > 0, "Level count must be positive");
  LevelNumber Count() const { return N; }
  GameMode Mode() const { return GameMode::kRandom; }
  std::unique_ptr<Level> Generate(LevelNumber number) const {
    return GenerateRandomLevel(number);
  }
};

class EndlessLevels {
 public:
  LevelNumber Count() const { return 0; } // 0 = no limit
  GameMode Mode() const { return GameMode::kEndless; }
  std::unique_ptr<Level> Generate(LevelNumber number) const {
    return GenerateRandomLevel(number);
  }
};

#endif
