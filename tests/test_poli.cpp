// Pruebas del motor de PoliSlope sin Rack: make test
#include "../src/PoliEngine.hpp"
#include <cstdio>
#include <vector>

using namespace poli;

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FALLO %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void setAll(Engine& e, float rise, float fall, float str = 1.f, float rate = 0.3f, float osc = 0.f) {
	for (int i = 0; i < N; i++) {
		Channel& c = e.ch[i];
		c.rise = rise; c.fall = fall; c.strength = str; c.rate = rate; c.osc = osc;
		e.cook(c);
	}
}

static float seconds(float knob) { return 0.001f * std::pow(2.f, knob * 14.29f); }

int main() {
	// 1. tiempos de subida y bajada
	{
		Engine e; e.setSampleRate(48000.f); e.curve.set(0.f);
		setAll(e, 0.5f, 0.6f);
		e.fire(0);
		int n = 0; float peak = 0.f; int peakAt = 0;
		while (e.ch[0].stage != Channel::IDLE && n < 48000 * 30) { e.process(); n++; if (e.ch[0].env > peak) { peak = e.ch[0].env; peakAt = n; } }
		float tr = peakAt / 48000.f, tt = n / 48000.f;
		CHECK(std::fabs(tr - seconds(0.5f)) / seconds(0.5f) < 0.01f, "subida %.4f s, esperado %.4f", tr, seconds(0.5f));
		CHECK(std::fabs(tt - seconds(0.5f) - seconds(0.6f)) / (seconds(0.5f) + seconds(0.6f)) < 0.01f, "total %.4f s", tt);
		CHECK(std::fabs(peak - 1.f) < 1e-6f, "pico %.6f", peak);
		CHECK(e.ch[0].out == 0.f, "reposo a 0 V");
		CHECK(std::fabs(seconds(0.f) - 0.001f) < 1e-6f && seconds(1.f) > 19.f && seconds(1.f) < 21.f, "rango 1 ms .. 20 s");
	}
	// 2. reactivación: ignorada en subida; en bajada vuelve a subir desde el nivel actual
	{
		Engine e; e.setSampleRate(48000.f); e.curve.set(0.7f);
		setAll(e, 0.4f, 0.5f);
		e.fire(0);
		for (int i = 0; i < 100; i++) e.process();
		float pos = e.ch[0].pos;
		CHECK(!e.ch[0].activate(e.curve), "activar en subida se ignora");
		CHECK(e.ch[0].pos == pos, "la subida sigue igual");
		while (e.ch[0].stage == Channel::RISE) e.process();
		for (int i = 0; i < 2000; i++) e.process();
		float lvl = e.ch[0].env;
		CHECK(e.ch[0].activate(e.curve), "activar en bajada");
		e.process();
		CHECK(std::fabs(e.ch[0].env - lvl) < 0.02f, "sin salto: %.4f -> %.4f", lvl, e.ch[0].env);
	}
	// 3. curvas: extremos, monotonía e inversa
	for (float c : {-1.f, -0.5f, 0.f, 0.5f, 1.f}) {
		Curve cv; cv.set(c);
		CHECK(cv.apply(0.f) == 0.f && std::fabs(cv.apply(1.f) - 1.f) < 1e-6f, "extremos curva %.1f", c);
		float prev = -1.f; bool mono = true; float maxErr = 0.f;
		for (int i = 0; i <= 100; i++) {
			float x = i / 100.f, y = cv.apply(x);
			if (y < prev) mono = false;
			prev = y;
			maxErr = std::max(maxErr, std::fabs(cv.apply(cv.inverse(y)) - y));
		}
		CHECK(mono, "monótona %.1f", c);
		CHECK(maxErr < 1e-3f, "inversa %.1f err %.5f", c, maxErr);
	}
	{
		Curve lg, ex; lg.set(-1.f); ex.set(1.f);
		CHECK(lg.apply(0.5f) > 0.5f && ex.apply(0.5f) < 0.5f, "log por encima, exp por debajo");
	}
	// 4. Channel Index: 12:00 ninguno, derecha 1..8, izquierda 8..1
	{
		Engine e;
		e.span = 0.f; CHECK(e.spanChannel() == -1, "12:00 = ninguno");
		e.span = 0.03f; CHECK(e.spanChannel() == -1, "zona muerta");
		e.span = 0.125f; CHECK(e.spanChannel() == 0, "derecha: canal 1");
		e.span = 1.f; CHECK(e.spanChannel() == 7, "a tope: canal 8");
		e.span = -0.125f; CHECK(e.spanChannel() == 7, "izquierda: canal 8");
		e.span = -1.f; CHECK(e.spanChannel() == 0, "izquierda a tope: canal 1");
		e.span = 3.f; CHECK(e.spanChannel() == 7, "CV fuera de rango");
		e.spanMode = Engine::CHANNEL_INDEX; e.selected = 4;
		CHECK(e.stepMask() == (1 << 4), "Activate dispara el canal apuntado");
	}
	// 5. Round
	{
		Engine e; e.spanMode = Engine::ROUND;
		e.span = 1.f / 8.f;
		std::vector<int> seq;
		for (int k = 0; k < 9; k++) { int m = e.stepMask(); for (int i = 0; i < N; i++) if (m >> i & 1) seq.push_back(i); }
		CHECK(seq.size() == 9 && seq[0] == 0 && seq[7] == 7 && seq[8] == 0, "span 1: 1..8 y vuelta");
		e.reset(); e.span = 2.f / 8.f; int hit = 0;
		for (int k = 0; k < 16; k++) hit |= e.stepMask();
		CHECK(hit == 0x55, "span 2: solo la mitad (0x%x)", hit);
		e.reset(); e.span = 3.f / 8.f; hit = 0;
		for (int k = 0; k < 8; k++) hit |= e.stepMask();
		CHECK(hit == 0xff, "span 3: los 8 canales");
		e.reset(); e.span = 4.f / 8.f; hit = 0;
		for (int k = 0; k < 8; k++) hit |= e.stepMask();
		CHECK(hit == 0x11, "span 4: alterna 2 canales");
		e.reset(); e.span = -1.f / 8.f; e.stepMask();
		CHECK(e.cursor == 7, "izquierda: hacia atrás");
		e.reset(); CHECK(e.cursor == 0, "Reset vuelve al canal 1");
	}
	// 6. Parallel
	{
		Engine e; e.spanMode = Engine::PARALLEL; e.span = 0.f;
		for (int i = 0; i < N; i++) CHECK(e.parallelDiv(i) == 1, "12:00: todos /1");
		e.span = 1.f;
		CHECK(e.parallelDiv(0) == 1 && e.parallelDiv(7) == 16, "derecha: canal 8 /16 (%d)", e.parallelDiv(7));
		e.span = -1.f;
		CHECK(e.parallelDiv(7) == 1 && e.parallelDiv(0) == 16, "izquierda: canal 1 /16");
		e.span = 1.f; e.reset();
		int cnt[N] = {};
		for (int k = 0; k < 160; k++) { int m = e.stepMask(); for (int i = 0; i < N; i++) cnt[i] += m >> i & 1; }
		CHECK(cnt[0] == 160 && cnt[7] == 10, "cuentas %d %d", cnt[0], cnt[7]);
	}
	// 7. Binary Counter: Span elige el canal del bit que más cambia
	{
		Engine e; e.spanMode = Engine::BINARY; e.span = 1.f / 8.f;   // canal 1
		int cnt[N] = {};
		for (int k = 0; k < 256; k++) { int m = e.stepMask(); for (int i = 0; i < N; i++) cnt[i] += m >> i & 1; }
		bool half = true;
		for (int i = 0; i < N; i++) half = half && cnt[i] == 128;
		CHECK(half, "cada canal activo la mitad del tiempo (%d %d %d)", cnt[0], cnt[1], cnt[7]);
		e.reset(); int m1 = e.stepMask(), m2 = e.stepMask();
		CHECK((m1 & 1) && !(m2 & 1) && (m2 & 2), "canal 1 cambia en cada pulso, canal 2 cada dos");
		e.reset(); e.span = -1.f / 8.f;   // canal 8: contador hacia la izquierda
		m1 = e.stepMask(); m2 = e.stepMask();
		CHECK((m1 >> 7 & 1) && !(m2 >> 7 & 1) && (m2 >> 6 & 1), "izquierda: el bit rápido es el canal 8");
		e.reset(); e.span = 4.f / 8.f;    // canal 4 en el centro: los vecinos de los dos lados comparten bit
		m1 = e.stepMask(); m2 = e.stepMask();
		CHECK((m1 >> 3 & 1) && (m2 >> 2 & 1) && (m2 >> 4 & 1), "canal elegido en medio: cuenta hacia los dos lados");
		e.reset(); CHECK(e.counter == 0, "Reset pone el contador a cero");
	}
	// 7b. salida Channel Index: 0,5 V por canal, ráfaga de 5 ms, 0 V al acabar
	{
		Engine e; e.setSampleRate(48000.f); e.curve.set(0.f);
		setAll(e, 0.3f, 0.3f);
		e.fire(1); e.fire(4);
		float v0 = e.indexOut();
		CHECK(std::fabs(v0 - 1.f) < 1e-4f, "primero el canal 2 (1 V): %f", v0);
		float v = 0.f; for (int k = 0; k < 250; k++) { e.process(); v = e.indexOut(); }
		CHECK(std::fabs(v - 2.5f) < 1e-4f, "a los 5 ms, canal 5 (2,5 V): %f", v);
		for (int k = 0; k < 1500; k++) { e.process(); e.indexOut(); }   // ya en la caída
		e.fire(4); e.process(); v = e.indexOut();
		CHECK(v == 0.f, "redisparar el mismo canal baja un momento a 0 V");
		for (int k = 0; k < 200; k++) { e.process(); v = e.indexOut(); }
		CHECK(std::fabs(v - 2.5f) < 1e-4f, "y vuelve a 2,5 V");
		for (int k = 0; k < 48000 * 3; k++) { e.process(); v = e.indexOut(); }
		CHECK(v == 0.f, "0 V cuando acaba la función");
	}
	// 7c. Strength por encima del tope (firmware 1.7.3): DC sin submezcla
	{
		Engine e; e.setSampleRate(48000.f); e.curve.set(0.f);
		setAll(e, 0.3f, 0.3f);
		for (int i = 0; i < N; i++) e.ch[i].strength = 1.5f;
		e.process();
		CHECK(std::fabs(e.ch[0].out - 4.5f) < 1e-3f, "reposo: DC de 4,5 V (%f)", e.ch[0].out);
		for (int i = 0; i < N; i++) e.ch[i].strength = 2.f;
		e.fire(0); for (int k = 0; k < 2000; k++) e.process();
		CHECK(std::fabs(e.ch[0].out - 9.f) < 1e-3f, "al doble solo queda DC");
		e.submix = true; for (int i = 0; i < N; i++) e.ch[i].strength = 1.5f;
		e.process();
		CHECK(e.ch[1].out == 0.f, "con submezcla no hay DC");
	}
	// 8. ciclos
	{
		Engine e; e.setSampleRate(48000.f); e.curve.set(0.f);
		setAll(e, 0.f, 0.f);   // 1 ms + 1 ms
		e.cycleOn = true; e.cycleMode = Engine::CYCLE_ALL;
		e.fire(2);
		int restarts = 0;
		for (int i = 0; i < 4800; i++) { e.process(); if (e.ch[2].ended) restarts++; e.cycles(); }
		CHECK(restarts >= 45 && restarts <= 50, "Cycle ALL: %d ciclos en 100 ms", restarts);
		Engine f; f.setSampleRate(48000.f); f.curve.set(0.f);
		setAll(f, 0.f, 0.f);
		f.cycleOn = true; f.cycleMode = Engine::FOLLOW_LEADER;
		f.fire(6);
		std::vector<int> order;
		for (int i = 0; i < 48000 && order.size() < 4; i++) {
			f.process();
			for (int c = 0; c < N; c++) if (f.ch[c].ended) order.push_back(c);
			f.cycles();
		}
		CHECK(order.size() == 4 && order[0] == 6 && order[1] == 7 && order[2] == 0 && order[3] == 1, "Follow the Leader 7 -> 8 -> 1 -> 2");
	}
	// 9. submezcla
	{
		Engine e; e.submix = true;
		for (int i = 0; i < N; i++) e.ch[i].out = 1.f + i;
		bool con[N] = {false, false, true, false, false, false, false, true};
		float o[N];
		e.mixOutputs(con, o);
		CHECK(o[2] == 6.f, "salida 3 = 1+2+3 (%.1f)", o[2]);
		CHECK(std::fabs(o[7] - Engine::fold(4 + 5 + 6 + 7 + 8)) < 1e-5f, "salida 8 = 4..8 plegado");
		CHECK(std::fabs(Engine::fold(12.f) - 8.f) < 1e-5f, "plegado 12 -> 8");
		CHECK(Engine::soft(30.f) <= 10.f && Engine::soft(5.f) == 5.f, "saturación suave");
		e.submix = false; e.mixOutputs(con, o);
		CHECK(o[0] == 1.f && o[7] == 8.f, "sin submezcla: cada canal en su salida");
	}
	// 10. oscilación: frecuencia y 1 V/oct
	{
		Engine e; e.setSampleRate(48000.f); e.curve.set(0.f);
		setAll(e, 0.f, 1.f, 1.f, 0.5f, 1.f);
		float f0 = e.ch[0].freq;
		CHECK(std::fabs(f0 - 0.25f * std::pow(2.f, 7.f)) < 0.05f, "rate 50%% = 32 Hz (%.3f)", f0);
		e.ch[0].rate = 0.5f + 1.f / 14.f; e.cook(e.ch[0]);
		CHECK(std::fabs(e.ch[0].freq / f0 - 2.f) < 0.001f, "1 V = una octava");
		e.ch[0].rate = 0.f; e.cook(e.ch[0]);
		CHECK(std::fabs(e.ch[0].freq - 0.25f) < 1e-4f, "más lento: 4 s por ciclo");
		e.bipolar = true; e.ch[0].rate = 0.5f; e.cook(e.ch[0]);
		CHECK(std::fabs(e.ch[0].freq / f0 - 4.f) < 0.001f, "bipolar 2 octavas más rápido");
		// contar ciclos de una oscilación bipolar a 440 Hz
		e.ch[0].rate = std::log2(440.f / 0.25f) / 14.f - 2.f / 14.f; e.cook(e.ch[0]);
		e.fire(0);
		int zc = 0; float prev = 0.f;
		for (int i = 0; i < 48000 && e.ch[0].stage != Channel::IDLE; i++) {
			e.process();
			if (e.ch[0].stage == Channel::FALL && prev < 0.f && e.ch[0].out >= 0.f) zc++;
			prev = e.ch[0].out;
		}
		CHECK(std::abs(zc - 440) <= 3, "440 Hz: %d cruces en 1 s", zc);
	}
	// 11. formas y valores extremos sin NaN
	{
		Engine e; e.setSampleRate(44100.f);
		bool ok = true;
		for (float sh : {-1.f, -0.2f, 0.f, 0.25f, 0.5f, 1.f, 1.3f, 2.f}) {
			for (float b : {0.f, 1.f}) {
				e.bipolar = b > 0.f; e.shape = sh; e.curve.set(sh - 0.5f);
				setAll(e, -2.f, 3.f, 1.5f, 3.f, 1.f);
				for (int i = 0; i < N; i++) e.fire(i);
				for (int k = 0; k < 20000; k++) {
					e.process();
					for (int i = 0; i < N; i++) if (!std::isfinite(e.ch[i].out) || std::fabs(e.ch[i].out) > 11.f) ok = false;
				}
			}
		}
		CHECK(ok, "sin NaN ni más de 11 V con parámetros extremos");
		Channel c; c.phase = 0.25f; e.shape = 0.f;
		CHECK(std::fabs(e.wave(c, 0.f, false) - 0.75f) < 1e-6f, "sierra de bajada");
		CHECK(std::fabs(e.wave(c, 1.f, false) - 0.25f) < 1e-6f, "rampa de subida");
		CHECK(std::fabs(e.wave(c, 0.5f, false) - 0.5f) < 1e-6f, "triángulo");
	}
	// 12. Spread: pesos
	{
		Engine e; e.setSpread(1.f);
		CHECK(e.spreadW[0] == 0.f && e.spreadW[7] == 1.f, "derecha favorece al 8");
		e.setSpread(-1.f);
		CHECK(e.spreadW[0] == 1.f && e.spreadW[7] == 0.f, "izquierda favorece al 1");
		e.setSpread(0.f);
		bool z = true; for (int i = 0; i < N; i++) z &= e.spreadW[i] == 0.f;
		CHECK(z, "12:00 sin efecto");
	}
	// 13. strength y salida
	{
		Engine e; e.setSampleRate(48000.f); e.curve.set(0.f);
		setAll(e, 0.f, 0.8f, -1.f);
		e.fire(3);
		float mn = 0.f;
		for (int i = 0; i < 2000; i++) { e.process(); mn = std::min(mn, e.ch[3].out); }
		CHECK(std::fabs(mn + 9.f) < 0.01f, "Strength -100%% = -9 V (%.3f)", mn);
	}
	printf("%d/%d comprobaciones correctas\n", checks - fails, checks);
	return fails ? 1 : 0;
}
