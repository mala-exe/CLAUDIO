#!/usr/bin/env python3
"""Builds Banks/Dark Trap Vol 1.zip: 30 dark sounds (10 pads, 10 keys, 10 strings) in .velvet v2 format."""
import json, zipfile, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
BASE = dict(formatVersion=2, posA=41, posB=60, detuneA=8, detuneB=6, levelA=-3, levelB=-7, semitonesB=0, sub=-60, noise=-60, glide=0,
            reso=0.2, drive=0.1, decay=0.5, sustain=0.85, lfoRate="1/2", lfoDepth=0.12, lfoPhase=0,
            chorus=False, delay=False, reverb=True, dirt=False, lofi=False, tone=0.5, space=0.45, movement=0.3, dirtMacro=0.2)
S = []
def add(cat, name, character, a, b, cut, att, rel, fx="R", **kw):
    d = dict(BASE, name=name, category=cat, character=character, oscA=a, oscB=b, cutoffHz=cut, attack=att, release=rel,
             chorus="C" in fx, delay="D" in fx, reverb="R" in fx, dirt="X" in fx, lofi="L" in fx)
    d.update(kw); S.append(d)
# ---- Pads
P = "Pad"
add(P, "Black Mirror", "dark, wide", "Saw", "Hollow", 650, 1.0, 3.5, "CR", detuneA=12, lfoDepth=.2)
add(P, "Smoked Glass", "glassy, dark", "Glass", "Saw", 1100, .9, 3.8, "CR", levelB=-10)
add(P, "Night Drive Pad", "moody", "Saw", "Pulse25", 1300, .5, 2.4, "CDR", detuneA=14, lfoRate="1/4", lfoDepth=.18)
add(P, "Cold Basement", "cold, hollow", "Hollow", "Sine", 500, 1.2, 4.0, "R", semitonesB=-12, levelB=-5)
add(P, "Velvet Fog", "foggy", "Air", "Saw", 800, 1.4, 4.5, "RL", noise=-34, levelB=-9)
add(P, "Ash Choir Pad", "haunting", "VoxO", "Saw", 1100, 1.1, 4.0, "CR", levelB=-9)
add(P, "Dim Horizon", "slow, soft", "Tri", "Saw", 900, 1.5, 4.2, "CR", detuneA=10)
add(P, "Burnt Violet", "warm, gritty", "Saw", "Square", 1000, .6, 2.6, "CRX", drive=.3, levelB=-10)
add(P, "Rain On Concrete", "wet, lo-fi", "Tri", "Air", 1200, .8, 3.0, "LR", noise=-32)
add(P, "Eclipse", "huge, dark", "Saw", "Saw", 600, 1.3, 5.0, "CDR", detuneA=16, detuneB=14, levelB=-4, reso=.3)
# ---- Keys
K = "Keys"
add(K, "Trap Soul Rhodes", "smooth, dark", "Tine", "Sine", 1600, .004, 1.0, "CR", sustain=.35, decay=.9, levelB=-8)
add(K, "Funeral Piano", "somber", "Tine", "Tri", 1200, .004, 1.4, "R", sustain=.3, decay=1.2)
add(K, "Murder Keys", "cold, sharp", "Pulse25", "Tine", 2400, .001, .5, "DR", sustain=.2, decay=.5, levelB=-5)
add(K, "Lullaby Gone Wrong", "eerie", "Tine", "Glass", 1800, .003, 1.2, "RD", sustain=.3, decay=1.0, semitonesB=12, levelB=-12)
add(K, "Midnight Choir Keys", "airy, dark", "Organ", "VoxO", 1500, .02, .8, "R", sustain=.8, decay=.4)
add(K, "Dusty Upright", "dusty", "Tine", "Tri", 1300, .004, .9, "RL", sustain=.3, decay=.8)
add(K, "Neon Graveyard", "bright, cold", "Glass", "Tine", 3000, .002, 1.1, "CDR", sustain=.25, decay=.9)
add(K, "Smoke Clav", "dry", "Pulse25", "Saw", 1700, .001, .15, "X", sustain=0, decay=.2, reverb=False, levelB=-9)
add(K, "Hollow Felt", "muffled", "Hollow", "Sine", 800, .006, .8, "R", sustain=.35, decay=.7)
add(K, "Drill Bells Keys", "icy", "Tine", "Metal", 3400, .001, .9, "DR", sustain=.2, decay=.7, semitonesB=12, levelB=-12)
# ---- Strings (violins etc.)
V = "Strings"
add(V, "Noir Violins", "dark, tense", "Saw", "Saw", 2200, .18, .9, "CR", detuneA=14, detuneB=11, levelB=-4, lfoDepth=.15)
add(V, "Funeral Strings", "slow, sad", "Saw", "Tri", 1500, .5, 1.6, "CR", detuneA=12)
add(V, "Cello Basement", "deep", "Saw", "Hollow", 900, .15, .8, "R", semitonesB=-12, levelB=-5)
add(V, "Horror Tremolo", "shaky", "Saw", "Saw", 2000, .08, .6, "R", detuneB=20, lfoRate="1/16", lfoDepth=.6)
add(V, "Drill Strings Stab", "stab", "Saw", "Pulse25", 2800, .005, .2, "DR", sustain=.2, decay=.25)
add(V, "Sad Violin Solo", "solo, crying", "Saw", "Reed", 2600, .1, .5, "R", detuneA=6, lfoRate="1/8", lfoDepth=.2)
add(V, "Tape Orchestra Dark", "vintage", "Saw", "Tri", 1400, .25, 1.0, "LCR", detuneA=12)
add(V, "Cold Ensemble", "cold, wide", "Saw", "Glass", 2400, .3, 1.2, "CR", levelB=-9)
add(V, "Pizzicato Shadows", "plucked", "Saw", "Tri", 1700, .001, .25, "R", sustain=0, decay=.3)
add(V, "Epic Rise Strings", "cinematic", "Saw", "Saw", 3000, 1.4, 2.0, "CDR", detuneA=15, detuneB=13, levelB=-4, lfoDepth=.2)
assert len({d["name"] for d in S}) == len(S) == 30
out = root / "Banks" / "Dark Trap Vol 1.zip"
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("bank.json", json.dumps(dict(name="Dark Trap Vol 1", formatVersion=2, sounds=len(S),
        license="Made for the VELVET project. Free to use and share. Not yet tuned by ear."), indent=1))
    for d in S: z.writestr(f"presets/{d['category']}/{d['name']}.velvet", json.dumps(d, indent=1))
print(out, len(S))
