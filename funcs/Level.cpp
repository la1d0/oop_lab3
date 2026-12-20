#include "Level.h"

#include <algorithm>
#include <cmath>

#include "Cell.h"
#include "Move.h"
#include "Robot.h"
#include "RobotFactory.h"

#include "Abilities.h"

Level::Level(int map_width, int map_height)
        : map_(map_width, map_height, false),
          player_(nullptr),
          state_(GameState::kInProgress),
          moves_count_(1) {}
bool Level::AddPlayerRobot(int x, int y){
  if (player_ || !map_.IsCellWalkable(x, y)) return false;

  player_ = new Robot(100, 100, 15, 2, Team::kPlayer, x, y);

  map_.UpdateVisibility(x, y, player_->GetVisionRadius());
  map_.AddRobot(player_);

  return true;
}

IAbility* Level::GetAbilityByKey(AbilityKey ability) const {
  IAbility* new_ability = nullptr;

  switch (ability) {
    case AbilityKey::kAreaStrikeAbility: 
      new_ability = new AreaStrikeAbility(); 
      break;
    case AbilityKey::kRangedStrikeAbility: 
      new_ability = new RangedStrikeAbility();
      break;
    case AbilityKey::kHealAbility: 
      new_ability = new HealAbility(); 
      break;
    case AbilityKey::kTeleportAbility: 
      new_ability = new TeleportAbility(); 
      break;
    default: 
      new_ability = new TeleportAbility(); 
      break;
  }

  return new_ability;
}

void Level::ChooseAbility(int indx) {
  
  IAbility* new_ability = GetAbilityByKey(static_cast<AbilityKey>(indx));

  if (player_ && indx >= 0 && indx < 4) player_->AddAbility(new_ability);
  else delete new_ability;
}

bool Level::UsePlayerAbility(int x, int y, int ability) {
  if (!player_ || state_ != GameState::kInProgress || !map_.IsValidPosition(x, y)) return false;
  bool res = player_->UseAbility(x, y, ability, map_);
  if (res) {
    for (auto robot : map_.GetRobots())
      if (robot != player_ && robot->GetHealth() <= 0) player_->AddExperience(5);
  }
  CleanupDeadRobots();
  CheckGameState();
  return res;
}

bool Level::GetNewAbility(Robot* robot) {
  if (robot == nullptr) {
    robot = player_;
  }

  if(robot->GetUpgradePoints() <= 0) {
    return false;
  }

  std::vector<IAbility*> abilities = {new AreaStrikeAbility(), new RangedStrikeAbility(),
                                      new HealAbility(), new TeleportAbility()};
  
  
  for (size_t i = 0; i < abilities.size(); ++i) {
    IAbility* a = abilities[i];
    bool has_already = false;
    for (IAbility* b : robot->GetAbilities()) {
      if (a->GetName() == b->GetName()) {
        has_already = true;
        delete a;
        break;
      }
    }
    if (has_already) {
      continue;
    }
    for (size_t j = i + 1; j < abilities.size(); ++j) {
        delete abilities[j];
      }
    robot->AddAbility(a);
    robot->UseUpgradePoints();
    return true;
    }
  
  return false;
}

bool Level::TryToUgradeAbility(Robot* robot, int indx) {
  if (robot == nullptr) {
    robot = player_;
  }

  if(robot->GetUpgradePoints() <= 0) {
    return false;
  }

  return robot->UpgradeAbility(indx);
}

bool Level::AddEnemyRobot(int x, int y, int rank) {
  if (!map_.IsCellWalkable(x, y)) return false;

  Robot* enemy = new Robot(100, 100, 15, 2, Team::kEnemy, x, y);
  enemy->SetStartingRank(rank > 0 ? rank : enemy_rank_);
  map_.AddRobot(enemy);

  if((x + y) % 2) {
    enemy->AddAbility(new HealAbility());
  } else {
    enemy->AddAbility(new TeleportAbility());
  }
  return true;
}

bool Level::AddFactory(int x, int y, int spawn_interval) {
  for (int dy = 0; dy < 2; ++dy) {
    for (int dx = 0; dx < 2; ++dx) {
      if (!map_.IsCellWalkable(x + dx, y + dy)) {
        return false;
      }
    }
  }

  for (int dy = 0; dy < 2; ++dy) {
    for (int dx = 0; dx < 2; ++dx) {
      Cell* cell = map_.GetCell(x + dx, y + dy);
      if (cell) {
        cell->SetCellType(CellType::kFactory);
      }
    }
  }
  RobotFactory* factory = new RobotFactory(x, y, spawn_interval);
  map_.AddFactory(factory);
  return true;
}

