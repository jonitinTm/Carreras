#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModulePhysics.h"

#include <cmath>
#include <fstream>
#include <string>


//El circuito y las paredes usan la misma escala
const int TRACK_SCALE = 6;
const int BLOCK_SIZE = 16;
const int CHUNK_SIZE = 128;

//mapa
static const int map_border[] = {
	170, 29,   170, 156,   70, 157,   70, 442,   191, 442,   191, 363,
	270, 362,  271, 382,   292, 382,  293, 404,  315, 404,   316, 427,
	336, 427,  337, 446,   358, 446,  359, 464,  468, 464,   468, 351,
	439, 351,  438, 331,   413, 331,  412, 310,  394, 309,   394, 288,
	351, 287,  352, 282,   468, 282,  468, 143,  401, 143,   400, 110,
	315, 110,  315, 135,   303, 136,  302, 29
};


static const int map_inner[] = {
	233, 89,   233, 161,   223, 162,   224, 242,   268, 242,   315, 195,
	359, 196,   360, 206,   381, 206,   382, 214,   402, 214,   402, 225,
	309, 225,   295, 239,   295, 288,   400, 393,   400, 396,   393, 403,
	383, 405,   223, 245,   141, 246,   141, 382,   130, 382,   130, 226,
	170, 226,   171, 211,   220, 210,   220, 158,   230, 157,   230, 89
};


//Puntos del circuito en las coordenadas de la imagen, antes de escalarla
struct Checkpoint
{
	Vector2 a;
	Vector2 b;
	int direction;
};

//La direccion es positiva si el coche avanza hacia la derecha o abajo
static const Checkpoint checkpoints[] = {
	{{170, 100}, {233, 100}, -1},
	{{233, 125}, {303, 125}, 1},
	{{337, 110}, {337, 196}, 1},
	{{402, 212}, {468, 212}, 1},
	{{330, 225}, {330, 282}, -1},
	{{352, 345}, {439, 345}, 1},
	{{293, 383}, {361, 383}, -1},
	{{225, 245}, {225, 362}, -1},
	{{141, 340}, {191, 340}, 1},
	{{70, 340}, {130, 340}, -1},
	{{70, 254}, {130, 254}, -1} //Meta
};
const int CHECKPOINT_COUNT = sizeof(checkpoints) / sizeof(Checkpoint);

static bool CrossedCheckpoint(Vector2 previous, Vector2 current, const Checkpoint& gate)
{
	bool horizontal = gate.a.y == gate.b.y;
	float old_axis = horizontal ? previous.y : previous.x;
	float new_axis = horizontal ? current.y : current.x;
	float line = horizontal ? gate.a.y : gate.a.x;

	//Solo cuenta si cruza la linea en el sentido correcto
	if ((new_axis - old_axis) * gate.direction <= 0.0f) return false;
	if ((old_axis - line) * gate.direction >= 0.0f ||
		(new_axis - line) * gate.direction < 0.0f) return false;

	float t = (line - old_axis) / (new_axis - old_axis);
	float other = horizontal ? previous.x + (current.x - previous.x) * t :
		previous.y + (current.y - previous.y) * t;
	float first = horizontal ? gate.a.x : gate.a.y;
	float last = horizontal ? gate.b.x : gate.b.y;
	return other >= first && other <= last;
}

static Vector2 CarPosition(PhysBody* body)
{
	b2Vec2 pos = body->body->GetPosition();
	return {pos.x * PIXELS_PER_METER, pos.y * PIXELS_PER_METER};
}

// Base class for everything in the scene that has a physics body
class PhysicEntity
{
protected:

	PhysicEntity(PhysBody* _body)
		: body(_body)
	{

	}

public:
	virtual ~PhysicEntity() = default;

	// Draw the entity at the position of its body
	virtual void Update() = 0;

public:
	PhysBody* body;
};

class Circle : public PhysicEntity
{
public:
	Circle(ModulePhysics* physics, int _x, int _y, Texture2D _texture)
		: PhysicEntity(physics->CreateCircle(_x, _y, 25))
		, texture(_texture)
	{

	}

	void Update() override
	{
		int x, y;
		body->GetPosition(x, y);

		Color tint = WHITE;

		// Box2D positions are the center of the body: draw the texture around its center
		Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
		Rectangle dest = { (float)x, (float)y, (float)texture.width, (float)texture.height };
		Vector2 origin = { (float)texture.width / 2.0f, (float)texture.height / 2.0f };
		DrawTexturePro(texture, source, dest, origin, body->GetRotation() * RAD2DEG, tint);
	}

private:
	Texture2D texture;
};

class Box : public PhysicEntity
{
public:
	Box(ModulePhysics* physics, int _x, int _y, Texture2D _texture)
		: PhysicEntity(physics->CreateRectangle(_x, _y, 50, 25))
		, texture(_texture)
	{

	}

	void Update() override
	{
		int x, y;
		body->GetPosition(x, y);

		Color tint = WHITE;

		Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
		Rectangle dest = { (float)x, (float)y, (float)texture.width, (float)texture.height };
		Vector2 origin = { (float)texture.width / 2.0f, (float)texture.height / 2.0f };
		DrawTexturePro(texture, source, dest, origin, body->GetRotation() * RAD2DEG, tint);
	}

private:
	Texture2D texture;
};

