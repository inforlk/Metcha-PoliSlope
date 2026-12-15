// Motor de Metcha PoliSlope: 8 generadores de función Rise/Fall con curva
// variable, cada uno con una oscilación de forma variable que sigue a su envolvente.
// Sin dependencias de Rack (se prueba con tests/test_poli.cpp).
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace poli {

static const int N = 8;

inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }

// 2^x rápido (error < 0,01 %), suficiente para tiempos y frecuencias
inline float fastExp2(float x) {
	x = clampf(x, -60.f, 60.f);
	float fi = std::floor(x), f = x - fi;
	float p = 1.f + f * (0.6931472f + f * (0.2402265f + f * (0.0555041f + f * (0.0096181f + f * 0.0013334f))));
	return std::ldexp(p, (int) fi);
}

// Curva de los tramos: c = -1 logarítmica, 0 lineal, +1 exponencial
struct Curve {
	float k = 1.f;
	int sign = 0;
	void set(float c) {
		c = clampf(c, -1.f, 1.f);
		sign = (std::fabs(c) < 0.02f) ? 0 : (c > 0.f ? 1 : -1);
		k = fastExp2(std::fabs(c) * 3.f);   // exponente 1..8
	}
	float apply(float x) const {
		if (sign == 0) return x;
		if (sign > 0) return std::pow(x, k);
		return 1.f - std::pow(1.f - x, k);
	}
	float inverse(float y) const {
		if (sign == 0) return y;
		if (sign > 0) return std::pow(y, 1.f / k);
		return 1.f - std::pow(1.f - y, 1.f / k);
	}
};

struct Channel {
	enum { IDLE, RISE, FALL };
	int stage = IDLE;
	float pos = 0.f;        // fase lineal del tramo (0..1)
	float env = 0.f;        // salida de la envolvente (0..1)
	float phase = 0.f;      // fase de la oscilación
	float noise = 0.f;
	bool ended = false;     // la caída acaba de terminar (para ciclos)
	bool justActivated = false;   // para tomar las CV diseminadas
	// parámetros propios (normalizados), los fija el motor en cada bloque
	// o al activarse si su entrada CV está conectada (diseminación)
	float rise = 0.4f, fall = 0.5f, strength = 0.8f, rate = 0.3f, osc = 0.f;
	float shapeOfs = 0.f;   // desplazamiento de Shape por Spread
	float riseRate = 0.f, fallRate = 0.f, freq = 1.f;
	float out = 0.f;        // voltios, antes de la submezcla

	// Activa el canal; durante la subida se ignora
	bool activate(const Curve& c) {
		if (stage == RISE) return false;
		if (stage == IDLE || env < 1e-4f) phase = 0.f;
		pos = (stage == FALL) ? clampf(c.inverse(env), 0.f, 1.f) : 0.f;
		stage = RISE;
		justActivated = true;
		return true;
	}
};

struct Engine {
	enum SpanMode { CHANNEL_INDEX, ROUND, PARALLEL, BINARY, SPAN_MODES };
	enum CycleMode { CYCLE_ALL, FOLLOW_LEADER };
	enum Param { P_RISE, P_FALL, P_STRENGTH, P_RATE, P_OSC, P_LEN };

	Channel ch[N];
	Curve curve;
	float sr = 48000.f, dt = 1.f / 48000.f;

	// estado de los modos
	int spanMode = CHANNEL_INDEX;
	int cycleMode = CYCLE_ALL;
	bool cycleOn = false;     // ciclo efectivo (botón o entrada)
	bool bipolar = false;
	bool submix = false;
	int cursor = 0;           // Round: siguiente canal (0..7)
	int selected = -1;        // Channel Index: canal apuntado (-1 = ninguno)
	int lastActivated = -1;
	uint32_t counter = 0;     // Parallel / Binary
	bool held[N] = {};
	float spreadW[N] = {};

	// valores globales (los pone el módulo en cada bloque)
	float span = 0.f;         // -1..1 (la CV puede pasar de ahí)
	float shape = 0.5f;       // 0 sierra bajada, 0.5 triángulo, 1 rampa; fuera de rango: ruido / cuadrada
	uint32_t rng = 0x12345678u;

	void setSampleRate(float s) { sr = s; dt = 1.f / s; }

	float rnd() { rng = rng * 1664525u + 1013904223u; return (rng >> 8) * (1.f / 8388608.f) - 1.f; }

	// Pesos de Spread: izquierda favorece al canal 1, derecha al 8; 12:00 sin efecto
	void setSpread(float s) {
		s = clampf(s, -1.f, 1.f);
		for (int i = 0; i < N; i++) spreadW[i] = s >= 0.f ? s * i / 7.f : -s * (7 - i) / 7.f;
	}

