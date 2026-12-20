#ifndef LEVEL_H
#define LEVEL_H

#include <memory>
#include <vector>
#include "Map.h"
#include "Move.h"

enum class GameState { kInProgress, kPlayerWon, kPlayerLost };

class Level {
 public:
  Level(int map_width, int map_height);
  bool AddPlayerRobot(int x, int y);
  bool AddEnemyRobot(int x, int y, int rank = 0);
  bool AddFactory(int x, int y, int spawn_interval);

  bool PlayerMove(Direction direction);
  const Map& GetMap() const;
  Map& GetMap();
  const Robot* GetPlayer() const;
  Robot* GetPlayer();
  GameState GetState() const;
  int GetMoveCount() const;

  void ChooseAbility(int index);
  bool UsePlayerAbility(int x, int y, int ability);
  bool GetNewAbility(Robot* robot);
  bool TryToUgradeAbility(Robot* robot, int index);
  bool TryToUseItem(Robot* robot, int index);

  void SetEnemyRank(int rank);
  void TransferPlayerTo(Level& next);
  void CheckGameState();

 private:
  friend class SaveSystem;
  IAbility* GetAbilityByKey(AbilityKey ability) const;
  static constexpr int kEnergyRegenPerTurn = 5;
  void EndMove();
  void EnemyMove();
  void CleanupDeadRobots();
  Map map_;
  Robot* player_;
  GameState state_;
  int moves_count_;
  int enemy_rank_ = 1;
};

#endif
