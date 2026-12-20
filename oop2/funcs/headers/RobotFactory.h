#ifndef ROBOTFACTORY_H
#define ROBOTFACTORY_H

class Level; 

class RobotFactory {
 public:
  RobotFactory(int x, int y, int spawn_interval);

  bool UpdateAndTrySpawn(Level& game);

  int GetPositionX() const;
  int GetPositionY() const;
  int GetMoveCount() const;

 private:
  friend class SaveSystem;
  const int top_left_x_; 
  const int top_left_y_;
  int spawn_interval_;   
  int move_count_;
};

#endif