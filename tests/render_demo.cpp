// Ejemplos de audio de Metcha PoliSlope sin Rack: make demo
// El motor del módulo genera las 8 funciones; un sintetizador sencillo (una voz
// por canal, panoramizada de izquierda a derecha) las convierte en sonido.
#include "../src/PoliEngine.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace poli;

static const float SR = 48000.f;
static const float PI_F = 3.14159265f;

static void writeWav(const std::string& path, const std::vector<float>& L, const std::vector<float>& R) {
	FILE* f = std::fopen(path.c_str(), "wb");
	if (!f) { std::perror(path.c_str()); return; }
	uint32_t n = (uint32_t) L.size(), data = n * 4, sr = (uint32_t) SR, br = sr * 4;
	uint16_t ch = 2, ba = 4, bits = 16, fmt = 1;
	uint32_t riff = 36 + data, fmtLen = 16;
	std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f);
	std::fwrite(&fmtLen, 4, 1, f); std::fwrite(&fmt, 2, 1, f); std::fwrite(&ch, 2, 1, f);
	std::fwrite(&sr, 4, 1, f); std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bits, 2, 1, f);
	std::fwrite("data", 1, 4, f); std::fwrite(&data, 4, 1, f);
	for (uint32_t i = 0; i < n; i++) {
		int16_t s[2];
		const float v[2] = {L[i], R[i]};
		for (int c = 0; c < 2; c++) s[c] = (int16_t) std::lround(clampf(v[c], -1.f, 1.f) * 32767.f);
		std::fwrite(s, 2, 2, f);
	}
	std::fclose(f);
	std::printf("%s (%.1f s)\n", path.c_str(), n / SR);
}

// Ajustes de un ejemplo: como los mandos del panel (Spread reparte con los atenuadores)
struct Knobs {
	float rise = 0.3f, fall = 0.5f, strength = 0.8f, rate = 0.3f, osc = 0.f;
	float riseAtt = 0.f, fallAtt = 0.f, strAtt = 0.f, oscAtt = 0.f;
	float spread = 0.f, curve = 0.f, shape = 0.5f;
};

static void apply(Engine& e, const Knobs& k) {
	e.setSpread(k.spread);
	e.curve.set(k.curve);
	e.shape = k.shape;
	for (int i = 0; i < N; i++) {
		Channel& c = e.ch[i];
		float w = e.spreadW[i];
		c.rise = k.rise + k.riseAtt * w;
		c.fall = k.fall + k.fallAtt * w;
		c.strength = k.strength + k.strAtt * w;
		c.rate = k.rate;
		c.osc = k.osc + k.oscAtt * w;
		c.shapeOfs = 0.5f * w;
		e.cook(c);
	}
}

// Sintetizador: una sierra filtrada por canal, la función abre filtro y volumen
struct Synth {
	float ph[N] = {}, lp[N] = {};
	float notes[N];
	void voice(const float out[N], float& l, float& r) {
		l = r = 0.f;
		for (int i = 0; i < N; i++) {
			float env = clampf(out[i] / 9.f, -1.f, 1.f);
			float f = 440.f * std::exp2((notes[i] - 69.f) / 12.f);
			ph[i] += f / SR; ph[i] -= std::floor(ph[i]);
			float saw = 2.f * ph[i] - 1.f;
			float cut = clampf(0.02f + 0.5f * std::fabs(env), 0.f, 0.9f);
			lp[i] += cut * (saw - lp[i]);
			float s = lp[i] * std::fabs(env);
			float pan = i / 7.f;
			l += s * std::sqrt(1.f - pan); r += s * std::sqrt(pan);
		}
		l *= 0.3f; r *= 0.3f;
	}
};

typedef void (*Hook)(Engine&, int n);

static void render(const char* dir, const char* name, float secs, Engine& e, const float* notes,
                   float clockHz, Hook hook, bool direct) {
	Synth s;
	for (int i = 0; i < N; i++) s.notes[i] = notes[i];
	std::vector<float> L, R;
	int len = (int) (secs * SR), per = clockHz > 0.f ? (int) (SR / clockHz) : 0;
	bool connected[N] = {};
	connected[N - 1] = true;
	float outV[N];
	for (int n = 0; n < len; n++) {
		if (hook) hook(e, n);
		if (per && n % per == 0) {
			int m = e.stepMask();
			for (int i = 0; i < N; i++) if (m >> i & 1) e.fire(i);
		}
		e.process();
		e.cycles();
		float l, r;
		if (direct) {
			// las propias funciones como sonido (oscilación a frecuencia de audio)
			e.mixOutputs(connected, outV);
			if (e.submix) { l = r = outV[N - 1] * 0.08f; }
			else {
				l = r = 0.f;
				for (int i = 0; i < N; i++) { float p = i / 7.f; l += e.ch[i].out * (1.f - p); r += e.ch[i].out * p; }
				l *= 0.03f; r *= 0.03f;
			}
		}
		else {
			float o[N];
			for (int i = 0; i < N; i++) o[i] = e.ch[i].out;
			s.voice(o, l, r);
		}
		L.push_back(l); R.push_back(r);
	}
	// fundido final de 50 ms
	for (int i = 0; i < (int) (0.05f * SR) && i < len; i++) { float g = i / (0.05f * SR); L[len - 1 - i] *= g; R[len - 1 - i] *= g; }
	writeWav(std::string(dir) + "/" + name, L, R);
}