class Car : public PhysicEntity
{
public:
	Car(ModulePhysics* physics, int x, int y, Texture2D _texture)
		: PhysicEntity(physics->CreateRectangle(x, y, 10, 20)), texture(_texture)
	{
		body->body->SetGravityScale(0.0f);
		body->body->SetBullet(true);
	}

	float GetNitro() const { return nitro; }
	bool EstaUsandoNitro() const { return nitro_activo; }

	void Reset()
	{
		body->body->SetTransform(b2Vec2(PIXEL_TO_METERS(108 * TRACK_SCALE),
			PIXEL_TO_METERS(270 * TRACK_SCALE)), 0.0f);
		Stop();
		nitro = 100.0f;
		nitro_empty = false;
	}

	void Stop()
	{
		body->body->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
		body->body->SetAngularVelocity(0.0f);
		nitro_activo = false;
	}

	//Las fuerzas se aplican antes de cada paso de Box2D, no al dibujar
	void Drive(float dt)
	{
		b2Body* car_body = body->body;
		float mass = car_body->GetMass();
		b2Vec2 forward = car_body->GetWorldVector(b2Vec2(0.0f, -1.0f));
		b2Vec2 right = car_body->GetWorldVector(b2Vec2(1.0f, 0.0f));
		b2Vec2 velocity = car_body->GetLinearVelocity();
		float forward_speed = b2Dot(velocity, forward);
		float sideways_speed = b2Dot(velocity, right);
		float speed = velocity.Length();
		bool handbrake = IsKeyDown(KEY_LEFT_SHIFT);
		bool accelerate = IsKeyDown(KEY_UP) || IsKeyDown(KEY_W);
		bool brake = IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S);

		//El nitro solo funciona al acelerar. Al agotarse hay que soltar espacio
		if (!IsKeyDown(KEY_SPACE)) nitro_empty = false;
		nitro_activo = IsKeyDown(KEY_SPACE) && accelerate && !brake && !handbrake &&
			!nitro_empty && nitro > 0.0f;
		float top = max_speed;
		float power = 10.0f;

		if (nitro_activo)
		{
			top *= 1.5f;
			power = 17.0f;
			nitro = b2Max(0.0f, nitro - 35.0f * dt);
			if (nitro <= 0.0f) nitro_empty = true;
		}
		else if (!IsKeyDown(KEY_SPACE))
		{
			nitro = b2Min(100.0f, nitro + 18.0f * dt);
		}

		//Rozamiento, aceleracion y marcha atras
		float acceleration = -0.8f * forward_speed;
		if (brake) acceleration = b2Clamp((-2.5f - forward_speed) * 4.0f, -16.0f, 6.0f);
		else if (accelerate) acceleration = b2Clamp((top - forward_speed) * 3.0f, -10.0f, power);
		if (handbrake) acceleration -= b2Clamp(forward_speed * 2.0f, -5.0f, 5.0f);
		car_body->ApplyForceToCenter((mass * acceleration) * forward, true);

		float turn = 0.0f;
		if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) turn = -1.0f;
		if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) turn = 1.0f;
		float low_speed = b2Clamp(b2Abs(forward_speed) / 2.0f, 0.0f, 1.0f);
		float high_speed = 1.0f / (1.0f + speed / 8.0f);
		float direction = forward_speed < 0.0f ? -1.0f : 1.0f;
		if (handbrake) turn *= 1.3f;
		float target_turn = turn * 3.8f * low_speed * high_speed * direction;
		float angular_acceleration = b2Clamp((target_turn - car_body->GetAngularVelocity()) * 8.0f, -10.0f, 10.0f);
		car_body->ApplyTorque(car_body->GetInertia() * angular_acceleration, true);

		//Agarre lateral, menor cuando usamos el freno de mano
		float grip = handbrake ? 2.5f : 12.0f;
		float side_acceleration = b2Clamp(-sideways_speed * 10.0f, -grip, grip);
		car_body->ApplyForceToCenter((mass * side_acceleration) * right, true);
	}

	void Update() override
	{
		Vector2 pos = CarPosition(body);
		float angle = body->GetRotation() * RAD2DEG;

		//Dos llamas pequenas que siguen la rotacion del coche
		if (nitro_activo)
		{
			float length = 20.0f + 6.0f * sinf((float)GetTime() * 45.0f);
			for (int i = -1; i <= 1; i += 2)
			{
				b2Vec2 left = body->body->GetWorldPoint(b2Vec2(PIXEL_TO_METERS(i * 5 - 4), PIXEL_TO_METERS(17)));
				b2Vec2 right = body->body->GetWorldPoint(b2Vec2(PIXEL_TO_METERS(i * 5 + 4), PIXEL_TO_METERS(17)));
				b2Vec2 tip = body->body->GetWorldPoint(b2Vec2(PIXEL_TO_METERS(i * 5), PIXEL_TO_METERS(17 + length)));
				Vector2 a = {left.x * PIXELS_PER_METER, left.y * PIXELS_PER_METER};
				Vector2 b = {right.x * PIXELS_PER_METER, right.y * PIXELS_PER_METER};
				Vector2 c = {tip.x * PIXELS_PER_METER, tip.y * PIXELS_PER_METER};
				DrawTriangle(a, c, b, ORANGE);
				DrawTriangle({(a.x + b.x) / 2, (a.y + b.y) / 2},
					{(a.x + c.x) / 2, (a.y + c.y) / 2},
					{(b.x + c.x) / 2, (b.y + c.y) / 2}, SKYBLUE);
			}
		}

		Rectangle source = {0.0f, 0.0f, (float)texture.width, (float)texture.height};
		Rectangle dest = {pos.x, pos.y, 20.0f, 40.0f};
		DrawTexturePro(texture, source, dest, {10.0f, 20.0f}, angle, WHITE);
	}