	// Convierte los parámetros normalizados de un canal a tasas
	void cook(Channel& c) {
		// Rise/Fall: 0..1 -> 1 ms .. 20 s (exponencial), la CV puede ir más allá
		float tr = 0.001f * fastExp2(clampf(c.rise, -0.4f, 1.25f) * 14.29f);
		float tf = 0.001f * fastExp2(clampf(c.fall, -0.4f, 1.25f) * 14.29f);
		c.riseRate = dt / tr;
		c.fallRate = dt / tf;
		// Rate: 0..1 -> 0,25 Hz (4 s por ciclo) .. 4 kHz; bipolar va 2 octavas más rápido
		float oct = c.rate * 14.f + (bipolar ? 2.f : 0.f);
		c.freq = std::min(0.25f * fastExp2(oct), 0.45f * sr);
	}

	// Activación de un canal desde fuera (Activate, Span, Accumulate)
	bool fire(int i) {
		if (i < 0 || i >= N) return false;
		lastActivated = i;
		bool ok = ch[i].activate(curve);
		if (ok) pushIndex(i);
		return ok;
	}

	// ---- salida Channel Index: 0,5 V por canal; 0 V al acabar el último canal
	// disparado; caída breve a 0 V si se redispara el mismo; varios a la vez se
	// envían en ráfaga (FLAM) de 5 ms, el último se queda.
	int idxQ[16]; int idxN = 0;
	int idxCur = -1;
	float idxStepT = 0.f, idxDipT = 0.f;
	void pushIndex(int i) { if (idxN < 16) idxQ[idxN++] = i; }
	float indexOut() {
		if (idxStepT > 0.f) idxStepT -= dt;
		if (idxDipT > 0.f) idxDipT -= dt;
		if (idxN > 0 && idxStepT <= 0.f) {
			int nx = idxQ[0];
			for (int k = 1; k < idxN; k++) idxQ[k - 1] = idxQ[k];
			idxN--;
			if (nx == idxCur) idxDipT = 0.001f;
			idxCur = nx;
			if (idxN > 0) idxStepT = 0.005f;
		}
		if (idxCur < 0) return 0.f;
		if (idxN == 0 && idxStepT <= 0.f && ch[idxCur].stage == Channel::IDLE) { idxCur = -1; return 0.f; }
		if (idxDipT > 0.f) return 0.f;
		return 0.5f * (idxCur + 1);
	}

	// Pasos de los modos de Span con un flanco de Activate.
	// Devuelve una máscara de canales a activar.
	int stepMask() {
		int mask = 0;
		switch (spanMode) {
			case CHANNEL_INDEX:
				if (selected >= 0) mask = 1 << selected;
				break;
			case ROUND: {
				mask = 1 << cursor;
				int st = roundStep();
				cursor = ((cursor + st) % N + N) % N;
			} break;
			case PARALLEL: {
				for (int i = 0; i < N; i++)
					if (counter % parallelDiv(i) == 0) mask |= 1 << i;
				counter++;
			} break;
			case BINARY: {
				// contador binario: el canal que elige Span lleva el bit que más cambia;
				// los demás, un bit más alto cuanto más lejos están. Cada canal se
				// activa en los pulsos en que su bit vale 1.
				counter++;
				int lsb = binaryLsb();
				for (int i = 0; i < N; i++) {
					int b = std::abs(i - lsb);
					if ((counter >> b) & 1u) mask |= 1 << i;
				}
			} break;
		}
		return mask;
	}

	// Round: pasos de 0 (12:00) a 7 hacia cada lado
	int roundStep() const { return (int) std::lround(clampf(span, -1.f, 1.f) * 7.f); }
	// Binary: canal del bit menos significativo (12:00 o derecha: canal 1)
	int binaryLsb() const { int s = spanChannel(); return s < 0 ? 0 : s; }

	// Canal apuntado por Span (Channel Index y cursor de Parallel): 12:00 = ninguno,
	// a la derecha del 1 al 8, a la izquierda del 8 al 1
	int spanChannel() const {
		int n = (int) std::floor(std::fabs(clampf(span, -1.f, 1.f)) * 8.f + 0.5f);
		if (n == 0) return -1;
		return span > 0.f ? n - 1 : N - n;
	}

	// Divisiones de Parallel: crecen hacia el lado al que se gira Span
	int parallelDiv(int i) const {
		float k = span >= 0.f ? i / 7.f : (7 - i) / 7.f;
		float l = std::min(std::fabs(span), 2.f);
		return 1 + (int) std::lround(15.f * l * k);
	}

	void reset() {
		cursor = 0;
		counter = 0;
	}

