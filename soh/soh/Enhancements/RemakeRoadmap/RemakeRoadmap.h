#pragma once

// Every roadmap feature is opt-in through CVars; preset 0 restores vanilla values.
void RemakeRoadmap_ApplyPreset(int preset); // 0 Vanilla, 1 Aman (Safe), 2 Remake, 3 Custom (label only)
void RemakeRoadmap_RestoreDefaults();
void RemakeRoadmap_RestoreSprintDefaults();
void RemakeRoadmap_ApplyClipSprint();
void RemakeRoadmap_ApplyPerformancePreset(int preset); // 0 Hemat, 1 Seimbang, 2 Kualitas
void RemakeRoadmap_SaveProfile(int slot);
void RemakeRoadmap_LoadProfile(int slot);
bool RemakeRoadmap_ProfileSaved(int slot);

extern "C" void RemakeHud_Draw();
extern "C" void RemakeCombat_Draw();