private:
	Texture2D texture;
	float max_speed = 6.5f;
	float nitro = 100.0f;
	bool nitro_activo = false;
	bool nitro_empty = false;
};

class Rick : public PhysicEntity
{
public:
	// Pivot 0, 0
	static constexpr int rick_head[64] = {
		14, 36,
		42, 40,
		40, 0,
		75, 30,
		88, 4,
		94, 39,
		111, 36,
		104, 58,
		107, 62,
		117, 67,
		109, 73,
		110, 85,
		106, 91,
		109, 99,
		103, 104,
		100, 115,
		106, 121,
		103, 125,
		98, 126,
		95, 137,
		83, 147,
		67, 147,
		53, 140,
		46, 132,
		34, 136,
		38, 126,
		23, 123,
		30, 114,
		10, 102,
		29, 90,
		0, 75,
		30, 62
	};

	Rick(ModulePhysics* physics, int _x, int _y, Texture2D _texture)
		: PhysicEntity(physics->CreateChain(_x, _y, rick_head, 64))
		, texture(_texture)
	{

	}

	void Update() override
	{
		int x, y;
		body->GetPosition(x, y);

		// Chains have no volume: Contains() is never true for them
		Color tint = WHITE;

		DrawTextureEx(texture, Vector2{ (float)x, (float)y }, body->GetRotation() * RAD2DEG, 1.0f, tint);
	}

private:
	Texture2D texture;
};

ModuleGame::ModuleGame(Application* app, bool start_enabled) : Module(app, start_enabled)
{
}

ModuleGame::~ModuleGame()
{
}

bool ModuleGame::Start()
{
	//Escalamos las colisiones igual que la textura del circuito
	const int border_count = sizeof(map_border) / sizeof(int);
	int border_scaled[border_count];
	for (int i = 0; i < border_count; i++) border_scaled[i] = map_border[i] * TRACK_SCALE;
	walls = App->physics->CreateChain(0, 0, border_scaled, border_count);

	const int inner_count = sizeof(map_inner) / sizeof(int);
	int inner_scaled[inner_count];
	for (int i = 0; i < inner_count; i++) inner_scaled[i] = map_inner[i] * TRACK_SCALE;
	walls_inner = App->physics->CreateChain(0, 0, inner_scaled, inner_count);

	circle = LoadTexture("Assets/wheel.png");
	box = LoadTexture("Assets/crate.png");
	rick = LoadTexture("Assets/rick_head.png");
	car = LoadTexture("Assets/CAR.png");
	portada = LoadTexture("Assets/portada.png");
	nitro_efecto = LoadTexture("Assets/nitro.png");
	track = LoadTexture("Assets/circuito.png");
	SetTextureFilter(car, TEXTURE_FILTER_POINT);
	SetTextureFilter(track, TEXTURE_FILTER_POINT);

	//El mapa tiene una textura de 16x16 por pixel original
	block_track_ready = true;
	for (int y = 0; y < 5; y++)
	{
		for (int x = 0; x < 4; x++)
		{
			const char* path = TextFormat("Assets/BlockTrack/track_%d_%d.png", x, y);
			if (FileExists(path)) block_track[y][x] = LoadTexture(path);
			Texture2D chunk = block_track[y][x];
			int width = MIN(CHUNK_SIZE, 488 - x * CHUNK_SIZE) * BLOCK_SIZE;
			int height = MIN(CHUNK_SIZE, 514 - y * CHUNK_SIZE) * BLOCK_SIZE;
			if (!IsTextureReady(chunk) || chunk.width != width || chunk.height != height) block_track_ready = false;
			else SetTextureFilter(chunk, TEXTURE_FILTER_POINT);
		}
	}
	if (!block_track_ready)
	{
		for (int y = 0; y < 5; y++)
			for (int x = 0; x < 4; x++)
			{
				if (IsTextureReady(block_track[y][x])) UnloadTexture(block_track[y][x]);
				block_track[y][x] = {};
			}
	}
	if (IsAudioDeviceReady())
	{
		bonus_fx = App->audio->LoadFx("Assets/bonus.wav");
		nitro_fx = App->audio->LoadFx("Assets/freesound_community-nitro-activation-48077.wav");
		LoadRaceAudio();
	}

	App->renderer->SetBackgroundColor(Color{62, 119, 41, 255});
	player = new Car(App->physics, 108 * TRACK_SCALE, 270 * TRACK_SCALE, car);
	entities.push_back(player);
	player->body->listener = this;
	LoadRecords();
	ResetRace();
	return true;
}

