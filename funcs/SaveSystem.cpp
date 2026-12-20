#include "SaveSystem.h"
#include "RobotFactory.h"
#include <filesystem>
#include <charconv>
#include <fstream>
#include <set>
#include <stdexcept>

namespace {
constexpr int kMaxValue = 100000000;
int ReadInt(std::istream& in, int min = 0, int max = kMaxValue) {
  int value;
  if (!(in >> value) || value < min || value > max)
    throw std::runtime_error("Invalid number in save");
  return value;
}
LevelNumber ReadLevelNumber(std::istream& in) {
  std::string token;
  LevelNumber value;
  if (!(in >> token)) throw std::runtime_error("Missing level number");
  auto result = std::from_chars(token.data(), token.data() + token.size(), value);
  if (result.ec != std::errc{} || result.ptr != token.data() + token.size())
    throw std::runtime_error("Invalid level number");
  return value;
}
void Expect(std::istream& in, const std::string& expected) {
  std::string value;
  if (!(in >> value) || value != expected)
    throw std::runtime_error("Invalid save format");
}
}

void SaveSystem::WriteAbility(std::ostream& out, const IAbility& a) {
  if (auto p = dynamic_cast<const AreaStrikeAbility*>(&a))
    out << 0 << ' ' << p->cost_ << ' ' << p->damage_ << ' ' << p->radius_ << ' ' << p->level_;
  else if (auto p = dynamic_cast<const RangedStrikeAbility*>(&a))
    out << 1 << ' ' << p->cost_ << ' ' << p->damage_ << ' ' << p->level_;
  else if (auto p = dynamic_cast<const HealAbility*>(&a))
    out << 2 << ' ' << p->cost_ << ' ' << p->amount_ << ' ' << p->level_;
  else if (auto p = dynamic_cast<const TeleportAbility*>(&a))
    out << 3 << ' ' << p->cost_ << ' ' << p->level_;
  else throw std::runtime_error("Unknown ability");
  out << '\n';
}

std::unique_ptr<IAbility> SaveSystem::ReadAbility(std::istream& in) {
  int type = ReadInt(in, 0, 3), cost = ReadInt(in, 1);
  if (type == 0) {
    int damage = ReadInt(in, 1), radius = ReadInt(in, 1);
    auto a = std::make_unique<AreaStrikeAbility>(cost, damage, radius);
    a->level_ = ReadInt(in); return a;
  }
  if (type == 1) {
    auto a = std::make_unique<RangedStrikeAbility>(cost, ReadInt(in, 1));
    a->level_ = ReadInt(in); return a;
  }
  if (type == 2) {
    auto a = std::make_unique<HealAbility>(cost, ReadInt(in, 1));
    a->level_ = ReadInt(in); return a;
  }
  auto a = std::make_unique<TeleportAbility>(cost);
  a->level_ = ReadInt(in); return a;
}

void SaveSystem::WriteStatus(std::ostream& out, const IStatus& s) {
  if (auto p = dynamic_cast<const FreezeStatus*>(&s))
    out << 0 << ' ' << p->turns_;
  else if (auto p = dynamic_cast<const OverloadStatus*>(&s))
    out << 1 << ' ' << p->active_;
  else if (auto p = dynamic_cast<const BurningStatus*>(&s))
    out << 2 << ' ' << p->turns_ << ' ' << p->damage_;
  else if (auto p = dynamic_cast<const ShieldStatus*>(&s))
    out << 3 << ' ' << p->amount_;
  else if (auto p = dynamic_cast<const ItemPickupStatus*>(&s))
    out << 4 << ' ' << p->item_type_ << ' ' << p->expired_;
  else throw std::runtime_error("Unknown status");
  out << '\n';
}

std::unique_ptr<IStatus> SaveSystem::ReadStatus(std::istream& in) {
  int type = ReadInt(in, 0, 4);
  switch (type) {
    case 0: return std::make_unique<FreezeStatus>(ReadInt(in));
    case 1: return std::make_unique<OverloadStatus>(ReadInt(in,0,1));
    case 2: {
      int turns = ReadInt(in), damage = ReadInt(in,1);
      return std::make_unique<BurningStatus>(turns, damage);
    }
    case 3: return std::make_unique<ShieldStatus>(ReadInt(in));
    default: {
      auto s = std::make_unique<ItemPickupStatus>(ReadInt(in,0,2));
      s->expired_ = ReadInt(in,0,1);
      return s;
    }
  }
}

void SaveSystem::WriteItem(std::ostream& out, const IItem& i) {
  if (auto p = dynamic_cast<const HealthPotion*>(&i)) out << 0 << ' ' << p->value_;
  else if (auto p = dynamic_cast<const EnergyPotion*>(&i)) out << 1 << ' ' << p->value_;
  else if (auto p = dynamic_cast<const AttackBoost*>(&i)) out << 2 << ' ' << p->value_;
  else throw std::runtime_error("Unknown inventory item");
  out << '\n';
}

