#pragma once

#include "Globals.h"
#include "Module.h"
#include "raylib.h"
#include <vector>

class PhysBody;
class PhysicEntity;
class Car;

enum GameState
{
	MENU,
	PLAYING
};

class ModuleGame : public Module
{
public:
	ModuleGame(Application* app, bool start_enabled = true);
	~ModuleGame();
	bool Start();
	update_status PreUpdate();
	update_status Update();
	bool CleanUp();
	void DrawHUD();

	bool IsPlaying() const { return state == PLAYING; }
	void FixedUpdate(float dt);
	void AfterPhysicsStep(float dt);
	void ResetRace();
	void CarImpact(float speed);

private:
	void UpdateCamera(float dt, bool reset = false);
	void LoadRaceAudio();
	void UpdateRaceAudio(float dt);
	void StopRaceAudio();
	void DebugControls();
	void DestroyAllEntities();
	void ClearDebugEntities();
	void LoadRecords();
	void SaveRecords();

	std::vector<PhysicEntity*> entities;
	Texture2D circle = {};
	Texture2D box = {};
	Texture2D rick = {};
	Texture2D car = {};
	Texture2D track = {};
	Texture2D block_track[5][4] = {};
	bool block_track_ready = false;
	bool rotate_camera = false;
	Texture2D portada = {};
	Texture2D nitro_efecto = {};
	uint32 bonus_fx = 0;
	uint32 nitro_fx = 0;
	Sound countdown_fx = {};
	Sound go_fx = {};
	Sound finish_fx = {};
	Sound impact_small = {};
	Sound impact_big = {};
	Music engine = {};
	Music ambience = {};
	Music tire = {};
	unsigned char* loop_data[3] = {};
	float tire_volume = 0.0f;
	int countdown_number = 0;
	float impact_cooldown = 0.0f;
	float pending_impact = 0.0f;
	float engine_pitch = 0.8f;
	PhysBody* walls = NULL;
	PhysBody* walls_inner = NULL;
	Car* player = NULL;
	GameState state = MENU;

	bool race_started = false;
	bool race_finished = false;
	bool practice = false;
	bool new_record = false;
	bool record_saved = true;
	float countdown = 3.0f;
	float race_time = 0.0f;
	float lap_start_time = 0.0f;
	float last_lap_time = 0.0f;
	float best_time = 0.0f;
	float best_lap = 0.0f;
	float race_best_lap = 0.0f;
	int current_lap = 0;
	int total_laps = 2;
	int next_checkpoint = 0;
	Vector2 previous_position = {};
	Vector2 ray = {};
	bool ray_on = false;
};