//Buscar los sonidos en la carpeta del juego y del proyecto
static unsigned char* LoadRaceFile(const char* name, int& size)
{
	std::string relative = std::string("Assets/LocalAudio/") + name;
	std::string source = __FILE__;
	size_t slash = source.find_last_of("/\\");
	std::string folders[] = {
		GetWorkingDirectory(),
		GetApplicationDirectory(),
		slash != std::string::npos ? source.substr(0, slash) + "/.." : "."
	};

	for (int i = 0; i < 3; i++)
	{
		std::string folder = folders[i];
		for (int j = 0; j < 6; j++)
		{
			std::string paths[] = { folder + "/Game/" + relative, folder + "/" + relative };
			for (const std::string& path : paths)
			{
				if (FileExists(path.c_str()))
				{
					unsigned char* data = LoadFileData(path.c_str(), &size);
					if (data && size > 0) return data;
					if (data) UnloadFileData(data);
				}
			}
			folder += "/..";
		}
	}
	TraceLog(LOG_WARNING, "Race audio V4 missing: %s", name);
	size = 0;
	return NULL;
}

static Sound LoadRaceSound(const char* name, float volume)
{
	int size = 0;
	unsigned char* data = LoadRaceFile(name, size);
	if (!data) return {};
	Wave wave = LoadWaveFromMemory(".wav", data, size);
	UnloadFileData(data);
	Sound sound = LoadSoundFromWave(wave);
	UnloadWave(wave);
	if (IsSoundReady(sound)) SetSoundVolume(sound, volume);
	else TraceLog(LOG_WARNING, "Race audio V4 cannot decode: %s", name);
	return sound;
}

static Music LoadRaceLoop(const char* name, unsigned char*& data, float volume)
{
	int size = 0;
	data = LoadRaceFile(name, size);
	if (!data) return {};
	//Mantener el wav en memoria mientras se reproduce
	Music music = LoadMusicStreamFromMemory(".wav", data, size);
	music.looping = true;
	if (IsMusicReady(music) && music.stream.buffer)
	{
		SetMusicVolume(music, volume);
		return music;
	}
	if (music.ctxData) UnloadMusicStream(music);
	TraceLog(LOG_WARNING, "Race audio V4 cannot stream: %s", name);
	UnloadFileData(data);
	data = NULL;
	return {};
}

void ModuleGame::LoadRaceAudio()
{
	countdown_fx = LoadRaceSound("countdown.wav", 0.8f);
	go_fx = LoadRaceSound("go.wav", 0.8f);
	finish_fx = LoadRaceSound("finish.wav", 0.8f);
	impact_small = LoadRaceSound("impact_small.wav", 0.65f);
	impact_big = LoadRaceSound("impact_big.wav", 0.8f);
	engine = LoadRaceLoop("engine.wav", loop_data[0], 0.45f);
	ambience = LoadRaceLoop("ambience.wav", loop_data[1], 0.55f);
	tire = LoadRaceLoop("tire.wav", loop_data[2], 0.0f);
}

void ModuleGame::StopRaceAudio()
{
	if (IsSoundReady(countdown_fx)) StopSound(countdown_fx);
	if (IsSoundReady(go_fx)) StopSound(go_fx);
	if (IsSoundReady(finish_fx)) StopSound(finish_fx);
	if (IsSoundReady(impact_small)) StopSound(impact_small);
	if (IsSoundReady(impact_big)) StopSound(impact_big);
	if (IsMusicReady(engine)) StopMusicStream(engine);
	if (IsMusicReady(ambience)) StopMusicStream(ambience);
	if (IsMusicReady(tire)) StopMusicStream(tire);
}

void ModuleGame::UpdateRaceAudio(float dt)
{
    if (IsMusicReady(ambience)) {
        if (!IsMusicStreamPlaying(ambience)) PlayMusicStream(ambience);
        SetMusicVolume(ambience, 0.55f);
        UpdateMusicStream(ambience);
    }
    b2Body* body = player->body->body;
    b2Vec2 velocity = body->GetLinearVelocity();
    float speed = velocity.Length();
    bool accelerate = race_started && !race_finished && (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
    bool brake = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_LEFT_SHIFT);
    float smooth = 1.0f - expf(-6.0f * dt);
    if (IsMusicReady(engine) && !race_finished) {
        if (!IsMusicStreamPlaying(engine)) PlayMusicStream(engine);
        float pitch = 0.55f + speed * 0.13f + (accelerate ? 0.25f : 0.0f);
        if (player->EstaUsandoNitro()) pitch += 0.2f;
        engine_pitch += (b2Clamp(pitch, 0.55f, 1.9f) - engine_pitch) * smooth;
        SetMusicPitch(engine, engine_pitch);
        SetMusicVolume(engine, 0.45f + (accelerate ? 0.25f : 0.0f));
        UpdateMusicStream(engine);
    }
    if (IsMusicReady(tire)) {
        float sideways = b2Abs(b2Dot(velocity, body->GetWorldVector(b2Vec2(1.0f, 0.0f))));
        float slip = sideways * 0.5f + b2Abs(body->GetAngularVelocity()) * speed * 0.035f;
        if (brake) slip += speed * 0.08f;
        float target = race_started && !race_finished && speed > 0.5f ? b2Clamp(slip, 0.0f, 0.65f) : 0.0f;
        tire_volume += (target - tire_volume) * smooth;
        if (!IsMusicStreamPlaying(tire)) PlayMusicStream(tire);
        SetMusicVolume(tire, tire_volume);
        SetMusicPitch(tire, 0.8f + b2Min(speed * 0.06f, 0.5f));
        UpdateMusicStream(tire);
    }
}