std::unique_ptr<IItem> SaveSystem::ReadItem(std::istream& in) {
  int type = ReadInt(in,0,2), value = ReadInt(in,1);
  if (type == 0) return std::make_unique<HealthPotion>(value);
  if (type == 1) return std::make_unique<EnergyPotion>(value);
  return std::make_unique<AttackBoost>(value);
}

void SaveSystem::WriteRobot(std::ostream& out, const Robot& r) {
  out << "ROBOT " << static_cast<int>(r.team_) << ' '
      << r.position_x_ << ' ' << r.position_y_ << ' '
      << r.max_health_ << ' ' << r.health_ << ' '
      << r.max_energy_ << ' ' << r.energy_ << ' '
      << r.attack_ << ' ' << r.speed_ << ' ' << r.move_points_ << ' '
      << r.rank_ << ' ' << r.current_experience_ << ' ' << r.experience_to_rank_up_ << ' '
      << r.vision_radius_ << ' ' << r.upgrade_points_ << ' '
      << r.attack_boost_ << ' ' << r.attack_boost_turns_ << '\n';
  out << r.abilities_.size() << '\n';
  for (auto a : r.abilities_) WriteAbility(out, *a);
  out << r.statuses_.size() << '\n';
  for (auto s : r.statuses_) WriteStatus(out, *s);
  out << r.inventory_.size() << '\n';
  for (auto i : r.inventory_) WriteItem(out, *i);
}

std::unique_ptr<Robot> SaveSystem::ReadRobot(std::istream& in) {
  Expect(in,"ROBOT");
  Team team = static_cast<Team>(ReadInt(in,0,1));
  int x = ReadInt(in,0,49), y = ReadInt(in,0,49);
  int mh = ReadInt(in,1), health = ReadInt(in,1,mh);
  int me = ReadInt(in,1), energy = ReadInt(in,0,me);
  int attack = ReadInt(in,1), speed = ReadInt(in,1,100);
  auto r = std::make_unique<Robot>(mh,me,attack,speed,team,x,y);
  r->health_ = health;
  r->energy_ = energy;
  r->move_points_ = ReadInt(in,0,speed);
  r->rank_ = ReadInt(in,1);
  r->current_experience_ = ReadInt(in);
  r->experience_to_rank_up_ = ReadInt(in,1);
  if (r->experience_to_rank_up_ != 10LL * r->rank_ ||
      r->current_experience_ >= r->experience_to_rank_up_ ||
      r->current_experience_ < 10LL * (r->rank_ - 1))
    throw std::runtime_error("Invalid experience");
  r->vision_radius_ = ReadInt(in,1,50);
  r->upgrade_points_ = ReadInt(in,0,r->rank_-1);
  r->attack_boost_ = ReadInt(in);
  r->attack_boost_turns_ = ReadInt(in,0,3);
  if ((r->attack_boost_ == 0) != (r->attack_boost_turns_ == 0))
    throw std::runtime_error("Invalid temporary boost");
  std::set<std::string> names;
  int n = ReadInt(in,0,4);
  for (int i=0; i<n; ++i) {
    auto a = ReadAbility(in);
    if (!names.insert(a->GetName()).second) throw std::runtime_error("Duplicate ability");
    r->AddAbility(a.release());
  }
  names.clear();
  n = ReadInt(in,0,5);
  for (int i=0; i<n; ++i) {
    auto s = ReadStatus(in);
    if (!names.insert(s->GetName()).second) throw std::runtime_error("Duplicate status");
    r->AddStatus(s.release());
  }
  n = ReadInt(in,0,100000);
  if (team == Team::kEnemy && n) throw std::runtime_error("Enemy inventory");
  for (int i=0; i<n; ++i) r->AddItem(ReadItem(in).release());
  return r;
}

void SaveSystem::WriteLevel(std::ostream& out, const Level& level) {
  const Map& m = level.GetMap();
  out << "LEVEL " << m.GetWidth() << ' ' << m.GetHeight() << ' '
      << level.moves_count_ << ' ' << level.enemy_rank_ << '\n';
  for (int y=0; y<m.GetHeight(); ++y)
    for (int x=0; x<m.GetWidth(); ++x) {
      auto c = m.GetCell(x,y);
      out << static_cast<int>(c->GetCellType()) << ' ' << c->GetMoveCost() << ' '
          << c->IsDiscovered() << ' ' << c->IsVisible() << ' ' << c->GetStatuses().size() << '\n';
      for (auto s : c->GetStatuses()) WriteStatus(out,*s);
    }
  out << m.GetRobots().size() << '\n';
  for (auto r : m.GetRobots()) WriteRobot(out,*r);
  out << m.GetFactories().size() << '\n';
  for (auto f : m.GetFactories())
    out << f->top_left_x_ << ' ' << f->top_left_y_ << ' ' << f->spawn_interval_
        << ' ' << f->move_count_ << '\n';
}