bool Level::PlayerMove(Direction direction) {
  if (state_ != GameState::kInProgress || !player_ || player_->GetHealth() <= 0) return false;

  bool can_move = player_->CanMove();
  for (auto status : player_->GetStatuses()) status->OnTurnStart(*player_);
  player_->RemoveExpiredStatuses();
  if (player_->GetHealth() > 0 && can_move && direction != Direction::kNothing) {
    while (player_->GetMovePoints() > 0) {
      if (!Move::TryToMove(*player_, direction, map_)) break;
      map_.UpdateVisibility(player_->GetPositionX(), player_->GetPositionY(), player_->GetVisionRadius());
    }
  }

  if (player_->GetHealth() > 0) {
    auto& statuses = map_.GetCell(player_->GetPositionX(), player_->GetPositionY())->GetStatuses();
    if (!statuses.empty()) {
      player_->AddStatus(statuses.front());
      statuses.erase(statuses.begin());
    }
    player_->UpdateBoostStates();
    for (auto status : player_->GetStatuses()) status->OnTurnEnd(*player_);
    player_->RemoveExpiredStatuses();
  }
  EndMove();
  return true;
}

void Level::EndMove() {

  CleanupDeadRobots();
  CheckGameState();

  if (state_ != GameState::kInProgress) return;

  EnemyMove();

  for (auto factory : map_.GetFactories()) {
    factory->UpdateAndTrySpawn(*this);
  }

  CleanupDeadRobots();

  if (player_ && player_->GetHealth() > 0){
    player_->RestoreEnergy(kEnergyRegenPerTurn);
    player_->ResetMovePoints();
  } 

  for (auto& enemy : map_.GetRobots()){
    if (enemy == player_) {
      continue;
    }
    enemy->RestoreEnergy(kEnergyRegenPerTurn);
    enemy->ResetMovePoints();
  } 

  CheckGameState();
  ++moves_count_;
}

void Level::EnemyMove() {
  if (!player_) return;

  int player_x = player_->GetPositionX();
  int player_y = player_->GetPositionY();

  for (auto& enemy : map_.GetRobots()) {
    if (!player_ || player_->GetHealth() <= 0) break;
    if(enemy == player_ || enemy->GetHealth() <= 0) {
      continue;
    }
    bool can_move = true;

    auto& cell_statuses = map_.GetCell(enemy->GetPositionX(), enemy->GetPositionY())->GetStatuses();

    if (cell_statuses.size()) {
      enemy->AddStatus(cell_statuses[0]);
      cell_statuses.erase(cell_statuses.begin());
    }

    for (auto status : enemy->GetStatuses()) {
      if (status->BlocksMovement()) {
        can_move = false;
      }
      status->OnTurnStart(*enemy);
    }
    enemy->RemoveExpiredStatuses();

    while (can_move && enemy->GetHealth() > 0 && player_->GetHealth() > 0 && enemy->GetMovePoints() > 0) {
      int enemy_x = enemy->GetPositionX();
      int enemy_y = enemy->GetPositionY();

      Direction best_dir = Direction::kUp;

      if (std::abs(player_x - enemy_x) > std::abs(player_y - enemy_y)) {
        best_dir = (player_x > enemy_x) ? Direction::kRight : Direction::kLeft;
      } else {
        best_dir = (player_y > enemy_y) ? Direction::kDown : Direction::kUp;
      }

      bool moved = Move::TryToMove(*enemy, best_dir, map_);

      if (!moved) {
        enemy->UseMovePoints(enemy->GetMovePoints());
        break;
      }
    }

    for (auto status : enemy->GetStatuses()) {
      status->OnTurnEnd(*enemy);
    }
    enemy->RemoveExpiredStatuses();
  }
}

void Level::CleanupDeadRobots() {
  std::vector<Robot*> dead_robots;
  for (auto robot : map_.GetRobots()) {
    if (robot != nullptr && robot->GetHealth() <= 0) {
      dead_robots.push_back(robot);
    }
  }
  for (auto dead : dead_robots) {
    if (dead == player_) {
      player_ = nullptr;
    }
    map_.DeleteRobot(dead);
  }
}

void Level::CheckGameState(){
  if (!player_ || player_->GetHealth() <= 0 || player_->GetEnergy() < 6) {
    state_ = GameState::kPlayerLost;
  } else if (map_.GetRobots().size() == 1) {
    state_ = GameState::kPlayerWon;
  }
}

const Map& Level::GetMap() const { return map_; }
const Robot* Level::GetPlayer() const { return player_; }
GameState Level::GetState() const { return state_; }
int Level::GetMoveCount() const { return moves_count_; }

bool Level::TryToUseItem(Robot* robot, int indx) {
  if (robot == nullptr) {
    robot = player_;
  }
  return robot->UseItem(indx);
}
Map& Level::GetMap() { return map_; }
Robot* Level::GetPlayer() { return player_; }
void Level::SetEnemyRank(int rank) { enemy_rank_ = rank; }

void Level::TransferPlayerTo(Level& next) {
  int x = next.player_->GetPositionX();
  int y = next.player_->GetPositionY();
  next.map_.DeleteRobot(next.player_);
  map_.ReleaseRobot(player_);
  player_->SetPosition(x, y);
  player_->ResetForNextLevel();
  next.player_ = player_;
  next.map_.AddRobot(player_);
  next.map_.UpdateVisibility(x, y, player_->GetVisionRadius());
  player_ = nullptr;
}
