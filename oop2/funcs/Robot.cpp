#include "Robot.h"

#include <algorithm>

#include "Map.h"

Robot::Robot(int mh, int me, int a, int s, Team t, int x, int y)
    : max_health_(std::max(1, mh)),
      health_(max_health_),
      max_energy_(std::max(1, me)),
      energy_(max_energy_),
      attack_(std::max(1, a)),
      speed_(std::max(1, s)),
      team_(t),
      current_experience_(0),
      experience_to_rank_up_(std::max(1, 10)),
      rank_(1),
      position_x_(x),
      position_y_(y),
      move_points_(speed_),
      vision_radius_(5),
      upgrade_points_(0),
      attack_boost_(0),
      attack_boost_turns_(0) {}

Robot::Robot() : Robot(100, 100, 1, 1, Team::kEnemy, 0, 0) {}

Robot::~Robot() {
  for (IAbility* p : abilities_) delete p;
  for (IStatus* p : statuses_) delete p;
  for (IItem* p : inventory_) delete p;
}

int Robot::GetHealth() const { return health_; }
int Robot::GetMaxHealth() const { return max_health_; }
int Robot::GetEnergy() const { return energy_; }
int Robot::GetMaxEnergy() const { return max_energy_; }
int Robot::GetAttack() const { return attack_ + attack_boost_; }
int Robot::GetCurrentExperience() const { return current_experience_; }
int Robot::GetExperienceToRankUp() const { return experience_to_rank_up_; }
int Robot::GetRank() const { return rank_; }
int Robot::GetSpeed() const { return speed_; }
Team Robot::GetTeam() const { return team_; }
int Robot::GetPositionX() const { return position_x_; }
int Robot::GetPositionY() const { return position_y_; }
int Robot::GetVisionRadius() const { return vision_radius_; }

bool Robot::TakeDamage(int d) {
  if (d <= 0) return false;

  for (auto s : statuses_) {
    if (s->GetName() == "Shield") {
      if (s->GetTurns() >= d) {
        s->MergeWith(ShieldStatus(-d));
        return true;
      }
      d -= s->GetTurns();
      s->Consume();
    }
  }

  health_ = std::max(0, health_ - d);
  return true;
}

bool Robot::Heal(int h) {
  if (h <= 0) return false;
  health_ = std::min(max_health_, health_ + h);
  return true;
}

bool Robot::RestoreEnergy(int e) {
  if (e <= 0) return false;
  energy_ = std::min(max_energy_, energy_ + e);
  return true;
}

bool Robot::ConsumeEnergy(int e) {
  if (e <= 0 || energy_ < e) return false;
  energy_ -= e;
  return true;
}

bool Robot::AddExperience(int e) {
  if (e <= 0) return false;
  current_experience_ += e;
  CheckRankUp();
  return true;
}

void Robot::SetPosition(int x, int y) {
  position_x_ = x;
  position_y_ = y;
}

void Robot::SetVisionRadius(int r) { vision_radius_ = std::max(1, r); }

bool Robot::IsEnemyWith(const Robot& o) const { return team_ != o.team_; }

bool Robot::Interact(Robot& t) {
  if (this == &t) return false;

  if (IsEnemyWith(t)) {
    t.TakeDamage(GetAttack());
    if (t.GetHealth() <= 0) {
      AddExperience(5);
      energy_ = max_energy_;
    }
  } else {
    t.Heal(GetAttack());
  }

  return true;
}

int Robot::GetMovePoints() const { return move_points_; }

void Robot::ResetMovePoints() { move_points_ = speed_; }

bool Robot::UseMovePoints(int p) {
  if (p <= 0 || move_points_ < p) return false;
  move_points_ -= p;
  return true;
}

bool Robot::CanMove() const {
  for (IStatus* s : statuses_) {
    if (s->BlocksMovement()) return false;
  }
  return true;
}

void Robot::IncreaseAttackTemporarily(int v, int t) {
  attack_boost_ += std::max(0, v);
  attack_boost_turns_ = std::max(attack_boost_turns_, t);
}

const std::vector<IAbility*>& Robot::GetAbilities() const {
  return abilities_;
}