//La fuerza del choque depende del impulso de Box2D
void ModuleGame::CarImpact(float speed)
{
	if (race_started && !race_finished && impact_cooldown <= 0.0f)
		pending_impact = b2Max(pending_impact, speed);
}

void ModuleGame::LoadRecords()
{
	std::ifstream file("best_time.txt");
	float time = 0.0f, lap = 0.0f;
	if (file >> time >> lap)
	{
		if (std::isfinite(time) && std::isfinite(lap) && time >= 1.0f && lap >= 1.0f && lap <= time)
		{
			best_time = time;
			best_lap = lap;
		}
	}
}

void ModuleGame::SaveRecords()
{
	std::ofstream file("best_time.txt");
	file << best_time << " " << best_lap << '\n';
	file.close();
	record_saved = !file.fail();
}

void ModuleGame::ResetRace()
{
	App->physics->ReleaseMouseJoint();
	ClearDebugEntities();
	ray_on = false;
	StopRaceAudio();
	countdown_number = 0;
	impact_cooldown = 0.0f;
	pending_impact = 0.0f;
	engine_pitch = 0.8f;
	tire_volume = 0.0f;
	if (state == PLAYING)
	{
		if (IsMusicReady(engine))
		{
			SetMusicPitch(engine, engine_pitch);
			SetMusicVolume(engine, 0.45f);
			PlayMusicStream(engine);
		}
		if (IsMusicReady(ambience)) PlayMusicStream(ambience);
		if (IsMusicReady(tire)) SetMusicVolume(tire, 0.0f);
	}
	race_started = false;
	race_finished = false;
	practice = App->physics->IsDebug();
	new_record = false;
	countdown = 3.0f;
	race_time = 0.0f;
	lap_start_time = 0.0f;
	last_lap_time = 0.0f;
	race_best_lap = 0.0f;
	current_lap = 0;
	next_checkpoint = 0;
	player->Reset();
	UpdateCamera(0.0f, true);
}

void ModuleGame::FixedUpdate(float dt)
{
	if (player == NULL || race_finished) return;
	if (App->physics->IsDebug()) practice = true;
	if (!race_started)
	{
		player->Stop();
		int number = (int)ceilf(countdown - 0.001f);
		if (number != countdown_number && number > 0)
		{
			countdown_number = number;
			if (IsSoundReady(countdown_fx)) PlaySound(countdown_fx);
		}
		countdown -= dt;
		if (countdown > 0.001f) return;
		countdown = 0.0f;
		race_started = true;
		if (IsSoundReady(go_fx)) PlaySound(go_fx);
		else App->audio->PlayFx(bonus_fx);
	}

	previous_position = CarPosition(player->body);
	bool was_boosting = player->EstaUsandoNitro();
	player->Drive(dt);
	if (!was_boosting && player->EstaUsandoNitro()) App->audio->PlayFx(nitro_fx);
}

void ModuleGame::AfterPhysicsStep(float dt)
{
	if (player == NULL || !race_started || race_finished) return;
	race_time += dt;
	impact_cooldown = b2Max(0.0f, impact_cooldown - dt);
	if (pending_impact > 0.65f && impact_cooldown <= 0.0f)
	{
		Sound sound = pending_impact > 2.4f ? impact_big : impact_small;
		if (IsSoundReady(sound))
		{
			SetSoundVolume(sound, b2Clamp(pending_impact * 0.18f, 0.20f, 0.85f));
			PlaySound(sound);
		}
		impact_cooldown = 0.25f;
	}
	pending_impact = 0.0f;
	Vector2 pos = CarPosition(player->body);
	Vector2 previous = {previous_position.x / TRACK_SCALE, previous_position.y / TRACK_SCALE};
	Vector2 current = {pos.x / TRACK_SCALE, pos.y / TRACK_SCALE};

	//Hay que pasar todos los puntos en orden antes de contar la vuelta
	if (!CrossedCheckpoint(previous, current, checkpoints[next_checkpoint])) return;
	next_checkpoint++;
	if (next_checkpoint < CHECKPOINT_COUNT) return;

	next_checkpoint = 0;
	current_lap++;
	last_lap_time = race_time - lap_start_time;
	lap_start_time = race_time;
	if (race_best_lap == 0.0f || last_lap_time < race_best_lap) race_best_lap = last_lap_time;
	if (current_lap < total_laps) App->audio->PlayFx(bonus_fx);

	if (current_lap == total_laps)
	{
		race_finished = true;
		player->Stop();
		if (IsMusicReady(engine)) StopMusicStream(engine);
		if (IsSoundReady(finish_fx)) PlaySound(finish_fx);
		else App->audio->PlayFx(bonus_fx);
		//El modo debug sirve para probar, pero no para guardar records
		if (!practice)
		{
			new_record = best_time == 0.0f || race_time < best_time;
			bool new_lap = best_lap == 0.0f || race_best_lap < best_lap;
			if (new_record) best_time = race_time;
			if (new_lap) best_lap = race_best_lap;
			if (new_record || new_lap) SaveRecords();
		}
	}
}