static const float PENTA[N] = {57, 60, 62, 64, 67, 69, 72, 74};
static const float CHORD[N] = {45, 52, 57, 60, 64, 67, 71, 76};

static void sweepSpan(Engine& e, int n) {
	// Round: un paso más cada 3 s (1, 2, 3)
	e.span = (1 + n / (int) (3 * SR)) / 7.f;
}
static void sweepParallel(Engine& e, int n) {
	// Parallel: Span de las 12 hacia la derecha a lo largo de 10 s
	e.span = std::min(1.f, n / (10.f * SR));
}
static void kickFTL(Engine& e, int n) {
	if (n == 0) e.fire(0);
	if (n == (int) (4 * SR)) e.fire(4);   // una segunda cadena
}
static void startAll(Engine& e, int n) {
	if (n == 0) for (int i = 0; i < N; i++) e.fire(i);
}

int main(int argc, char** argv) {
	const char* dir = argc > 1 ? argv[1] : "demos";
	{   // 1. Round: arpegio, 1 paso, luego 2 y 3
		Engine e; e.setSampleRate(SR); e.spanMode = Engine::ROUND;
		Knobs k; k.rise = 0.15f; k.fall = 0.55f; k.spread = 0.6f; k.fallAtt = 0.3f; k.strAtt = 0.2f; k.curve = 0.4f;
		apply(e, k);
		render(dir, "1-round-arpeggio.wav", 9.f, e, PENTA, 6.f, sweepSpan, false);
	}
	{   // 2. Parallel: divisiones de reloj, Span girando a la derecha
		Engine e; e.setSampleRate(SR); e.spanMode = Engine::PARALLEL;
		Knobs k; k.rise = 0.05f; k.fall = 0.45f; k.curve = 0.6f;
		apply(e, k);
		render(dir, "2-parallel-divisions.wav", 12.f, e, CHORD, 8.f, sweepParallel, false);
	}
	{   // 3. Binary Counter
		Engine e; e.setSampleRate(SR); e.spanMode = Engine::BINARY; e.span = 1.f / 8.f;
		Knobs k; k.rise = 0.1f; k.fall = 0.35f; k.spread = -0.5f; k.fallAtt = 0.4f; k.curve = 0.5f;
		apply(e, k);
		render(dir, "3-binary-counter.wav", 10.f, e, PENTA, 8.f, nullptr, false);
	}
	{   // 4. Follow the Leader: cada caída dispara el canal siguiente; a los 4 s, una segunda cadena
		Engine e; e.setSampleRate(SR); e.cycleOn = true; e.cycleMode = Engine::FOLLOW_LEADER;
		Knobs k; k.rise = 0.3f; k.fall = 0.5f; k.spread = 0.7f; k.riseAtt = 0.2f; k.fallAtt = 0.25f;
		apply(e, k);
		render(dir, "4-follow-the-leader.wav", 10.f, e, PENTA, 0.f, kickFTL, false);
	}
	{   // 5. Cycle ALL con Spread: 8 LFO de velocidades distintas abren un acorde
		Engine e; e.setSampleRate(SR); e.cycleOn = true; e.cycleMode = Engine::CYCLE_ALL;
		Knobs k; k.rise = 0.6f; k.fall = 0.65f; k.spread = 1.f; k.riseAtt = 0.25f; k.fallAtt = 0.25f; k.strength = 0.7f;
		apply(e, k);
		render(dir, "5-cycle-all-lfos.wav", 12.f, e, CHORD, 0.f, startAll, false);
	}
	{   // 6. Oscilaciones a frecuencia de audio, bipolar, sumadas en CH8 (submezcla)
		Engine e; e.setSampleRate(SR); e.spanMode = Engine::ROUND; e.span = 3.f / 7.f;
		e.bipolar = true; e.submix = true;
		Knobs k; k.rise = 0.2f; k.fall = 0.6f; k.strength = 0.5f; k.osc = 1.f; k.rate = 0.45f; k.shape = 0.3f;
		k.spread = 0.8f; k.strAtt = 0.2f;
		apply(e, k);
		// cada canal una nota: Rate en 1 V/oct sobre la escala pentatónica
		for (int i = 0; i < N; i++) { e.ch[i].rate = 0.45f + (PENTA[i] - 57.f) / 12.f / 14.f; e.cook(e.ch[i]); }
		render(dir, "6-audio-oscillators.wav", 8.f, e, PENTA, 4.f, nullptr, true);
	}
	return 0;
}
