#!/usr/bin/env python3
"""Turns the animals of Living World (MIT, see LICENSE) into hd2d/wildlife_art.h."""
import json, os
from PIL import Image
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../..'); art = root + '/third_party/livingworld/life/'
poses = json.load(open(art + 'poses.json'))
# how it moves, what it does when it stands, how it flies
use = {
  'fox': ('walk', 'stand sit sniff alert', ''), 'hare': ('run', 'sit up eat wash', ''), 'whitehare': ('run', 'sit up eat wash', ''), 'hedgehog': ('walk', 'sniff dig half', ''),
  'squirrel': ('run', 'sit eat dig alert', ''), 'doe': ('walk', 'stand graze chew alert', ''), 'stag': ('walk', 'stand face graze bell', ''), 'fawn': ('walk', 'stand', ''),
  'badger': ('walk', 'stand root dig sit', ''), 'cat': ('walk', 'sit lick stretch face sleep', ''), 'dog': ('trot', 'stand wag sniff', ''),
  'robin': ('hop', 'stand look peck sing', 'fly'), 'bluetit': ('hop', 'stand look peck sing', 'fly'), 'sparrow': ('hop', 'stand look peck puff', 'fly'), 'blackbird': ('hop', 'stand look peck sing', 'fly'), 'crow': ('hop', 'stand look peck sing', 'fly'),
  'pheasant': ('walk', 'stand peck', 'burst'), 'ermine': ('run', 'up face sniff flat', ''), 'stork': ('stand', 'stand one clap', 'fly'), 'heron': ('stand', 'stand hunch stalk strike', 'fly'),
  'duck': ('swim', 'swim look preen', 'fly'), 'drake': ('swim', 'swim dabble shake', 'fly'), 'swan': ('swim', 'swim dip proud', 'rise'), 'snail': ('crawl', 'crawl hide', ''),
  'owl': ('fly', 'perch', 'fly'), 'bat': ('fly', 'hang', 'fly'), 'gull': ('walk', 'stand cry preen', 'fly'),
}
o = ['// Made by third_party/livingworld/make_art.py from the pictures of Living World by Lejiww (MIT, see third_party/livingworld). Do not edit.', '#pragma once', '#include <cstdint>', 'namespace hd2d {',
     'struct WildArt { uint8_t w, h, moves, idles, flies, move[4], idle[8], fly[4]; const uint8_t *points; const uint32_t *colours; };', 'enum { ' + ', '.join('kWild_' + n.capitalize() for n in use) + ', kWilds };']
table = []
for n, (m, i, f) in use.items():
  p = poses[n]; w, h = p['w'], p['h']; im = Image.open(art + n + '.png').convert('RGBA'); cols = im.width // w; colours = {}; pts = []
  move, idle, fly = p['poses'][m][:4], [k for x in i.split() for k in p['poses'][x]][:8], p['poses'][f][:4] if f else []
  used = sorted(set(move + idle + fly))
  for k in used:
    for y in range(h):
      for x in range(w):
        r, g, b, a = im.getpixel((k % cols * w + x, k // cols * h + y)); pts.append(0 if a < 128 else colours.setdefault((r, g, b), len(colours) + 1))
  at = lambda l, size: '{ ' + ', '.join(str(used.index(k)) for k in l) + ' }' if l else '{ 0 }'
  o.append(f'static const uint8_t kPoints_{n}[] = {{ {",".join(map(str, pts))} }};')
  o.append(f'static const uint32_t kColours_{n}[] = {{ 0, {", ".join("0x%02x%02x%02x" % c for c in colours)} }};')
  table.append(f'  {{ {w}, {h}, {len(move)}, {len(idle)}, {len(fly)}, {at(move, 4)}, {at(idle, 8)}, {at(fly, 4)}, kPoints_{n}, kColours_{n} }},')
o += ['static const WildArt kWildArt[kWilds] = {'] + table + ['};', '}  // namespace hd2d', '']
open(root + '/hd2d/wildlife_art.h', 'w').write('\n'.join(o))