void ModuleGame::UpdateCamera(float dt, bool reset)
{
	Camera2D& cam = App->renderer->camera2d;
	Vector2 pos = CarPosition(player->body);
	float angle = rotate_camera ? -player->body->GetRotation() * RAD2DEG : 0.0f;
	cam.offset = {SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT * (rotate_camera ? 0.63f : 0.5f)};
	cam.zoom =2.25f;
	if (reset)
	{
		cam.target = pos;
		cam.rotation = angle;
		return;
	}

	//Interpolacion independiente de los FPS y giro por el camino mas corto
	float smooth = 1.0f - expf(-10.0f * dt);
	cam.target.x += (pos.x - cam.target.x) * smooth;
	cam.target.y += (pos.y - cam.target.y) * smooth;
	float difference = remainderf(angle - cam.rotation, 360.0f);
	cam.rotation += difference * smooth;
}

update_status ModuleGame::PreUpdate()
{
	if (state == MENU)
	{
		Rectangle play_button = {SCREEN_WIDTH / 2.0f - 120, SCREEN_HEIGHT / 2.0f - 70, 240, 60};
		Rectangle exit_button = {play_button.x, play_button.y + 80, 240, 60};
		bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
		if (click && CheckCollisionPointRec(GetMousePosition(), exit_button)) return UPDATE_STOP;
		if ((click && CheckCollisionPointRec(GetMousePosition(), play_button)) || IsKeyPressed(KEY_ENTER))
		{
			state = PLAYING;
			ResetRace();
		}
		return UPDATE_CONTINUE;
	}

	if (IsKeyPressed(KEY_R) || (race_finished && IsKeyPressed(KEY_ENTER))) ResetRace();
	if (App->physics->IsDebug() && !race_finished) practice = true;
	float dt = b2Clamp(GetFrameTime(), 0.0f, 0.25f);
	if (IsKeyPressed(KEY_C)) rotate_camera = !rotate_camera;
	UpdateCamera(dt);
	UpdateRaceAudio(dt);
	if (App->physics->IsDebug()) DebugControls();
	else
	{
		ray_on = false;
		if (entities.size() > 1) ClearDebugEntities();
	}
	return UPDATE_CONTINUE;
}

void ModuleGame::DebugControls()
{
	Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), App->renderer->camera2d);
	if (IsKeyPressed(KEY_ONE)) entities.push_back(new Circle(App->physics, (int)mouse.x, (int)mouse.y, circle));
	if (IsKeyPressed(KEY_TWO)) entities.push_back(new Box(App->physics, (int)mouse.x, (int)mouse.y, box));
	if (IsKeyPressed(KEY_FOUR)) entities.push_back(new Rick(App->physics, (int)mouse.x, (int)mouse.y, rick));
	if (IsKeyPressed(KEY_FIVE)) entities.push_back(new Car(App->physics, (int)mouse.x, (int)mouse.y, car));
	if (IsKeyPressed(KEY_BACKSPACE)) ClearDebugEntities();
	if (IsKeyPressed(KEY_G))
	{
		ray_on = !ray_on;
		ray = mouse;
	}
}

void ModuleGame::ClearDebugEntities()
{
	for (int i = (int)entities.size() - 1; i >= 0; i--)
	{
		if (entities[i] == player) continue;
		App->physics->DestroyBody(entities[i]->body);
		delete entities[i];
		entities.erase(entities.begin() + i);
	}
}

void ModuleGame::DestroyAllEntities()
{
	for (PhysicEntity* entity : entities)
	{
		App->physics->DestroyBody(entity->body);
		delete entity;
	}
	entities.clear();
	player = NULL;
}

