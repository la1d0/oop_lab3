#include "Game.h"
#include "Input.h"
#include "SaveSystem.h"
#include "RobotFactory.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

// g++ -std=c++20 -Ifuncs/headers funcs/*.cpp main_test.cpp -o run_tests

namespace {
std::unique_ptr<Level> TestLevel() {
  auto l=std::make_unique<Level>(10,10);
  assert(l->AddPlayerRobot(1,1));
  assert(l->AddEnemyRobot(2,1));
  l->GetMap().GetRobots()[1]->TakeDamage(95);
  l->ChooseAbility(1);
  return l;
}
void TestTransition() {
  Game<RandomLevels<2>> game;
  auto l=TestLevel();
  Robot* player=l->GetPlayer();
  player->AddExperience(10);
  assert(player->UpgradeAbility(0));
  player->TakeDamage(25);
  player->ConsumeEnergy(20);
  player->AddStatus(new ShieldStatus(15));
  player->AddItem(new HealthPotion(25));
  player->IncreaseAttackTemporarily(5,3);
  assert(game.Restore(1,std::move(l)));
  assert(game.Execute({CommandType::kAbility0,2,1}));
  assert(game.GetLevelNumber()==2);
  assert(game.GetState()==GameState::kInProgress);
  const Robot* p=game.GetLevel().GetPlayer();
  assert(p==player);
  assert(p->GetRank()==2 && p->GetCurrentExperience()==15);
  assert(p->GetHealth()==85 && p->GetEnergy()==p->GetMaxEnergy());
  assert(p->GetAbilityCount()==1 && p->GetAbilities()[0]->GetLevel()==1);
  assert(p->GetStatuses().empty() && p->GetAttack()==15 && p->GetItemCount()==1);

  assert(game.Restore(2,TestLevel()));
  assert(game.Execute({CommandType::kAbility0,2,1}));
  assert(game.GetState()==GameState::kPlayerWon);
  EndlessGame endless;
  assert(endless.Restore(100,TestLevel()));
  assert(endless.Execute({CommandType::kAbility0,2,1}));
  assert(endless.GetLevelNumber()==101 && endless.GetState()==GameState::kInProgress);
}
void TestGenerators() {
  FixedLevels fixed;
  assert(fixed.Count()==3);
  auto a=fixed.Generate(1), b=fixed.Generate(1);
  assert(a->GetMap().GetWidth()==b->GetMap().GetWidth());
  for (int y=0;y<a->GetMap().GetHeight();++y)
    for (int x=0;x<a->GetMap().GetWidth();++x) {
      auto ca=a->GetMap().GetCell(x,y), cb=b->GetMap().GetCell(x,y);
      assert(ca->GetCellType()==cb->GetCellType() && ca->HasStatus()==cb->HasStatus());
    }
  auto r1=GenerateRandomLevel(1), r2=GenerateRandomLevel(2);
  assert(r2->GetMap().GetRobots().size()>r1->GetMap().GetRobots().size());
  auto status_count=[](const Level& l) {
    int n=0;
    for (int y=0;y<l.GetMap().GetHeight();++y)
      for (int x=0;x<l.GetMap().GetWidth();++x)
        n+=l.GetMap().GetCell(x,y)->HasStatus();
    return n;
  };
  assert(status_count(*r2)>status_count(*r1));
  for (auto r:r2->GetMap().GetRobots())
    if (r->GetTeam()==Team::kEnemy) assert(r->GetRank()==2);
}
void TestLoss() {
  auto l=TestLevel();
  l->GetPlayer()->TakeDamage(99);
  EndlessGame game;
  assert(game.Restore(1,std::move(l)));
  game.Execute({CommandType::kWait});
  assert(game.GetState()==GameState::kPlayerLost);
}
std::string Contents(const char* path) {
  std::ifstream in(path);
  return {std::istreambuf_iterator<char>(in),{}};
}
void TestSave() {
  RandomGame game;
  auto l=TestLevel();
  auto p=l->GetPlayer();
  p->AddExperience(10);
  p->UpgradeAbility(0);
  p->TakeDamage(35);
  p->ConsumeEnergy(20);
  p->AddStatus(new BurningStatus(3,7));
  p->AddStatus(new ShieldStatus(11));
  p->AddStatus(new FreezeStatus(2));
  p->AddItem(new AttackBoost(9));
  p->AddItem(new EnergyPotion(17));
  p->IncreaseAttackTemporarily(8,3);
  l->GetMap().GetCell(4,4)->AddStatus(new ItemPickupStatus(2));
  l->GetMap().GetCell(5,5)->SetDiscovered(true);
  l->GetMap().GetCell(5,5)->SetVisible(false);
  assert(l->AddFactory(6,6,9));
  l->GetMap().GetFactories()[0]->UpdateAndTrySpawn(*l);
  assert(game.Restore(3,std::move(l)));

  std::string message;
  assert(SaveSystem::Save(game,"test-save.txt",message));
  auto loaded=SaveSystem::Load("test-save.txt",message);
  assert(loaded && loaded->GetMode()==GameMode::kRandom && loaded->GetLevelNumber()==3);
  assert(SaveSystem::Save(*loaded,"test-save-copy.txt",message));
  assert(Contents("test-save.txt")==Contents("test-save-copy.txt"));
  std::ofstream("test-invalid.txt") << Contents("test-save.txt") << "garbage\n";
  auto candidate=SaveSystem::Load("test-invalid.txt",message);
  assert(!candidate);
  assert(loaded->GetLevelNumber()==3 && loaded->GetLevel().GetPlayer()->GetHealth()==75);
  std::ofstream("test-invalid.txt") << "ROBOT_GAME 1\n1 3 5\nLEVEL 999 10\n";
  assert(!SaveSystem::Load("test-invalid.txt",message));
  std::filesystem::remove("test-save.txt");
  std::filesystem::remove("test-save-copy.txt");
  std::filesystem::remove("test-invalid.txt");
}
void TestInput() {
  Input input;
  assert(input.LoadConfig("controls.txt"));
  const auto original=input.Describe();
  std::ofstream("test-controls.txt") << "up w\n";
  assert(!input.LoadConfig("test-controls.txt") && input.Describe()==original);
  auto str=Contents("controls.txt");
  auto pos=str.find("down s");
  str.replace(pos,6,"down w");
  std::ofstream("test-controls.txt")<<str;
  assert(!input.LoadConfig("test-controls.txt") && input.Describe()==original);
  std::ofstream("test-controls.txt")<<Contents("controls.txt")<<"up v\n";
  assert(!input.LoadConfig("test-controls.txt") && input.Describe()==original);
  str=Contents("controls.txt");
  pos=str.find("up w"); str.replace(pos,4,"up v");
  std::ofstream("test-controls.txt")<<str;
  assert(input.LoadConfig("test-controls.txt") && input.Describe()!=original);
  std::filesystem::remove("test-controls.txt");
}
}

int main() {
  TestGenerators();
  TestTransition();
  TestLoss();
  TestSave();
  TestInput();
  std::cout << "All is ok.\n";
}
