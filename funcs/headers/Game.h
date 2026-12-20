#ifndef GAME_H
#define GAME_H

#include "LevelGenerator.h"
#include "Command.h"
#include <utility>

class IGame {
 public:
  virtual ~IGame() = default;
  virtual GameMode GetMode() const = 0;
  virtual LevelNumber GetLevelNumber() const = 0;
  virtual LevelNumber GetLevelCount() const = 0;
  virtual const Level& GetLevel() const = 0;
  virtual GameState GetState() const = 0;
  virtual bool Execute(const Command& command) = 0;
  virtual void Start(int ability) = 0;
  virtual bool Restore(LevelNumber number, std::unique_ptr<Level> level) = 0;
};

template <typename LevelGenerator>
class Game : public IGame {
 public:
  explicit Game(LevelGenerator generator = LevelGenerator{})
      : generator_(std::move(generator)) {}

  void Start(int ability) override {
    level_ = generator_.Generate(1);
    level_->ChooseAbility(ability);
    number_ = 1;
    state_ = GameState::kInProgress;
  }

  bool Execute(const Command& command) override {
    if (!level_ || state_ != GameState::kInProgress) return false;
    bool ok = false;
    switch (command.type) {
      case CommandType::kUp: ok = level_->PlayerMove(Direction::kUp); break;
      case CommandType::kDown: ok = level_->PlayerMove(Direction::kDown); break;
      case CommandType::kLeft: ok = level_->PlayerMove(Direction::kLeft); break;
      case CommandType::kRight: ok = level_->PlayerMove(Direction::kRight); break;
      case CommandType::kWait: ok = level_->PlayerMove(Direction::kNothing); break;
      case CommandType::kAbility0: case CommandType::kAbility1:
      case CommandType::kAbility2: case CommandType::kAbility3:
        ok = level_->UsePlayerAbility(command.x, command.y,
             static_cast<int>(command.type) - static_cast<int>(CommandType::kAbility0));
        break;
      case CommandType::kLearn: ok = level_->GetNewAbility(nullptr); break;
      case CommandType::kUpgrade: ok = level_->TryToUgradeAbility(nullptr, command.index); break;
      case CommandType::kItem: ok = level_->TryToUseItem(nullptr, command.index); break;
      default: return false;
    }
    CheckLevel();
    return ok;
  }

  GameMode GetMode() const override { return generator_.Mode(); }
  LevelNumber GetLevelNumber() const override { return number_; }
  LevelNumber GetLevelCount() const override { return generator_.Count(); }
  const Level& GetLevel() const override { return *level_; }
  GameState GetState() const override { return state_; }

  bool Restore(LevelNumber number, std::unique_ptr<Level> level) override {
    if (!level || number == 0 || (GetLevelCount() && number > GetLevelCount()) ||
        level->GetState() != GameState::kInProgress) return false;
    level_ = std::move(level);
    number_ = number;
    state_ = GameState::kInProgress;
    return true;
  }

 private:
  void CheckLevel() {
    if (level_->GetState() == GameState::kPlayerLost) {
      state_ = GameState::kPlayerLost;
    } else if (level_->GetState() == GameState::kPlayerWon) {
      if (GetLevelCount() != 0 && number_ == GetLevelCount()) {
        state_ = GameState::kPlayerWon;
      } else {
        auto next = generator_.Generate(number_ + 1);
        level_->TransferPlayerTo(*next);
        level_ = std::move(next);
        ++number_;
      }
    }
  }

  LevelGenerator generator_;
  std::unique_ptr<Level> level_;
  LevelNumber number_ = 1;
  GameState state_ = GameState::kInProgress;
};

constexpr LevelNumber kRandomLevelCount = 5;
using FixedGame = Game<FixedLevels>;
using RandomGame = Game<RandomLevels<kRandomLevelCount>>;
using EndlessGame = Game<EndlessLevels>;

#endif