bool ModuleGame::CleanUp()
{
	StopRaceAudio();
	if (IsSoundReady(countdown_fx)) UnloadSound(countdown_fx);
	if (IsSoundReady(go_fx)) UnloadSound(go_fx);
	if (IsSoundReady(finish_fx)) UnloadSound(finish_fx);
	if (IsSoundReady(impact_small)) UnloadSound(impact_small);
	if (IsSoundReady(impact_big)) UnloadSound(impact_big);
	if (IsMusicReady(engine)) UnloadMusicStream(engine);
	if (IsMusicReady(ambience)) UnloadMusicStream(ambience);
	if (IsMusicReady(tire)) UnloadMusicStream(tire);
	for (int i = 0; i < 3; i++)
	{
		if (loop_data[i]) UnloadFileData(loop_data[i]);
		loop_data[i] = NULL;
	}
	for (int y = 0; y < 5; y++)
		for (int x = 0; x < 4; x++)
			if (IsTextureReady(block_track[y][x])) UnloadTexture(block_track[y][x]);
	DestroyAllEntities();
	App->physics->DestroyBody(walls);
	App->physics->DestroyBody(walls_inner);
	UnloadTexture(circle);
	UnloadTexture(box);
	UnloadTexture(rick);
	UnloadTexture(car);
	UnloadTexture(track);
	UnloadTexture(portada);
	UnloadTexture(nitro_efecto);
	return true;
}

update_status ModuleGame::Update()
{
	if (state == MENU) return UPDATE_CONTINUE;
	if (block_track_ready)
	{
		for (int y = 0; y < 5; y++)
			for (int x = 0; x < 4; x++)
				DrawTextureEx(block_track[y][x], {(float)(x * CHUNK_SIZE * TRACK_SCALE),
					(float)(y * CHUNK_SIZE * TRACK_SCALE)}, 0.0f, (float)TRACK_SCALE / BLOCK_SIZE, WHITE);
	}
	else DrawTextureEx(track, {0.0f, 0.0f}, 0.0f, (float)TRACK_SCALE, WHITE);
	for (PhysicEntity* entity : entities) entity->Update();

	if (App->physics->IsDebug())
	{
		for (int i = 0; i < CHECKPOINT_COUNT; i++)
		{
			Vector2 a = {checkpoints[i].a.x * TRACK_SCALE, checkpoints[i].a.y * TRACK_SCALE};
			Vector2 b = {checkpoints[i].b.x * TRACK_SCALE, checkpoints[i].b.y * TRACK_SCALE};
			DrawLineEx(a, b, 3.0f, i == next_checkpoint ? YELLOW : SKYBLUE);
			DrawText(TextFormat("%d", i + 1), (int)((a.x + b.x) / 2), (int)((a.y + b.y) / 2), 14, WHITE);
		}

		if (ray_on)
		{
			Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), App->renderer->camera2d);
			float dx = mouse.x - ray.x, dy = mouse.y - ray.y;
			float distance = sqrtf(dx * dx + dy * dy);
			if (distance > 0.1f)
			{
				float closest = distance;
				float normal_x = 0.0f, normal_y = 0.0f;
				for (PhysicEntity* entity : entities)
				{
					float nx = 0.0f, ny = 0.0f;
					int hit = entity->body->RayCast((int)ray.x, (int)ray.y, (int)mouse.x, (int)mouse.y, nx, ny);
					if (hit >= 0 && hit < closest)
					{
						closest = (float)hit;
						normal_x = nx;
						normal_y = ny;
					}
				}
				Vector2 end = {ray.x + dx / distance * closest, ray.y + dy / distance * closest};
				DrawLineV(ray, end, RED);
				DrawLineV(end, {end.x + normal_x * 25, end.y + normal_y * 25}, GREEN);
			}
		}
	}
	return UPDATE_CONTINUE;
}

static void DrawCentered(const char* text, int y, int size, Color color)
{
	DrawText(text, (SCREEN_WIDTH - MeasureText(text, size)) / 2, y, size, color);
}

static int Score(float time)
{
	return time >= 1.0f ? (int)(100000.0f / time) : 0;
}