	// Muestra a muestra: avanza los 8 canales y calcula sus salidas
	void process() {
		const float amp = 9.f;
		float sh = shape;
		for (int i = 0; i < N; i++) {
			Channel& c = ch[i];
			c.ended = false;
			if (c.stage == Channel::RISE) {
				c.pos += c.riseRate;
				if (c.pos >= 1.f) { c.pos = 0.f; c.stage = Channel::FALL; c.env = 1.f; }
				else c.env = curve.apply(c.pos);
			}
			else if (c.stage == Channel::FALL) {
				c.pos += c.fallRate;
				if (c.pos >= 1.f) { c.pos = 0.f; c.stage = Channel::IDLE; c.env = 0.f; c.ended = true; }
				else c.env = curve.apply(1.f - c.pos);
			}
			// Strength (firmware 1.7.3): pasado el tope, sin submezcla, se suma DC
			// y la envolvente se encoge hasta quedar solo DC; por debajo del tope
			// negativo, espejo de la envolvente sobre DC positiva.
			float st = clampf(c.strength, -2.f, 2.f);
			float dc = 0.f;
			if (!submix && std::fabs(st) > 1.f) dc = std::fabs(st) - 1.f;
			else st = clampf(st, -1.f, 1.f);
			if (c.stage == Channel::IDLE) { c.out = amp * dc; continue; }

			float shaped = c.env;
			float d = clampf(c.osc, 0.f, 1.f);
			if (d > 0.f) {
				c.phase += c.freq * dt;
				bool wrap = false;
				if (c.phase >= 1.f) { c.phase -= std::floor(c.phase); wrap = true; }
				float o = wave(c, sh + c.shapeOfs, wrap);   // 0..1
				if (bipolar) shaped = c.env * ((1.f - d) + d * (2.f * o - 1.f));
				else shaped = c.env * ((1.f - d) + d * o);
			}
			if (dc <= 0.f) c.out = amp * st * shaped;
			else if (st > 0.f) c.out = amp * (dc + (1.f - dc) * shaped);
			else c.out = amp * (dc * (1.f - shaped) - (1.f - dc) * shaped);
		}
	}

	// Forma de la oscilación (0..1)
	float wave(Channel& c, float s, bool wrap) {
		float p = c.phase;
		float base;
		float sc = clampf(s, 0.f, 1.f);
		if (sc <= 0.001f) base = 1.f - p;                 // sierra de bajada
		else if (sc >= 0.999f) base = p;                  // rampa de subida
		else base = p < sc ? p / sc : (1.f - p) / (1.f - sc);
		if (s < 0.f) {                                    // CV por debajo: hacia ruido
			if (wrap || c.noise == 0.f) c.noise = 0.5f + 0.5f * rnd();
			float m = clampf(-s * 2.f, 0.f, 1.f);
			float white = 0.5f + 0.5f * rnd();
			base += (std::min(1.f, m * 2.f) * white - base) * m;
		}
		else if (s > 1.f) {                               // CV por encima: hacia cuadrada
			float m = clampf((s - 1.f) * 2.f, 0.f, 1.f);
			float sq = p < 0.5f ? 1.f : 0.f;
			base += (sq - base) * m;
		}
		return base;
	}

	// Fin de caída -> ciclos (Cycle ALL / Follow the Leader)
	void cycles() {
		if (!cycleOn) return;
		bool endedMask[N];
		for (int i = 0; i < N; i++) endedMask[i] = ch[i].ended;
		for (int i = 0; i < N; i++) {
			if (!endedMask[i]) continue;
			if (cycleMode == CYCLE_ALL) { if (ch[i].activate(curve)) pushIndex(i); }
			else { int j = (i + 1) % N; if (ch[j].activate(curve)) pushIndex(j); }
		}
	}

	// Submezcla: una salida conectada suma los canales sin conectar a su izquierda
	// y los quita de las siguientes. Exceso: plegado (unipolar) o saturación suave (bipolar).
	static float fold(float x) {
		const float L = 10.f;
		for (int k = 0; k < 4 && (x > L || x < -L); k++) x = x > L ? 2.f * L - x : -2.f * L - x;
		return clampf(x, -L, L);
	}
	static float soft(float x) {
		const float K = 8.f, L = 10.f;
		float a = std::fabs(x);
		if (a <= K) return x;
		float y = K + (L - K) * std::tanh((a - K) / (L - K));
		return x < 0.f ? -y : y;
	}
	void mixOutputs(const bool connected[N], float outV[N]) {
		if (!submix) { for (int i = 0; i < N; i++) outV[i] = ch[i].out; return; }
		float acc = 0.f;
		for (int i = 0; i < N; i++) {
			acc += ch[i].out;
			if (connected[i]) { outV[i] = bipolar ? soft(acc) : fold(acc); acc = 0.f; }
			else outV[i] = 0.f;
		}
	}
};

}  // namespace poli
