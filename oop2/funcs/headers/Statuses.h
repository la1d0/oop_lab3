#ifndef STATUS_H
#define STATUS_H

#include <string>
class Robot;

class IStatus {
 public:
  virtual ~IStatus() = 0;
  virtual std::string GetName() const = 0;
  virtual void OnTurnStart(Robot& robot) = 0;
  virtual void OnTurnEnd(Robot& robot) = 0;
  virtual bool BlocksMovement() const = 0;
  virtual bool BlocksAbility() const = 0;
  virtual bool MergeWith(const IStatus& other) = 0;
  virtual bool IsExpired() const = 0;
  virtual void Consume() = 0;
  virtual int GetTurns() const = 0;
};

class FreezeStatus : public IStatus {
 public:
  explicit FreezeStatus(int turns = 1);
  std::string GetName() const override;
  void OnTurnStart(Robot& robot) override;
  void OnTurnEnd(Robot& robot) override;
  bool BlocksMovement() const override;
  bool BlocksAbility() const override;
  bool MergeWith(const IStatus& status) override;
  bool IsExpired() const override;
  void Consume() override;
  int GetTurns() const override;
 private:
  friend class SaveSystem;
  int turns_;
};

class OverloadStatus : public IStatus {
 public:
  explicit OverloadStatus(bool active = true);
  std::string GetName() const override;
  void OnTurnStart(Robot& robot) override;
  void OnTurnEnd(Robot& robot) override;
  bool BlocksMovement() const override;
  bool BlocksAbility() const override;
  bool MergeWith(const IStatus& status) override;
  bool IsExpired() const override;
  void Consume() override;
  int GetTurns() const override;
 private:
  friend class SaveSystem; 
  bool active_;
};

class BurningStatus : public IStatus {
 public:
  explicit BurningStatus(int turns = 1, int damage = 5);
  std::string GetName() const override;
  void OnTurnStart(Robot& robot) override;
  void OnTurnEnd(Robot& robot) override;
  bool BlocksMovement() const override;
  bool BlocksAbility() const override;
  bool MergeWith(const IStatus& status) override;
  bool IsExpired() const override;
  void Consume() override;
  int GetTurns() const override;
 private:
  friend class SaveSystem;
  int turns_;
  int damage_;
};

class ShieldStatus : public IStatus {
 public:
  explicit ShieldStatus(int amount);
  std::string GetName() const override;
  void OnTurnStart(Robot& robot) override;
  void OnTurnEnd(Robot& robot) override;
  bool BlocksMovement() const override;
  bool BlocksAbility() const override;
  bool MergeWith(const IStatus& status) override;
  bool IsExpired() const override;
  void Consume() override;
  int GetTurns() const override;
 private:
  friend class SaveSystem;
  int amount_;
};

class ItemPickupStatus : public IStatus {
 public:
  explicit ItemPickupStatus(int item_type);
  std::string GetName() const override;
  void OnTurnStart(Robot& robot) override;
  void OnTurnEnd(Robot& robot) override;
  bool BlocksMovement() const override;
  bool BlocksAbility() const override;
  bool MergeWith(const IStatus& status) override;
  bool IsExpired() const override;
  void Consume() override;
  int GetTurns() const override;
 private:
  friend class SaveSystem; 
  int item_type_; 
  bool expired_ = false;
};

#endif