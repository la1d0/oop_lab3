#ifndef ROBOT_H
#define ROBOT_H

#include <vector>
#include "Abilities.h"
#include "Statuses.h"
#include "Item.h"

enum class Team { kPlayer, kEnemy };

class Robot {
public:
  Robot(int max_health, int max_energy, int attack, int speed, Team team, int x, int y);
  Robot();
  ~Robot();

  Robot(const Robot&) = delete;
  Robot& operator=(const Robot&) = delete;

  int GetHealth() const;
  int GetMaxHealth() const;
  int GetEnergy() const;
  int GetMaxEnergy() const;
  int GetAttack() const;
  int GetCurrentExperience() const;
  int GetExperienceToRankUp() const;
  int GetRank() const;
  int GetSpeed() const;
  Team GetTeam() const;
  int GetPositionX() const;
  int GetPositionY() const;
  int GetVisionRadius() const;

  bool TakeDamage(int);
  bool Heal(int);
  bool RestoreEnergy(int);
  bool ConsumeEnergy(int);
  bool AddExperience(int);

  void SetPosition(int, int);
  void SetVisionRadius(int);
  bool IsEnemyWith(const Robot&) const;
  bool Interact(Robot&);

  int GetMovePoints() const;
  void ResetMovePoints();
  void ResetForNextLevel();
  void SetStartingRank(int rank);
  bool UseMovePoints(int);
  bool CanMove() const;

  void IncreaseAttackTemporarily(int value, int turns);

  const std::vector<IAbility*>& GetAbilities() const;
  IAbility& GetAbility(int);
  void AddAbility(IAbility*);
  int GetAbilityCount() const;
  const IAbility& GetAbility(int) const;
  bool UseAbility(int x, int y, int ability, class Map& map);
  void RemoveExpiredStatuses();
  bool UpgradeAbility(int);

  const std::vector<IStatus*>& GetStatuses() const;
  void AddStatus(IStatus*);
  void UpdateBoostStates();

  const std::vector<IItem*>& GetItems() const;
  void AddItem(IItem*);
  int GetItemCount() const;
  const IItem& GetItem(int) const;
  bool UseItem(int);

  int GetUpgradePoints() const;
  bool UseUpgradePoints(int c = 1);
private:
  friend class SaveSystem;
  void CheckRankUp();
  int max_health_;
  int health_;
  int max_energy_;
  int energy_;
  int attack_;
  int speed_;
  Team team_;
  int current_experience_;
  int experience_to_rank_up_;
  int rank_;
  int position_x_;
  int position_y_;
  int move_points_;
  int vision_radius_;
  std::vector<IAbility*> abilities_;
  std::vector<IStatus*> statuses_;
  std::vector<IItem*> inventory_;
  int upgrade_points_;
  int attack_boost_;
  int attack_boost_turns_;
};

#endif
