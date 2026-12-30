// The seasons and the weather outside, see nature.h.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include "hd2d/nature.h"

namespace hd2d {
namespace {
enum { kClear, kCloudy, kRain, kStorm, kSnow, kFog, kBlizzard, kWeathers };
struct Look { float cover, wind, rain, snow, fog, light, colour; };
const Look kLooks[kWeathers] = {
  { 0.22f, 0.15f, 0, 0, 0, 1, 1 }, { 0.72f, 0.3f, 0, 0, 0, 0.94f, 0.92f }, { 1, 0.4f, 0.6f, 0, 0.08f, 0.84f, 0.84f }, { 1, 0.9f, 1, 0, 0.12f, 0.72f, 0.76f },
  { 1, 0.2f, 0, 0.6f, 0.10f, 0.94f, 0.88f }, { 0.5f, 0.05f, 0, 0, 0.6f, 0.95f, 0.86f }, { 1, 1, 0, 1, 0.3f, 0.86f, 0.72f },
};
const char kFile[] = "saves/hd2d_season.txt";
const float kTurn = 1500, kHour = 100, kBlend = 14;  // seconds: a season, how long a weather lasts at least, from one to the next
int g_choice = 0, g_weather = 0, g_animals = 0;
float g_passed = 0, g_left = 20, g_blend = 1, g_place = 0, g_cover = 0, g_flash = 0, g_to_flash = 20, g_to_thunder = -1, g_since = 0, g_gust = 0, g_way = 1;
int g_force = -1, g_now = kClear, g_was = kClear, g_shown = 0, g_thunder = 0;
bool g_read = false;
Nature g_n;

float Random() { static uint32_t s = (uint32_t)time(nullptr) | 1; s ^= s << 13, s ^= s >> 17, s ^= s << 5; return (s & 0xffffff) / 16777216.0f; }
float Mix(float a, float b, float t) { return a + (b - a) * t; }

void Read() {
  g_read = true;
  const time_t now = time(nullptr);
  const int month = localtime(&now)->tm_mon;  // it begins with the one outside
  g_passed = kTurn * (month < 2 || month > 10 ? 3 : (month - 2) / 3);
  if (getenv("HD2D_DEV")) return;  // checks have nothing to do with what was played
  if (FILE *f = fopen(kFile, "r")) {
    float p;
    if (fscanf(f, "%f", &p) == 1 && p >= 0 && p < 4 * kTurn) g_passed = p;
    fclose(f);
  }
}
void Write() { if (getenv("HD2D_DEV")) return; if (FILE *f = fopen(kFile, "w")) fprintf(f, "%.1f\n", g_passed), fclose(f); }
int Season() { return g_choice == 5 ? std::min((int)(g_passed / kTurn), 3) + 1 : g_choice; }

int Pick(int season, float hour) {  // clear, cloudy, rain, storm, snow, fog, blizzard
  static const float kMorning[4][kWeathers] = { { .30f, .25f, .15f, 0, 0, .30f, 0 }, { .65f, .20f, .08f, .05f, 0, .02f, 0 }, { .20f, .25f, .15f, 0, 0, .40f, 0 }, { .25f, .25f, 0, 0, .32f, .15f, .03f } };
  static const float kDay[4][kWeathers] = { { .45f, .27f, .22f, .03f, 0, .03f, 0 }, { .55f, .17f, .10f, .18f, 0, 0, 0 }, { .30f, .32f, .26f, .06f, 0, .06f, 0 }, { .28f, .24f, 0, 0, .36f, .04f, .08f } };
  const float *row = (hour >= 4 && hour < 10 ? kMorning : kDay)[std::max(season, 1) - 1];
  float sum = 0, chance[kWeathers];
  for (int k = 0; k < kWeathers; k++) sum += chance[k] = row[k] * (k == g_now ? 0.35f : 1) * (k == kClear && g_weather > 1 ? 0.5f : 1) * ((k == kStorm || k == kBlizzard) && g_weather < 2 ? 0.0f : 1);
  float r = Random() * sum;
  for (int k = 0; k < kWeathers; k++) if ((r -= chance[k]) < 0) return k;
  return kClear;
}
void Become(int k, bool at_once) {
  if (k == g_now && !at_once) return;
  if (Random() < 0.33f) g_way = -g_way;
  g_was = at_once ? k : g_now, g_now = k, g_blend = at_once ? 1 : 0, g_left = kHour * (0.8f + Random() * (g_weather > 1 ? 0.8f : 1.8f));
}
}  // namespace

const Nature &NatureRun(float dt, float hour, bool outside, bool at_once) {
  if (!g_read) Read();
  dt = std::min(dt, 0.1f);
  if (g_choice == 5 && outside) {
    g_passed = std::fmod(g_passed + dt, 4 * kTurn);
    if ((g_since += dt) > 20) g_since = 0, Write();
  }
  const int season = Season();
  if (season != g_shown) {
    const bool first = !g_shown || g_choice != 5;
    if (g_weather && g_force < 0) Become(season == 4 && first ? kSnow : Pick(season, hour), first);
    if (first) g_cover = season == 4 ? 0.75f : 0;
    g_shown = season;
  }
  g_place = at_once ? (outside ? 1.0f : 0.0f) : std::min(std::max(g_place + (outside ? dt : -dt) / 0.8f, 0.0f), 1.0f);
  for (int k = 0; k < 4; k++) {
    float &s = g_n.season[k];
    const float to = season == k + 1 ? 1.0f : 0.0f;
    s = at_once || g_choice != 5 ? to : s + std::min(std::max(to - s, -dt / 10), dt / 10);  // before one's eyes, but slowly
  }
  if (g_force >= 0) { if (g_now != g_force) Become(g_force, true); }
  else if (g_weather && outside && (g_left -= dt) < 0) Become(Pick(season, hour), false), g_left = std::max(g_left, 60.0f);
  if (!g_weather) g_now = g_was = kClear, g_blend = 1;
  g_blend = std::min(g_blend + dt / kBlend, 1.0f);
  // The clouds come before the rain and go after it.
  const Look &a = kLooks[g_was], &b = kLooks[g_now];
  const bool more = b.rain + b.snow > a.rain + a.snow + 0.01f, less = b.rain + b.snow < a.rain + a.snow - 0.01f;
  const float sky = more ? std::min(g_blend * 2, 1.0f) : less ? std::max(g_blend * 2 - 1, 0.0f) : g_blend, fall = more ? std::max(g_blend * 2 - 1, 0.0f) : less ? std::min(g_blend * 2, 1.0f) : g_blend;
  const float on = g_weather ? g_place : 0;
  g_gust += dt;
  g_n.cloud = Mix(a.cover, b.cover, sky) * on, g_n.fog = Mix(a.fog, b.fog, g_blend) * on;
  g_n.rain = Mix(a.rain, b.rain, fall) * on, g_n.flakes = Mix(a.snow, b.snow, fall) * on;
  g_n.wind = g_way * Mix(a.wind, b.wind, g_blend) * on * (0.75f + 0.25f * std::sin(g_gust * 0.9f) * std::sin(g_gust * 0.31f + 1));
  // Snow grows while it falls. In winter some always lies, in the spring it goes.
  const float lies = season == 4 ? 0.62f : 0;
  if (g_n.flakes > 0.2f) g_cover = std::min(g_cover + dt * g_n.flakes / 90, 1.0f);
  else g_cover = g_cover > lies ? std::max(g_cover - dt / (season == 4 ? 400 : 25), lies) : std::min(g_cover + dt / 40, lies);
  g_n.snow = season ? g_cover * g_place : 0;
  const float *s = g_n.season, dull = 1 - (1 - Mix(a.light, b.light, sky)) * on;
  g_n.light[0] = dull * (1 + g_place * (0.04f * s[1] + 0.03f * s[2] - 0.05f * s[3])), g_n.light[1] = dull * (1 + g_place * (0.02f * s[0] + 0.01f * s[1] - 0.02f * s[2]));
  g_n.light[2] = dull * (1 + g_place * (-0.06f * s[1] - 0.05f * s[2] + 0.05f * s[3])), g_n.colour = (1 - (1 - Mix(a.colour, b.colour, sky)) * on) * (1 - 0.10f * s[3] * g_place);
  for (float &v : g_n.season) if (!g_place) v = 0;
  // Lightning, and later its thunder
  g_flash = std::max(g_flash - dt * 2.6f, 0.0f);
  if (g_now == kStorm && g_blend > 0.7f && on > 0.9f && (g_to_flash -= dt) < 0) g_flash = 0.5f + 0.5f * Random(), g_to_flash = 9 + 16 * Random(), g_to_thunder = 0.4f + (1 - g_flash) * 3.5f;
  if (g_to_thunder > 0 && (g_to_thunder -= dt) <= 0) g_thunder = 1;
  g_n.flash = g_flash * on;
  g_n.animals = g_animals && outside;
  g_n.any = (season || g_weather || g_animals) && (g_place > 0 || outside);
  return g_n;
}
}  // namespace hd2d

using namespace hd2d;
extern "C" void Hd2dNature_Set(int what, int v) {
  if (what == 0) g_choice = v;
  else if (what == 1 && v < 10) { if (v && !g_weather) g_left = 5; g_weather = v, g_force = -1; }
  else if (what == 1) g_weather = 1, g_force = std::min(v - 10, (int)kBlizzard);  // for tests
  else if (what == 2) g_animals = v;
}
extern "C" int Hd2dNature_Get(int what) { return what == 0 ? g_choice : what == 1 ? g_weather : g_animals; }
extern "C" float Hd2dNature_Rain(void) { return g_n.rain; }
extern "C" float Hd2dNature_Wind(void) { return std::fabs(g_n.wind); }
extern "C" float Hd2dNature_Warm(void) { return g_choice ? 1 - g_n.season[3] : 1; }
extern "C" int Hd2dNature_Thunder(void) { const int t = g_thunder; g_thunder = 0; return t; }
