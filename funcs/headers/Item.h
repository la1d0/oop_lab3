#ifndef ITEM_H
#define ITEM_H

#include <string>

class Robot;

class IItem {
 public:
  virtual ~IItem() = 0;
  virtual std::string GetName() const = 0;
  virtual bool Use(Robot& robot) = 0;
};

class HealthPotion : public IItem {
 public:
  explicit HealthPotion(int value = 30);
  std::string GetName() const override;
  bool Use(Robot&) override;

 private:
  friend class SaveSystem;
  int value_;
};

class EnergyPotion : public IItem {
 public:
  explicit EnergyPotion(int value = 30);
  std::string GetName() const override;
  bool Use(Robot&) override;

 private:
  friend class SaveSystem;
  int value_;
};

class AttackBoost : public IItem {
 public:
  explicit AttackBoost(int value = 5);
  std::string GetName() const override;
  bool Use(Robot&) override;

 private:
  friend class SaveSystem;
  int value_;
};

#endif