IAbility& Robot::GetAbility(int i) { return *abilities_.at(i); }

void Robot::AddAbility(IAbility* ability) {
  for (auto a : abilities_) {
    if (a->GetName() == ability->GetName()) {
      delete ability;
      return;
    }
  }

  abilities_.push_back(ability);
}

int Robot::GetAbilityCount() const {
  return static_cast<int>(abilities_.size());
}

const IAbility& Robot::GetAbility(int i) const { return *abilities_.at(i); }

bool Robot::UseAbility(int x, int y, int indx, class Map& map) {
  bool exists = false;
  if (indx < 0 || indx >= GetAbilityCount()) {
    return false;
  }

  IAbility* ability = abilities_[indx];
  for (auto a : abilities_) {
    if (a == ability) {
      exists = true;
      break;
    }
  }

  for (auto s : statuses_) {
    if (s->BlocksAbility()) {
      if (energy_ < ability->GetEnergyCost()) {
        return false;
      }
      s->Consume();
      ConsumeEnergy(ability->GetEnergyCost());
      RemoveExpiredStatuses();
      return true;
    }
  }

  if (!exists) {
    return false;
  }

  if (energy_ < ability->GetEnergyCost()) return false;

  AbilityContext c{this, x, y, map};
  return ability->Use(c);
}

void Robot::RemoveExpiredStatuses() {
  for (size_t i = 0; i < statuses_.size();) {
    if (statuses_[i]->IsExpired()) {
      delete statuses_[i];
      statuses_.erase(statuses_.begin() + static_cast<long>(i));
    } else {
      ++i;
    }
  }
}

bool Robot::UpgradeAbility(int i) {
  if (upgrade_points_ > 0 && i >= 0 && i < GetAbilityCount()) {
    abilities_[i]->Upgrade();
    UseUpgradePoints();
    return true;
  }
  return false;
}

const std::vector<IStatus*>& Robot::GetStatuses() const {
  return statuses_;
}

void Robot::AddStatus(IStatus* status) {
  bool is_new = true;
  for (auto s : GetStatuses()) {
    if (s->GetName() == status->GetName()) {
      s->MergeWith(*status);
      is_new = false;
    }
  }

  if (is_new) {
    statuses_.push_back(status);
  } else {
    delete status;
  }
}

void Robot::UpdateBoostStates() {
  if (attack_boost_turns_ > 0 && --attack_boost_turns_ == 0) {
    attack_boost_ = 0;
  }
}

const std::vector<IItem*>& Robot::GetItems() const {
  return inventory_;
}

void Robot::AddItem(IItem* i) {
  if (i && team_ == Team::kPlayer) {
    inventory_.push_back(i);
  } else {
    delete i;
  }
}

int Robot::GetItemCount() const { return static_cast<int>(inventory_.size()); }

const IItem& Robot::GetItem(int i) const { return *inventory_.at(i); }

bool Robot::UseItem(int i) {
  if (i < 0 || i >= GetItemCount()) return false;
  if (!inventory_[i]->Use(*this)) return false;

  delete inventory_[i];
  inventory_.erase(inventory_.begin() + i);
  return true;
}

int Robot::GetUpgradePoints() const {
  return upgrade_points_;
}

bool Robot::UseUpgradePoints(int c) {
  if (c < 0 || upgrade_points_ - c < 0) {
    return false;
  }

  upgrade_points_ -= c;
  return true;
}

void Robot::CheckRankUp() {
  while (current_experience_ >= experience_to_rank_up_) {
    ++rank_;
    ++upgrade_points_;
    max_health_ += 10;
    max_energy_ += 10;
    experience_to_rank_up_ += 10;
    health_ = max_health_;
    energy_ = max_energy_;
  }
}

void Robot::ResetForNextLevel() {
  energy_ = max_energy_;
  ResetMovePoints();
  for (auto status : statuses_) delete status;
  statuses_.clear();
  attack_boost_ = 0;
  attack_boost_turns_ = 0;
}

void Robot::SetStartingRank(int rank) {
  if (rank <= 1) return;
  AddExperience((rank - 1) * 10);
  attack_ += (rank - 1) * 2;
}
