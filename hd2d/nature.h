// The seasons and the weather outside. The rules follow Living World by Lejiww (MIT, see third_party/livingworld).
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
void Hd2dNature_Set(int what, int v);     // 0 season: 0 none, 1 to 4 always that one, 5 they change. 1 weather: 0 none, 1 calm, 2 lively, 10 + k that one now. 2 animals
int Hd2dNature_Get(int what);             // 0 to 2 as above
float Hd2dNature_Rain(void);              // how much of it one hears here, 0 to 1
float Hd2dNature_Wind(void);
float Hd2dNature_Warm(void);              // 0 in winter: no bird sings, no cricket
int Hd2dNature_Thunder(void);             // 1 once, when it is to be heard
#ifdef __cplusplus
}
namespace hd2d {
struct Nature {
  float season[4] = {};      // spring, summer, autumn, winter: how much of each, all 0: the land as it is drawn
  float snow = 0;            // that lies on the land
  float rain = 0, flakes = 0, fog = 0, cloud = 0, wind = 0;
  float light[3] = { 1, 1, 1 }, colour = 1;
  float flash = 0;           // lightning
  bool animals = false, any = false;
};
// outside: in the open of the light world, where there are seasons. at_once: nobody saw what was before
const Nature &NatureRun(float dt, float hour, bool outside, bool at_once);
}
#endif
