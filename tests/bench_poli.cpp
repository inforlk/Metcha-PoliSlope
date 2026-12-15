// Medida de CPU del motor: make bench
#include "../src/PoliEngine.hpp"
#include <chrono>
#include <cstdio>
using namespace poli;
int main() {
	Engine e; e.setSampleRate(48000.f); e.curve.set(0.6f); e.shape = 0.3f; e.bipolar = true;
	e.cycleOn = true;
	for (int i = 0; i < N; i++) { Channel& c = e.ch[i]; c.rise = 0.2f; c.fall = 0.5f; c.strength = 1.f; c.rate = 0.6f; c.osc = 0.8f; e.cook(c); e.fire(i); }
	const int S = 48000 * 20;
	float acc = 0.f;
	auto t0 = std::chrono::steady_clock::now();
	for (int s = 0; s < S; s++) { e.process(); e.cycles(); acc += e.ch[s & 7].out; }
	double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
	printf("8 canales activos con oscilación y curva: %.3f %% de un núcleo a 48 kHz (%.1f ns/muestra) [%g]\n", 100.0 * sec / 20.0, sec / S * 1e9, acc);
}
