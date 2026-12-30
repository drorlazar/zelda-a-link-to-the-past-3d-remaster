// What the seasons bring: animals, falling leaves and snow, fog, footprints. Part of class Effects, included by effects.h.
// The pictures of the animals are from Living World (MIT, see third_party/livingworld), how they behave here is our own.
 public:
  void SetNature(const Nature &n, float evening) { nature_ = n, evening_ = evening; }
  void DrawNature(const Hd2dScene &s, const Terrain &terrain, const Mat4 &vp, const Vec3 &at, float time, float dt, int rw, int rh, const float (&area)[4]) {
    if (!nature_.any || s.indoors) { beasts_.clear(), prints_.clear(), wild_of_ = -1; return; }
    float now = 0, full = 1;
    for (int i = 32; i < 128; i++)
      for (int k = 0; k < 15; k += 5) now += s.cgram[i] >> k & 31, full += s.full_colours[i] >> k & 31;
    const float place = s.x0 * 7.0f + s.y0;
    const bool fresh = place != wild_of_;
    if (fresh) beasts_.clear(), prints_.clear(), wild_of_ = place, wild_full_ = 1, walk_x_ = s.focus_x, walk_y_ = s.focus_y, hurry_ = 0;
    wild_full_ = full = std::max(full, wild_full_);
    const float kept = strength_;
    strength_ = std::min(std::max(now / full * 1.25f - 0.15f, 0.0f), 1.0f);
    terrain_ = &terrain, time_ = time, at_ = at;
    link_ = { s.focus_x, 0, s.focus_y + terrain.GroundAt(s.focus_x, s.focus_y) }, link_y_ = s.focus_y;
    for (int k = 0; k < 4; k++) rect_[k] = area[k];
    glEnable(GL_BLEND), glDepthMask(GL_FALSE), glColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    if (nature_.fog > 0.02f) {
      const float ground = at.y / kStretch;
      sheet_->Use(), sheet_->Set("uViewProj", vp), sheet_->Set("uTime", time), sheet_->Set("uRect", rect_), sheet_->Set("uLink", link_), sheet_->Set("uTint", tint_);
      for (int k = 0; k < 3; k++) Layer(ground + 6 + 11.0f * k, { 0.62f, 0.68f, 0.74f }, 0.17f + 0.27f * k);
      sheet_->Set("uKind", 0.0f), sheet_->Set("uStrength", strength_ * nature_.fog * 0.55f);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA), Flush(faces_);
    }
    if (nature_.snow > 0.25f) Prints(dt); else prints_.clear();
    if (nature_.animals) Beasts(s, vp, std::min(dt, 0.05f), fresh || !had_, 12);
    else beasts_.clear();
    had_ = nature_.animals;
    if (nature_.flakes > 0.02f) Flakes((int)((150 + 1150 * nature_.flakes)));
    for (size_t k = 0; k < solid_.size(); k += 9)  // their colours are given as one sees them
      for (int c = 5; c < 8; c++) solid_[k + c] = std::pow(solid_[k + c], 2.2f);
    if (nature_.season[2] > 0.5f) Leaves((int)(42 + 30 * std::fabs(nature_.wind)), 1);
    if (nature_.season[0] > 0.5f && nature_.rain < 0.1f) Leaves(26, 2);
    if (nature_.season[1] > 0.5f && evening_ > 0.5f && nature_.rain < 0.1f && mood_ != kHd2dMood_WoodsClear) Fireflies(16);
    if (nature_.season[0] + nature_.season[1] > 0.5f && evening_ < 0.3f && nature_.rain < 0.1f && !mood_) {
      const size_t from = solid_.size();
      Butterflies(12);
      for (size_t k = from; k < solid_.size(); k += 9) for (int c = 5; c < 8; c++) solid_[k + c] = std::pow(solid_[k + c], 2.2f);
    }
    Show(vp, rw, rh);
    glColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    strength_ = kept;
  }

 private:
  enum { kWalks, kHops, kSwims, kCrosses };                        // how it gets about
  enum { kDay = 1, kNight = 2, kLand = 1, kWoods = 2, kTown = 4, kShore = 8, kPeak = 16 };
  struct Kind { uint8_t art, way, seasons, hours, places; float often, shy, speed; };  // seasons: 1 spring, 2 summer, 4 autumn, 8 winter
  static const Kind *Kinds(int *count) {
    static const Kind kKinds[] = {
      { kWild_Fox, kWalks, 15, 3, kLand | kWoods, 1.0f, 74, 26 }, { kWild_Hare, kWalks, 7, 1, kLand, 1.3f, 70, 58 }, { kWild_Whitehare, kWalks, 8, 3, kLand | kWoods | kPeak, 2.2f, 66, 58 },
      { kWild_Hedgehog, kWalks, 7, 2, kLand | kWoods | kTown, 1.6f, 26, 9 }, { kWild_Squirrel, kWalks, 15, 1, kLand | kWoods, 1.4f, 54, 48 }, { kWild_Doe, kWalks, 15, 1, kLand | kWoods, 0.9f, 92, 24 },
      { kWild_Stag, kWalks, 12, 3, kLand | kWoods, 0.8f, 88, 22 }, { kWild_Fawn, kWalks, 3, 1, kLand | kWoods, 0.7f, 84, 26 }, { kWild_Badger, kWalks, 7, 2, kLand | kWoods, 1.1f, 60, 18 },
      { kWild_Cat, kWalks, 15, 3, kTown, 2.0f, 0, 20 }, { kWild_Dog, kWalks, 15, 1, kTown, 2.0f, 0, 32 }, { kWild_Ermine, kWalks, 8, 1, kLand | kPeak, 1.1f, 60, 52 },
      { kWild_Robin, kHops, 13, 1, kLand | kWoods | kTown, 1.6f, 48, 30 }, { kWild_Bluetit, kHops, 15, 1, kLand | kWoods | kTown, 1.2f, 48, 30 }, { kWild_Sparrow, kHops, 15, 1, kTown | kLand, 1.4f, 44, 30 },
      { kWild_Blackbird, kHops, 7, 1, kLand | kWoods, 1.1f, 52, 30 }, { kWild_Crow, kHops, 12, 1, kLand | kTown | kPeak, 1.2f, 66, 30 }, { kWild_Pheasant, kWalks, 4, 1, kLand, 0.9f, 62, 24 },
      { kWild_Snail, kWalks, 7, 3, kLand | kWoods, 0.4f, 0, 1.2f }, { kWild_Stork, kHops, 3, 1, kShore, 1.4f, 78, 14 }, { kWild_Heron, kHops, 15, 1, kShore, 1.6f, 82, 12 },
      { kWild_Duck, kSwims, 15, 3, kShore, 2.0f, 60, 11 }, { kWild_Drake, kSwims, 15, 3, kShore, 2.0f, 60, 11 }, { kWild_Swan, kSwims, 15, 3, kShore, 1.2f, 34, 9 },
      { kWild_Owl, kCrosses, 15, 2, kLand | kWoods, 0.5f, 0, 62 }, { kWild_Bat, kCrosses, 7, 2, kLand | kWoods | kTown | kPeak, 0.9f, 0, 70 }, { kWild_Gull, kCrosses, 15, 1, kShore, 0.8f, 0, 48 },
    };
    *count = sizeof(kKinds) / sizeof(*kKinds);
    return kKinds;
  }
  struct Beast { const Kind *kind; float x, y, h, tx, ty, wait, step; int pose; bool goes, flees, flies, flip; uint32_t id; };
  float Chance() { wild_seed_ ^= wild_seed_ << 13, wild_seed_ ^= wild_seed_ >> 17, wild_seed_ ^= wild_seed_ << 5; return (wild_seed_ & 0xffffff) / 16777216.0f; }
  // Level and dry ground without anything on it
  bool Open(float x, float y, float level) const {
    float top;
    if (Edge(x, y) < 12 || std::fabs(terrain_->GroundAt(x, y) - level) > 3) return false;
    for (int k = 0; k < 5; k++) {
      const float px = x + (k == 1 ? -8 : k == 2 ? 8 : 0), py = y + (k == 3 ? -7 : k == 4 ? 4 : 0);
      if (terrain_->TopAt(px, py, &top) || terrain_->WaterAt(px, py) || std::fabs(terrain_->GroundAt(px, py) - level) > 5) return false;
    }
    return true;
  }
  bool Wet(float x, float y) const { return Edge(x, y) > 12 && terrain_->WaterAt(x, y) && terrain_->WaterAt(x - 14, y) && terrain_->WaterAt(x + 14, y) && terrain_->WaterAt(x, y - 9) && terrain_->WaterAt(x, y + 7); }
  bool Near(float x, float y) const { for (int k = 0; k < 8; k++) if (terrain_->WaterAt(x + 22 * std::cos(k * 0.785f), y + 22 * std::sin(k * 0.785f))) return true; return false; }
  static bool InPicture(const Mat4 &vp, const Vec3 &p, float more) {
    const float w = vp.m[3] * p.x + vp.m[7] * p.y + vp.m[11] * p.z + vp.m[15], x = vp.m[0] * p.x + vp.m[4] * p.y + vp.m[8] * p.z + vp.m[12], y = vp.m[1] * p.x + vp.m[5] * p.y + vp.m[9] * p.z + vp.m[13];
    return w > 0 && std::fabs(x) < w * more && std::fabs(y) < w * more;
  }
  void Paint(const Vec3 &p, const WildArt &a, int frame, bool flip, float alpha) {
    const uint8_t *row = a.points + frame * a.w * a.h;
    for (int y = 0; y < a.h; y++, row += a.w)
      for (int x = 0, e; x < a.w; x = e) {
        for (e = x + 1; e < a.w && row[e] == row[x];) e++;
        if (!row[x]) continue;
        const uint32_t c = a.colours[row[x]];
        const int u0 = flip ? a.w - e - a.w / 2 : x - a.w / 2;
        Box(solid_, p, u0, a.h - 1 - y, u0 + e - x, a.h - y, { (c >> 16) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f }, alpha);
      }
  }
  void Come(const Vec3 &middle, const Mat4 &vp, bool anywhere) {  // one more, out of sight
    int count, season = 0;
    const Kind *kinds = Kinds(&count);
    for (int k = 1; k < 4; k++) if (nature_.season[k] > nature_.season[season]) season = k;
    if (nature_.season[season] <= 0) season = 1;
    const bool bad = nature_.rain > 0.3f || nature_.flakes > 0.8f;
    const int hour = evening_ > 0.5f ? kNight : kDay, here = mood_ == kHd2dMood_Village ? kTown : mood_ == kHd2dMood_WoodsClear || mood_ == kHd2dMood_GroveClear ? kWoods : mood_ == kHd2dMood_Peak ? kPeak : kLand;
    for (int tries = 0; tries < 16; tries++) {
      const float x = middle.x + (anywhere ? 380 : 560) * (Chance() - 0.5f), y = middle.z - middle.y / kStretch + (anywhere ? 280 : 420) * (Chance() - 0.55f);
      const Vec3 p = Spot(x, y, 0);
      const float dx = x - link_.x, dy = y - link_y_;
      if (anywhere ? dx * dx + dy * dy < 70 * 70 : InPicture(vp, p, 1.15f)) continue;
      const bool wet = Wet(x, y), dry = !wet && Open(x, y, terrain_->GroundAt(x, y)), shore = dry && Near(x, y);
      if (!wet && !dry) continue;
      float sum = 0, had[32];
      std::fill(had, had + 32, 1.0f);
      auto may = [&](const Kind &k) {
        if (!(k.seasons >> season & 1) || !(k.hours & hour) || (bad && k.way != kSwims && k.art != kWild_Snail) || (k.art == kWild_Snail && nature_.rain < 0.1f)) return 0.0f;
        if (k.way == kSwims) return wet ? k.often : 0.0f;
        if (k.way == kCrosses) return anywhere || (k.places == kShore ? !wet && !shore : !(k.places & here)) ? 0.0f : k.often;
        return dry && (k.places == kShore ? shore && here != kPeak : (k.places & here) != 0) ? k.often : 0.0f;
      };
      for (int k = 0; k < count; k++) sum += may(kinds[k]);
      for (const Beast &b : beasts_)  // rather another one
        for (int k = 0; k < count; k++) if (b.kind == &kinds[k] && had[k] == 1) sum -= may(kinds[k]) * 0.8f, had[k] = 0.2f;
      float r = Chance() * sum;
      for (int k = 0; k < count && sum > 0; k++)
        if ((r -= may(kinds[k]) * had[k]) < 0) {
          Beast b{ &kinds[k], x, y, 0, x, y, 1 + 3 * Chance(), 0, 0, false, false, false, Chance() < 0.5f, wild_seed_ };
          if (b.kind->way == kCrosses) b.flies = b.flees = true, b.h = b.kind->art == kWild_Bat ? 26 : 44, b.flip = dx < 0;
          beasts_.push_back(b);
          return;
        }
    }
  }
  void Beasts(const Hd2dScene &s, const Mat4 &vp, float dt, bool fresh, int most) {
    const float mx = s.focus_x - walk_x_, my = s.focus_y - walk_y_;
    walk_x_ = s.focus_x, walk_y_ = s.focus_y;
    hurry_ += (std::min(std::sqrt(mx * mx + my * my) / std::max(dt, 0.005f) / 80, 1.5f) - hurry_) * std::min(dt * 5, 1.0f);  // who stands still may be looked at
    if (fresh) for (int k = 0; k < most - 2; k++) Come(at_, vp, true);
    if ((come_ -= dt) < 0 && (int)beasts_.size() < most) come_ = 0.7f + 1.6f * Chance(), Come(at_, vp, false);
    for (Beast &b : beasts_) {
      const Kind &k = *b.kind;
      const WildArt &a = kWildArt[k.art];
      const float dx = b.x - link_.x, dy = b.y - link_y_, far = std::sqrt(dx * dx + dy * dy);
      const bool bird = k.way == kHops || k.way == kSwims || k.art == kWild_Pheasant;
      if (!b.flees && k.shy > 0 && far < k.shy * (0.38f + 0.72f * std::min(hurry_, 1.0f))) {
        b.flees = b.goes = true, b.flies = bird && a.flies && k.art != kWild_Swan, b.flip = dx > 0;
        const float n = 1 / std::max(far, 1.0f);
        b.tx = dx * n, b.ty = dy * n * 0.6f;
        if (std::fabs(b.tx) < 0.5f) b.tx = b.tx < 0 ? -0.6f : 0.6f;
      }
      if (b.flies) {
        const float way = b.flip ? 1.0f : -1.0f, v = k.way == kCrosses ? k.speed : 84;
        b.x += way * v * dt, b.y += (k.way == kCrosses ? 14 * std::sin(time_ * (k.art == kWild_Bat ? 3.1f : 0.7f) + b.id) : b.ty * 40) * dt;
        if (k.way != kCrosses) b.h = std::min(b.h + 46 * dt, 90.0f);
        b.step += dt * (k.art == kWild_Bat ? 15 : k.art == kWild_Owl || k.art == kWild_Gull || a.w > 22 ? 6 : 12);
      } else if (b.goes) {
        float gx = b.flees ? b.tx : b.tx - b.x, gy = b.flees ? b.ty : b.ty - b.y;
        const float left = std::max(std::sqrt(gx * gx + gy * gy), 0.01f), v = b.flees ? std::max(k.speed * 2.4f, k.way == kSwims ? 26.0f : 70.0f) : k.speed;
        const float nx = b.x + gx / left * v * dt, ny = b.y + gy / left * v * dt;
        const bool free = k.way == kSwims ? Wet(nx, ny) : Open(nx, ny, terrain_->GroundAt(b.x, b.y));
        if (free) b.x = nx, b.y = ny, b.flip = gx > 0.2f ? true : gx < -0.2f ? false : b.flip;
        else if (b.flees) {  // round the corner, or it has to give up
          std::swap(b.tx, b.ty);
          if (Chance() < 0.5f) b.tx = -b.tx; else b.ty = -b.ty;
          if ((b.wait -= 0.4f) < -6) b.flees = b.goes = false, b.wait = 1;
        } else b.goes = false, b.wait = 0.5f + Chance();
        b.step += dt * std::min(v / (a.w > 24 ? 4.5f : 3.6f), 13.0f);
        if (!b.flees && left < 2) b.goes = false, b.wait = k.way == kHops ? 0.6f + 2 * Chance() : 1.5f + 4.5f * Chance(), b.pose = (int)(Chance() * a.idles);
        if (b.flees && far > 190) b.flees = b.goes = false, b.wait = 2;
      } else if ((b.wait -= dt) < 0) {
        if (k.art == kWild_Dog && far < 130 && far > 34) b.tx = link_.x + (dx > 0 ? 24 : -24), b.ty = link_y_ + 6 * (Chance() - 0.5f), b.goes = true;  // he likes company
        else if (Chance() < (k.way == kSwims ? 0.75f : 0.5f)) {
          const float reach = k.way == kHops ? 16 : 60, turn = Chance() * 6.28f;
          b.tx = b.x + reach * (0.4f + 0.6f * Chance()) * std::cos(turn), b.ty = b.y + reach * 0.6f * Chance() * std::sin(turn), b.goes = true;
        } else b.pose = (int)(Chance() * a.idles), b.wait = 0.8f + (k.way == kHops ? 1.2f : 3.0f) * Chance();
      }
      const float g = terrain_->GroundAt(b.x, b.y), alpha = strength_ * std::min(std::max(Edge(b.x, b.y) / 14, 0.0f), 1.0f);
      const float hop = k.way == kHops && b.goes && !b.flies ? 2.2f * std::fabs(std::sin(b.step * 1.5f)) : 0;
      const Vec3 p{ b.x, (g + 0.7f + b.h + hop) * kStretch, b.y + g };
      if (!InPicture(vp, p, 1.35f)) continue;
      const Vec3 low = Spot(b.x, b.y, 0.6f);
      const int half = std::max(a.w / 3 - (int)(b.h / 14), 2);
      if (k.way != kSwims || b.flies) Box(solid_, low, -half, 0, half, 1, { 0.03f, 0.06f, 0.08f }, 0.36f * alpha), Box(solid_, low, -half + 1, -1, half - 1, 0, { 0.03f, 0.06f, 0.08f }, 0.30f * alpha);
      else Box(solid_, low, -a.w / 2 + 2, -1, a.w / 2 - 2, 0, { 0.75f, 0.88f, 0.98f }, 0.45f * alpha);  // the line of the water around it
      const int frame = b.flies ? a.fly[(int)b.step % std::max<int>(a.flies, 1)] : b.goes ? a.move[(int)b.step % a.moves] : a.idle[b.pose % a.idles];
      Paint(p, a, frame, b.flip, alpha);
      if ((call_ -= dt / std::max<size_t>(beasts_.size(), 1)) < 0 && InPicture(vp, p, 1)) call_ = 7 + 12 * Chance();
    }
    beasts_.erase(std::remove_if(beasts_.begin(), beasts_.end(), [&](const Beast &b) {
      const float dx = b.x - at_.x, dy = b.y + terrain_->GroundAt(b.x, b.y) - at_.z;
      const bool gone = nature_.season[0] + nature_.season[1] + nature_.season[2] + nature_.season[3] > 0.9f && [&] { for (int k = 0; k < 4; k++) if (nature_.season[k] > 0.05f && (b.kind->seasons >> k & 1)) return false; return true; }();
      if (gone && !InPicture(vp, Spot(b.x, b.y, b.h), 1.1f)) return true;
      return dx * dx + dy * dy > 520 * 520 || Edge(b.x, b.y) < 0 || (b.flees && !InPicture(vp, Spot(b.x, b.y, b.h), 1.3f) && dx * dx + dy * dy > 200 * 200);
    }), beasts_.end());
  }
  void Flakes(int count) {
    const float wind = nature_.wind, storm = std::max(nature_.flakes - 0.6f, 0.0f) * 2.5f;
    for (int i = 0; i < count; i++) {
      const float kFall = (6 + 3 * Noise(i, 701)) / (1 + storm), t = time_ / 6 / (0.8f + 0.5f * Noise(i, 701)) + Noise(i, 702);
      const uint32_t turn = (uint32_t)std::floor(t);
      const float part = t - turn, left = (1 - part) * kFall, own = 6.28f * Noise(i, turn + 703);
      float x, y;
      Place(i + 7000, turn, &x, &y);
      x += 7 * std::sin(left * 1.1f + own) - (6 + 40 * std::fabs(wind)) * left * (wind < 0 ? -1 : 1), y += 4 * std::sin(left * 0.8f + own);
      const Vec3 p = Spot(x, y, 0.7f + 115 * (1 - part));
      const float a = Clear(x, y, p) * std::min(std::min(part * 8, (1 - part) * 14), 1.0f);
      const int size = 1 + (i % 3 != 0);
      Box(solid_, p, 0, 0, size, size, { 0.94f, 0.97f, 1.0f }, 0.95f * a);
      if (i % 9 == 0) Box(solid_, p, -1, 0, 3, 1, { 0.84f, 0.91f, 1.0f }, 0.8f * a), Box(solid_, p, 0, -1, 1, 3, { 0.84f, 0.91f, 1.0f }, 0.8f * a);
    }
  }
  void Prints(float dt) {  // Link's feet in the snow. New snow covers them
    const float dx = link_.x - print_x_, dy = link_y_ - print_y_, d = std::sqrt(dx * dx + dy * dy), stay = 26 / (1 + 1.6f * nature_.flakes);
    if (d > 40) print_x_ = link_.x, print_y_ = link_y_;
    else if (d > 7.5f) {
      print_left_ = !print_left_;
      const float side = print_left_ ? 2.6f : -2.6f, x = link_.x - dy / d * side, y = link_y_ - 2 + dx / d * side * 0.7f;
      if (Open(x, y, terrain_->GroundAt(x, y))) prints_.push_back({ x, y, time_ });
      print_x_ = link_.x, print_y_ = link_y_;
    }
    prints_.erase(std::remove_if(prints_.begin(), prints_.end(), [&](const Step &f) { return time_ - f.at > stay || time_ < f.at; }), prints_.end());
    for (const Step &f : prints_) {
      const float a = strength_ * std::min((1 - (time_ - f.at) / stay) * 1.6f, 1.0f);
      const Vec3 p = Spot(f.x, f.y, 0.9f);
      Box(solid_, p, -1, 0, 2, 2, { 0.42f, 0.52f, 0.70f }, 0.60f * a), Box(solid_, p, -1, -1, 2, 0, { 1.0f, 1.0f, 1.0f }, 0.55f * a);
    }
  }
  Nature nature_;
  float evening_ = 0, wild_of_ = -1, wild_full_ = 1, walk_x_ = 0, walk_y_ = 0, hurry_ = 0, come_ = 0, call_ = 6, print_x_ = 0, print_y_ = 0;
  bool print_left_ = false, had_ = false;
  uint32_t wild_seed_ = 2463534242u;
  std::vector<Beast> beasts_;
  std::vector<Step> prints_;