std::unique_ptr<Level> SaveSystem::ReadLevel(std::istream& in) {
  Expect(in,"LEVEL");
  int w=ReadInt(in,5,50), h=ReadInt(in,5,50);
  auto level = std::make_unique<Level>(w,h);
  level->moves_count_ = ReadInt(in,1);
  level->enemy_rank_ = ReadInt(in,1,100001);
  Map& m = level->GetMap();
  for (int y=0; y<h; ++y)
    for (int x=0; x<w; ++x) {
      auto c = m.GetCell(x,y);
      c->SetCellType(static_cast<CellType>(ReadInt(in,0,2)));
      c->SetMoveCost(ReadInt(in,1,2));
      bool discovered=ReadInt(in,0,1), visible=ReadInt(in,0,1);
      if (visible && !discovered) throw std::runtime_error("Invalid cell visibility");
      c->SetDiscovered(discovered); c->SetVisible(visible);
      int n=ReadInt(in,0,100);
      for (int i=0; i<n; ++i) c->AddStatus(ReadStatus(in).release());
    }
  int n=ReadInt(in,2,w*h);
  for (int i=0; i<n; ++i) {
    auto r=ReadRobot(in);
    if (!m.IsCellWalkable(r->GetPositionX(),r->GetPositionY()))
      throw std::runtime_error("Invalid robot position");
    if (r->GetTeam()==Team::kPlayer) {
      if (level->player_) throw std::runtime_error("Multiple players");
      level->player_=r.get();
    }
    m.AddRobot(r.release());
  }
  if (!level->player_) throw std::runtime_error("Player missing");
  n=ReadInt(in,0,w*h/4);
  std::set<std::pair<int,int>> factory_cells;
  for (int i=0; i<n; ++i) {
    int x=ReadInt(in,0,w-2), y=ReadInt(in,0,h-2), interval=ReadInt(in,1);
    auto f=std::make_unique<RobotFactory>(x,y,interval);
    f->move_count_=ReadInt(in,0,interval-1);
    for (int dy=0;dy<2;++dy)
      for (int dx=0;dx<2;++dx)
        if (m.GetCell(x+dx,y+dy)->GetCellType()!=CellType::kFactory ||
            !factory_cells.emplace(x+dx,y+dy).second)
          throw std::runtime_error("Invalid factory");
    m.AddFactory(f.release());
  }
  for (int y=0;y<h;++y)
    for (int x=0;x<w;++x)
      if (m.GetCell(x,y)->GetCellType()==CellType::kFactory && !factory_cells.count({x,y}))
        throw std::runtime_error("Factory data missing");
  level->CheckGameState();
  if (level->GetState()!=GameState::kInProgress) throw std::runtime_error("Game is already over");
  return level;
}

bool SaveSystem::Save(const IGame& game, const std::string& path, std::string& message) {
  if (game.GetState()!=GameState::kInProgress) { message="Game is not active"; return false; }
  std::string temp=path+".tmp";
  try {
    std::ofstream out(temp, std::ios::trunc);
    if (!out) throw std::runtime_error("Cannot open save file");
    out << "ROBOT_GAME 1\n" << static_cast<int>(game.GetMode()) << ' '
        << game.GetLevelNumber() << ' ' << game.GetLevelCount() << '\n';
    WriteLevel(out,game.GetLevel());
    out << "END\n";
    out.close();
    if (!out) throw std::runtime_error("Cannot write save file");
    std::filesystem::rename(temp,path);
    message="Game saved";
    return true;
  } catch (const std::exception& e) {
    std::error_code ec;
    std::filesystem::remove(temp,ec);
    message=e.what(); return false;
  }
}

std::unique_ptr<IGame> SaveSystem::Load(const std::string& path, std::string& message) {
  try {
    if (std::filesystem::file_size(path) > 16000000) throw std::runtime_error("Save is too large");
    std::ifstream in(path);
    Expect(in,"ROBOT_GAME"); Expect(in,"1");
    int mode=ReadInt(in,0,2);
    LevelNumber number=ReadLevelNumber(in), count=ReadLevelNumber(in);
    if (number==0 || number==static_cast<LevelNumber>(-1) ||
        (count!=0 && number>count)) throw std::runtime_error("Invalid level number");
    auto level=ReadLevel(in);
    Expect(in,"END");
    std::string extra;
    if (in >> extra) throw std::runtime_error("Extra data in save");
    std::unique_ptr<IGame> result;
    if (mode==0) result=std::make_unique<FixedGame>();
    else if (mode==1) result=std::make_unique<RandomGame>();
    else result=std::make_unique<EndlessGame>();
    if (result->GetLevelCount()!=count || !result->Restore(number,std::move(level)))
      throw std::runtime_error("Invalid game mode or level count");
    message="Game loaded";
    return result;
  } catch (const std::exception& e) {
    message=e.what();
    return nullptr;
  }
}