void ModuleGame::DrawHUD()
{
	if (state == MENU)
	{
		Rectangle src = {0.0f, 0.0f, (float)portada.width, (float)portada.height};
		Rectangle dst = {0.0f, 0.0f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT};
		DrawTexturePro(portada, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
		Rectangle play_button = {SCREEN_WIDTH / 2.0f - 120, SCREEN_HEIGHT / 2.0f - 70, 240, 60};
		Rectangle exit_button = {play_button.x, play_button.y + 80, 240, 60};
		DrawRectangleRec(play_button, CheckCollisionPointRec(GetMousePosition(), play_button) ? RED : DARKGRAY);
		DrawRectangleLinesEx(play_button, 2.0f, WHITE);
		DrawCentered("PLAY", (int)play_button.y + 15, 30, WHITE);
		DrawRectangleRec(exit_button, CheckCollisionPointRec(GetMousePosition(), exit_button) ? RED : DARKGRAY);
		DrawRectangleLinesEx(exit_button, 2.0f, WHITE);
		DrawCentered("EXIT", (int)exit_button.y + 15, 30, WHITE);
		return;
	}

	if (player == NULL) return;
	if (player->EstaUsandoNitro() && IsTextureReady(nitro_efecto))
	{
		Rectangle src = {0.0f, 0.0f, (float)nitro_efecto.width, (float)nitro_efecto.height};
		DrawTexturePro(nitro_efecto, src, {0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT}, {0, 0}, 0, Fade(WHITE, 0.26f));
	}

	DrawRectangle(14, 14, 300, 228, Fade(BLACK, 0.72f));
	DrawText(TextFormat("LAP %d / %d", race_finished ? total_laps : current_lap + 1, total_laps), 25, 24, 24, WHITE);
	DrawText(TextFormat("TIME: %.2f s", race_time), 25, 55, 20, WHITE);
	DrawText(TextFormat("LAP TIME: %.2f s", race_finished ? last_lap_time : race_time - lap_start_time), 25, 79, 20, WHITE);
	if (best_time > 0.0f) DrawText(TextFormat("BEST: %.2f s", best_time), 25, 103, 20, GOLD);
	else DrawText("BEST: --", 25, 103, 20, GOLD);
	DrawText(TextFormat("HIGHSCORE: %d", Score(best_time)), 25, 127, 20, GOLD);
	if (best_lap > 0.0f) DrawText(TextFormat("BEST LAP: %.2f s", best_lap), 25, 151, 18, WHITE);
	else DrawText("BEST LAP: --", 25, 151, 18, WHITE);
	DrawText(TextFormat("NITRO: %d%%", (int)player->GetNitro()), 25, 179, 18, WHITE);
	DrawRectangle(25, 204, 270, 18, DARKGRAY);
	DrawRectangle(25, 204, (int)(270 * player->GetNitro() / 100.0f), 18, player->EstaUsandoNitro() ? ORANGE : SKYBLUE);
	DrawRectangleLines(25, 204, 270, 18, WHITE);

	DrawRectangle(SCREEN_WIDTH - 216, 14, 202, 96, Fade(BLACK, 0.72f));
	DrawText(TextFormat("%.0f km/h", player->body->body->GetLinearVelocity().Length() * 3.6f), SCREEN_WIDTH - 204, 24, 27, WHITE);
	DrawText(TextFormat("CHECKPOINT %d/%d", next_checkpoint, CHECKPOINT_COUNT - 1), SCREEN_WIDTH - 204, 59, 16, WHITE);
	DrawText(rotate_camera ? "Camera: Chase" : "Camera: Fixed", SCREEN_WIDTH - 204, 82, 16, WHITE);

	DrawRectangle(0, SCREEN_HEIGHT - 32, SCREEN_WIDTH, 32, Fade(BLACK, 0.75f));
	DrawCentered("WASD / Arrows: Drive    Space: Nitro    Shift: Handbrake    R: Restart    C: Camera    F1: Debug", SCREEN_HEIGHT - 24, 17, WHITE);
	if (practice) DrawCentered("PRACTICE - RECORDS DISABLED", 18, 19, ORANGE);
	if (App->physics->IsDebug())
	{
		DrawRectangle(14, SCREEN_HEIGHT - 91, SCREEN_WIDTH - 28, 54, Fade(BLACK, 0.75f));
		DrawText("DEBUG: Left mouse drag | 1 Circle | 2 Box | 4 Chain | 5 Car | G Ray | Backspace Clear", 25, SCREEN_HEIGHT - 82, 17, YELLOW);
		int fx_ready = IsSoundReady(countdown_fx) + IsSoundReady(go_fx) + IsSoundReady(finish_fx) +
			IsSoundReady(impact_small) + IsSoundReady(impact_big);
		DrawText(TextFormat("Audio V4 | engine:%s ambience:%s tires:%s | FX:%d/5", IsMusicReady(engine) ? "OK" : "FAIL",
			IsMusicReady(ambience) ? "OK" : "FAIL", IsMusicReady(tire) ? "OK" : "FAIL", fx_ready), 25, SCREEN_HEIGHT - 60, 16, WHITE);
	}

	if (!race_started)
	{
		DrawCentered(TextFormat("%d", (int)ceilf(countdown)), SCREEN_HEIGHT / 2 - 100, 84, YELLOW);
		DrawCentered("GET READY", SCREEN_HEIGHT / 2 - 10, 28, WHITE);
	}
	else if (race_time < 1.0f) DrawCentered("GO!", SCREEN_HEIGHT / 2 - 100, 72, LIME);

	if (!race_finished && current_lap > 0 && race_time - lap_start_time < 2.5f)
		DrawCentered(TextFormat("LAP %d: %.2f s", current_lap, last_lap_time), 52, 23, LIME);

	if (race_finished)
	{
		DrawRectangle(SCREEN_WIDTH / 2 - 250, 168, 500, 298, Fade(BLACK, 0.85f));
		DrawCentered("RACE COMPLETE!", 190, 38, LIME);
		DrawCentered(TextFormat("FINAL TIME: %.2f s", race_time), 250, 26, WHITE);
		DrawCentered(TextFormat("SCORE: %d", Score(race_time)), 286, 24, GOLD);
		if (practice) DrawCentered("Practice run - no record saved", 322, 20, ORANGE);
		else if (new_record) DrawCentered("NEW HIGHSCORE!", 322, 25, GOLD);
		if (!record_saved && !practice) DrawCentered("Could not save record to disk", 354, 18, ORANGE);
		DrawCentered("ENTER or R to race again", 408, 23, WHITE);
	}
}
