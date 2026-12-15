// Metcha PoliSlope: generador de funciones de 8 canales (Rise/Fall + oscilación)
#include "plugin.hpp"
#include "PoliEngine.hpp"
#include "PoliLayout.hpp"

typedef poli::Engine PEngine;
using poli::N;

struct MetchaPoliSlope : Module {
	enum ParamId {
		SPAN_PARAM, SPAN_ATT_PARAM, SPREAD_PARAM, CURVE_PARAM, SHAPE_PARAM,
		STRENGTH_PARAM, STRENGTH_ATT_PARAM,
		RISE_PARAM, RISE_ATT_PARAM, FALL_PARAM, FALL_ATT_PARAM,
		RATE_PARAM, RATE_ATT_PARAM, OSC_PARAM, OSC_ATT_PARAM,
		CYCLE_PARAM, MODE_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		ACTIVATE_INPUT, ACCUM_INPUT, SPAN_INPUT, SPREAD_INPUT, CURVE_INPUT, SHAPE_INPUT,
		STRENGTH_INPUT, RISE_INPUT, FALL_INPUT, CYCLE_INPUT, RESET_INPUT, RATE_INPUT, OSC_INPUT,
		INPUTS_LEN
	};
	enum OutputId { INDEX_OUTPUT, ENUMS(CH_OUTPUT, 8), OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	// ventanas de luz (mismo orden que poli_layout::WINDOWS)
	enum Win { W_SPAN, W_BOLT_CYCLE, W_BOLT_MODE, W_CH1, W_LEN = W_CH1 + 8 };

	PEngine eng;
	bool cycleButton = false;     // ciclo activado con el botón
	bool polyOut = false;         // salida 8 polifónica con los 8 canales
	float cvS[PEngine::P_LEN][N] = {};   // CV tomada en la activación (diseminación)

	dsp::SchmittTrigger actTrig, accTrig, resetTrig, cycTrig;
	dsp::ClockDivider ctrlDiv, uiDiv;
	bool cycleWas = false;
	int prevSel = -1;

	// botones (mantener 1 s = función secundaria)
	struct Btn { bool down = false, used = false; float held = 0.f; };
	Btn bCycle, bMode;
	bool comboUsed = false;
	float comboHeld = 0.f;

	// luces
	float lc[W_LEN][3] = {};
	float spreadShow = 0.f, lastSpread = 0.f, flashT = 0.f, bootT = 0.6f;

	MetchaPoliSlope() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam(SPAN_PARAM, -1.f, 1.f, 0.f, "Span");
		configParam(SPAN_ATT_PARAM, -1.f, 1.f, 0.f, "Span CV attenuverter", "%", 0.f, 100.f);
		configParam(SPREAD_PARAM, -1.f, 1.f, 0.f, "Spread (left favours channel 1, right channel 8)", "%", 0.f, 100.f);
		configParam(CURVE_PARAM, -1.f, 1.f, 0.f, "Curve (log / lin / exp)");
		configParam(SHAPE_PARAM, 0.f, 1.f, 0.5f, "Oscillation shape (falling saw / triangle / rising ramp)");
		configParam(STRENGTH_PARAM, -1.f, 1.f, 0.8f, "Strength", "%", 0.f, 100.f);
		configParam(STRENGTH_ATT_PARAM, -1.f, 1.f, 0.f, "Strength CV / Spread amount", "%", 0.f, 100.f);
		configParam(RISE_PARAM, 0.f, 1.f, 0.35f, "Rise", "%", 0.f, 100.f);
		configParam(RISE_ATT_PARAM, -1.f, 1.f, 0.f, "Rise CV / Spread amount", "%", 0.f, 100.f);
		configParam(FALL_PARAM, 0.f, 1.f, 0.5f, "Fall", "%", 0.f, 100.f);
		configParam(FALL_ATT_PARAM, -1.f, 1.f, 0.f, "Fall CV / Spread amount", "%", 0.f, 100.f);
		configParam(RATE_PARAM, 0.f, 1.f, 0.3f, "Oscillation rate", "%", 0.f, 100.f);
		configParam(RATE_ATT_PARAM, -1.f, 1.f, 0.f, "Rate CV attenuverter (full right = 1 V/oct)", "%", 0.f, 100.f);
		configParam(OSC_PARAM, 0.f, 1.f, 0.f, "Oscillation depth", "%", 0.f, 100.f);
		configParam(OSC_ATT_PARAM, -1.f, 1.f, 0.f, "Osc CV / Spread amount", "%", 0.f, 100.f);
		configButton(CYCLE_PARAM, "Cycle (hold 1 s: Cycle ALL / Follow the Leader; hold with Mode: submix)");
		configButton(MODE_PARAM, "Mode (Span mode; hold 1 s: oscillation bias)");
		configInput(ACTIVATE_INPUT, "Activate");
		configInput(ACCUM_INPUT, "Accumulate");
		configInput(SPAN_INPUT, "Span CV");
		configInput(SPREAD_INPUT, "Spread CV");
		configInput(CURVE_INPUT, "Curve CV");
		configInput(SHAPE_INPUT, "Shape CV");
		configInput(STRENGTH_INPUT, "Strength CV");
		configInput(RISE_INPUT, "Rise CV");
		configInput(FALL_INPUT, "Fall CV");
		configInput(CYCLE_INPUT, "Cycle gate");
		configInput(RESET_INPUT, "Reset");
		configInput(RATE_INPUT, "Rate CV");
		configInput(OSC_INPUT, "Osc CV");
		configOutput(INDEX_OUTPUT, "Channel Index (0.5 V per channel)");
		for (int i = 0; i < N; i++) configOutput(CH_OUTPUT + i, string::f("Channel %d", i + 1));
		ctrlDiv.setDivision(8);
		uiDiv.setDivision(64);
		onSampleRateChange();
	}

	void onSampleRateChange() override { eng.setSampleRate(APP->engine->getSampleRate()); }

	void onReset() override {
		eng = PEngine();
		onSampleRateChange();
		cycleButton = false;
		polyOut = false;
		bootT = 0.6f;
	}

	// ---------------------------------------------------------------- parámetros
	struct PDef { int knob, att, input; float cvScale, spreadScale; };
	static const PDef& pdef(int p) {
		static const PDef d[PEngine::P_LEN] = {
			{RISE_PARAM, RISE_ATT_PARAM, RISE_INPUT, 1.f / 8.f, 1.f},
			{FALL_PARAM, FALL_ATT_PARAM, FALL_INPUT, 1.f / 8.f, 1.f},
			{STRENGTH_PARAM, STRENGTH_ATT_PARAM, STRENGTH_INPUT, 1.f / 5.f, 1.f},
			{RATE_PARAM, RATE_ATT_PARAM, RATE_INPUT, 1.f / 14.f, 0.f},    // 1 V/oct con el atenuador a tope; Rate no se reparte con Spread
			{OSC_PARAM, OSC_ATT_PARAM, OSC_INPUT, 1.f / 8.f, 1.f},
		};
		return d[p];
	}

	// Toma la CV de las entradas conectadas para un canal que se acaba de activar
	void sampleCV(int i) {
		for (int p = 0; p < PEngine::P_LEN; p++) {
			const PDef& d = pdef(p);
			if (inputs[d.input].isConnected()) cvS[p][i] = inputs[d.input].getVoltage() * d.cvScale;
		}
	}

	float pk[PEngine::P_LEN] = {}, pa[PEngine::P_LEN] = {};
	bool pc[PEngine::P_LEN] = {};

	// knob + atenuverter x (CV tomada en la activación, o peso de Spread)
	void channelParams(int i) {
		float v[PEngine::P_LEN];
		for (int p = 0; p < PEngine::P_LEN; p++)
			v[p] = pk[p] + pa[p] * (pc[p] ? cvS[p][i] : eng.spreadW[i] * pdef(p).spreadScale);
		poli::Channel& c = eng.ch[i];
		c.rise = v[PEngine::P_RISE];
		c.fall = v[PEngine::P_FALL];
		c.strength = v[PEngine::P_STRENGTH];
		c.rate = v[PEngine::P_RATE];
		c.osc = v[PEngine::P_OSC];
		c.shapeOfs = 0.5f * eng.spreadW[i];   // Spread también reparte Shape (la CV de Shape no)
		eng.cook(c);
	}

	void control() {
		float spreadK = params[SPREAD_PARAM].getValue();
		float s = inputs[SPREAD_INPUT].isConnected() ? spreadK * inputs[SPREAD_INPUT].getVoltage() / 5.f : spreadK;
		eng.setSpread(s);
		eng.curve.set(params[CURVE_PARAM].getValue() + inputs[CURVE_INPUT].getVoltage() / 5.f);
		eng.shape = params[SHAPE_PARAM].getValue() + inputs[SHAPE_INPUT].getVoltage() / 10.f;
		eng.span = params[SPAN_PARAM].getValue() + params[SPAN_ATT_PARAM].getValue() * inputs[SPAN_INPUT].getVoltage() / 4.f;

		for (int p = 0; p < PEngine::P_LEN; p++) {
			const PDef& d = pdef(p);
			pk[p] = params[d.knob].getValue();
			pa[p] = params[d.att].getValue();
			pc[p] = inputs[d.input].isConnected();
		}
		for (int i = 0; i < N; i++) channelParams(i);
		if (std::fabs(spreadK - lastSpread) > 0.002f) { spreadShow = 1.5f; lastSpread = spreadK; }
	}

	// Activaciones desde fuera: pasan por Accumulate
	void request(int mask) {
		if (!mask) return;
		if (inputs[ACCUM_INPUT].isConnected() && inputs[ACCUM_INPUT].getVoltage() < 1.f) {
			for (int i = 0; i < N; i++) if (mask & (1 << i)) eng.held[i] = true;
			return;
		}
		for (int i = 0; i < N; i++) if (mask & (1 << i)) eng.fire(i);
	}

	// ---------------------------------------------------------------- botones
	void buttons(float dt) {
		bool c = params[CYCLE_PARAM].getValue() > 0.5f, m = params[MODE_PARAM].getValue() > 0.5f;
		// los dos a la vez: submezcla
		if (c && m) {
			comboHeld += dt;
			if (comboHeld >= 1.f && !comboUsed) { eng.submix = !eng.submix; flashT = 0.9f; comboUsed = true; }
			bCycle.used = bMode.used = true;
		}
		else comboHeld = 0.f;
		if (!c && !m) comboUsed = false;

		auto handle = [&](Btn& b, bool down, std::function<void()> onShort, std::function<void()> onLong) {
			if (down) {
				if (!b.down) { b.down = true; b.held = 0.f; b.used = false; }
				b.held += dt;
				if (b.held >= 1.f && !b.used) { onLong(); b.used = true; }
			}
			else if (b.down) {
				b.down = false;
				if (!b.used) onShort();
			}
		};
		handle(bCycle, c, [&] { cycleButton = !cycleButton; },
		       [&] { eng.cycleMode = eng.cycleMode == PEngine::CYCLE_ALL ? PEngine::FOLLOW_LEADER : PEngine::CYCLE_ALL; });
		handle(bMode, m, [&] { eng.spanMode = (eng.spanMode + 1) % PEngine::SPAN_MODES; eng.reset(); prevSel = -1; },
		       [&] { eng.bipolar = !eng.bipolar; });
	}

	// ---------------------------------------------------------------- audio
	void process(const ProcessArgs& args) override {
		if (uiDiv.process()) {
			float dtu = args.sampleTime * uiDiv.getDivision();
			buttons(dtu);
			lights(dtu);
		}
		if (ctrlDiv.process()) control();

		// disparos
		if (resetTrig.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 1.f)) {
			// Channel Index: Reset redispara el canal elegido (sin pasar por Accumulate)
			if (eng.spanMode == PEngine::CHANNEL_INDEX) eng.fire(eng.selected);
			eng.reset();
		}
		if (eng.spanMode == PEngine::CHANNEL_INDEX) {
			int sel = eng.spanChannel();
			if (sel != prevSel) {
				// sin cable en Activate, apuntar a un canal lo activa
				if (sel >= 0 && !inputs[ACTIVATE_INPUT].isConnected()) request(1 << sel);
				prevSel = sel;
			}
			eng.selected = sel;
		}
		if (actTrig.process(inputs[ACTIVATE_INPUT].getVoltage(), 0.1f, 1.f)) request(eng.stepMask());
		if (accTrig.process(inputs[ACCUM_INPUT].getVoltage(), 0.1f, 1.f)) {
			for (int i = 0; i < N; i++) if (eng.held[i]) { eng.held[i] = false; eng.fire(i); }
		}

		// ciclo: botón, o entrada Cycle (ignorada si el botón lo tiene activado)
		bool cyc = cycleButton || inputs[CYCLE_INPUT].getVoltage() >= 1.f;
		if (cyc && !cycleWas && eng.cycleMode == PEngine::CYCLE_ALL)
			for (int i = 0; i < N; i++) eng.ch[i].activate(eng.curve);
		cycleWas = cyc;
		eng.cycleOn = cyc;

		for (int i = 0; i < N; i++)
			if (eng.ch[i].justActivated) {
				eng.ch[i].justActivated = false;
				sampleCV(i);
				channelParams(i);   // la CV nueva cuenta desde esta misma muestra
			}

		eng.process();
		eng.cycles();

		// salidas
		bool connected[N];
		float outV[N];
		for (int i = 0; i < N; i++) connected[i] = outputs[CH_OUTPUT + i].isConnected();
		eng.mixOutputs(connected, outV);
		for (int i = 0; i < N; i++) outputs[CH_OUTPUT + i].setVoltage(outV[i]);
		if (polyOut) {
			outputs[CH_OUTPUT + 7].setChannels(8);
			for (int i = 0; i < N; i++) outputs[CH_OUTPUT + 7].setVoltage(eng.ch[i].out, i);
		}
		else outputs[CH_OUTPUT + 7].setChannels(1);
		outputs[INDEX_OUTPUT].setVoltage(eng.indexOut());
	}

	// ---------------------------------------------------------------- luces
	void setL(int w, float r, float g, float b) { lc[w][0] = r; lc[w][1] = g; lc[w][2] = b; }

	void lights(float dt) {
		spreadShow = std::max(0.f, spreadShow - dt);
		flashT = std::max(0.f, flashT - dt);
		bootT = std::max(0.f, bootT - dt);

		// ventana SPAN: modo
		switch (eng.spanMode) {
			case PEngine::CHANNEL_INDEX: {
				// blanco intenso cuando está listo para recibir índices de otro módulo:
				// atenuador de Span a tope, Span a las 12 y nada en Activate, Accumulate ni Reset
				bool ready = params[SPAN_ATT_PARAM].getValue() > 0.98f && std::fabs(params[SPAN_PARAM].getValue()) < 0.02f
				             && !inputs[ACTIVATE_INPUT].isConnected() && !inputs[ACCUM_INPUT].isConnected()
				             && !inputs[RESET_INPUT].isConnected();
				float w = ready ? 1.f : 0.5f;
				setL(W_SPAN, w, w, w);
			} break;
			case PEngine::ROUND:
				if (eng.roundStep() < 0) setL(W_SPAN, 0.55f, 1.f, 0.f);
				else setL(W_SPAN, 1.f, 0.82f, 0.f);
				break;
			case PEngine::PARALLEL: setL(W_SPAN, 0.1f, 0.55f, 1.f); break;
			default: setL(W_SPAN, 1.f, 0.1f, 0.85f); break;
		}
		// rayos
		if (eng.cycleOn) {
			if (eng.cycleMode == PEngine::CYCLE_ALL) setL(W_BOLT_CYCLE, 0.55f, 0.15f, 1.f);
			else setL(W_BOLT_CYCLE, 1.f, 0.3f, 0.65f);
		}
		else setL(W_BOLT_CYCLE, 0.f, 0.f, 0.f);
		if (eng.bipolar) setL(W_BOLT_MODE, 1.f, 0.45f, 0.f);
		else setL(W_BOLT_MODE, 0.f, 0.f, 0.f);
		if (flashT > 0.f) {
			bool on = ((int) ((0.9f - flashT) / 0.15f)) % 2 == 0;
			float r = eng.submix ? 0.f : 1.f, g = eng.submix ? 1.f : 0.f;
			setL(W_BOLT_CYCLE, on * r, on * g, 0.f);
			setL(W_BOLT_MODE, on * r, on * g, 0.f);
		}

		// canales
		int cur = -1;
		if (eng.spanMode == PEngine::CHANNEL_INDEX) cur = eng.selected;
		else if (eng.spanMode == PEngine::ROUND) cur = eng.cursor;
		else if (eng.spanMode == PEngine::PARALLEL) cur = eng.spanChannel();
		float sf = std::min(1.f, spreadShow / 0.3f);
		for (int i = 0; i < N; i++) {
			int w = W_CH1 + i;
			if (eng.held[i]) { setL(w, 1.f, 0.42f, 0.f); continue; }
			if (i == cur) { setL(w, 1.f, 1.f, 1.f); continue; }
			float v = eng.ch[i].out / 9.f;
			float r = v < 0.f ? std::min(1.f, -v) : 0.f, g = v > 0.f ? std::min(1.f, v) : 0.f;
			float b = sf * eng.spreadW[i];
			setL(w, r, g, std::max(b, 0.f));
		}
		if (bootT > 0.f) {   // arranque (firmware 1.7.3): rayo derecho y canales 2, 3, 4, 7 y 8 en rojo
			setL(W_BOLT_MODE, 1.f, 0.f, 0.f);
			for (int i : {1, 2, 3, 6, 7}) setL(W_CH1 + i, 1.f, 0.f, 0.f);
		}
	}

	// ---------------------------------------------------------------- estado
	json_t* dataToJson() override {
		json_t* r = json_object();
		json_object_set_new(r, "spanMode", json_integer(eng.spanMode));
		json_object_set_new(r, "cycleMode", json_integer(eng.cycleMode));
		json_object_set_new(r, "cycle", json_boolean(cycleButton));
		json_object_set_new(r, "bipolar", json_boolean(eng.bipolar));
		json_object_set_new(r, "submix", json_boolean(eng.submix));
		json_object_set_new(r, "polyOut", json_boolean(polyOut));
		json_object_set_new(r, "cursor", json_integer(eng.cursor));
		return r;
	}
	void dataFromJson(json_t* r) override {
		if (json_t* j = json_object_get(r, "spanMode")) eng.spanMode = clamp((int) json_integer_value(j), 0, PEngine::SPAN_MODES - 1);
		if (json_t* j = json_object_get(r, "cycleMode")) eng.cycleMode = clamp((int) json_integer_value(j), 0, 1);
		if (json_t* j = json_object_get(r, "cycle")) cycleButton = json_boolean_value(j);
		if (json_t* j = json_object_get(r, "bipolar")) eng.bipolar = json_boolean_value(j);
		if (json_t* j = json_object_get(r, "submix")) eng.submix = json_boolean_value(j);
		if (json_t* j = json_object_get(r, "polyOut")) polyOut = json_boolean_value(j);
		if (json_t* j = json_object_get(r, "cursor")) eng.cursor = clamp((int) json_integer_value(j), 0, N - 1);
	}
};

// ==================================================================== widgets

static std::shared_ptr<window::Svg> compSvg(const std::string& name) {
	return Svg::load(asset::plugin(pluginInstance, "res/components/" + name + ".svg"));
}

static Vec mmv(const float* p) { return mm2px(Vec(p[0], p[1])); }

template <bool BIG>
struct PoliKnob : app::SvgKnob {
	PoliKnob() {
		minAngle = -0.83f * M_PI;
		maxAngle = 0.83f * M_PI;
		widget::SvgWidget* bg = new widget::SvgWidget;
		bg->setSvg(compSvg(BIG ? "PoliKnobBig_bg" : "PoliKnob_bg"));
		fb->addChildBelow(bg, tw);
		setSvg(compSvg(BIG ? "PoliKnobBig" : "PoliKnob"));
	}
};

struct PoliButton : app::SvgSwitch {
	PoliButton() {
		momentary = true;
		addFrame(compSvg("PoliButton_0"));
		addFrame(compSvg("PoliButton_1"));
	}
};

struct PoliJack : app::SvgPort {
	PoliJack() { setSvg(compSvg("PoliJack")); }
};

// Ventanas de luz calcadas de la foto: SPAN, los dos rayos y las 8 de canal
struct PoliLights : TransparentWidget {
	MetchaPoliSlope* module = nullptr;

	void drawWin(NVGcontext* vg, int w, NVGcolor col) {
		const float* d = poli_layout::WINDOWS[w];
		int len = poli_layout::WINDOWS_LEN[w];
		float k = mm2px(1.f);
		nvgBeginPath(vg);
		for (int i = 0; i < len;) {
			int n = (int) d[i];
			bool hole = d[i + 1] > 0.5f;
			const float* p = d + i + 2;
			nvgMoveTo(vg, p[0] * k, p[1] * k);
			for (int j = 1; j < n; j++) nvgLineTo(vg, p[2 * j] * k, p[2 * j + 1] * k);
			nvgClosePath(vg);
			nvgPathWinding(vg, hole ? NVG_HOLE : NVG_SOLID);
			i += 2 + 2 * n;
		}
		nvgFillColor(vg, col);
		nvgFill(vg);
	}

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1 || !module) return;
		for (int w = 0; w < MetchaPoliSlope::W_LEN; w++) {
			const float* c = module->lc[w];
			float m = std::max(c[0], std::max(c[1], c[2]));
			if (m < 0.01f) continue;
			m = std::min(m, 1.f);
			float mx = std::max(c[0], std::max(c[1], c[2]));
			NVGcolor col = nvgRGBAf(c[0] / mx, c[1] / mx, c[2] / mx, 0.25f + 0.75f * m);
			drawWin(args.vg, w, col);
		}
	}
};

struct MetchaPoliSlopeWidget : ModuleWidget {
	MetchaPoliSlopeWidget(MetchaPoliSlope* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/MetchaPoliSlope.svg")));
		namespace L = poli_layout;
		using M = MetchaPoliSlope;

		PoliLights* lw = createWidget<PoliLights>(Vec(0, 0));
		lw->box.size = box.size;
		lw->module = module;
		addChild(lw);

		addParam(createParamCentered<PoliKnob<true>>(mmv(L::SPAN_PARAM), module, M::SPAN_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::SPAN_ATT_PARAM), module, M::SPAN_ATT_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::SPREAD_PARAM), module, M::SPREAD_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::CURVE_PARAM), module, M::CURVE_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::SHAPE_PARAM), module, M::SHAPE_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::STRENGTH_PARAM), module, M::STRENGTH_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::STRENGTH_ATT_PARAM), module, M::STRENGTH_ATT_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::RISE_PARAM), module, M::RISE_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::RISE_ATT_PARAM), module, M::RISE_ATT_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::FALL_PARAM), module, M::FALL_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::FALL_ATT_PARAM), module, M::FALL_ATT_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::RATE_PARAM), module, M::RATE_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::RATE_ATT_PARAM), module, M::RATE_ATT_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::OSC_PARAM), module, M::OSC_PARAM));
		addParam(createParamCentered<PoliKnob<false>>(mmv(L::OSC_ATT_PARAM), module, M::OSC_ATT_PARAM));
		addParam(createParamCentered<PoliButton>(mmv(L::CYCLE_PARAM), module, M::CYCLE_PARAM));
		addParam(createParamCentered<PoliButton>(mmv(L::MODE_PARAM), module, M::MODE_PARAM));

		addInput(createInputCentered<PoliJack>(mmv(L::ACTIVATE_INPUT), module, M::ACTIVATE_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::ACCUM_INPUT), module, M::ACCUM_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::SPAN_INPUT), module, M::SPAN_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::SPREAD_INPUT), module, M::SPREAD_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::CURVE_INPUT), module, M::CURVE_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::SHAPE_INPUT), module, M::SHAPE_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::STRENGTH_INPUT), module, M::STRENGTH_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::RISE_INPUT), module, M::RISE_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::FALL_INPUT), module, M::FALL_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::CYCLE_INPUT), module, M::CYCLE_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::RESET_INPUT), module, M::RESET_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::RATE_INPUT), module, M::RATE_INPUT));
		addInput(createInputCentered<PoliJack>(mmv(L::OSC_INPUT), module, M::OSC_INPUT));
		addOutput(createOutputCentered<PoliJack>(mmv(L::INDEX_OUTPUT), module, M::INDEX_OUTPUT));
		const float* chp[8] = {L::CH1_OUTPUT, L::CH2_OUTPUT, L::CH3_OUTPUT, L::CH4_OUTPUT,
		                       L::CH5_OUTPUT, L::CH6_OUTPUT, L::CH7_OUTPUT, L::CH8_OUTPUT};
		for (int i = 0; i < 8; i++) addOutput(createOutputCentered<PoliJack>(mmv(chp[i]), module, M::CH_OUTPUT + i));

		// tornillos en los agujeros de la foto
		const float sc[4][2] = {{7.5f, 2.85f}, {94.0f, 2.85f}, {7.5f, 125.7f}, {94.0f, 125.7f}};
		for (auto& s : sc) addChild(createWidgetCentered<ScrewBlack>(mm2px(Vec(s[0], s[1]))));
	}

	void appendContextMenu(Menu* menu) override {
		MetchaPoliSlope* m = dynamic_cast<MetchaPoliSlope*>(module);
		if (!m) return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createIndexSubmenuItem("Span mode", {"Channel Index", "Round", "Parallel", "Binary Counter"},
			[=] { return m->eng.spanMode; }, [=](int i) { m->eng.spanMode = i; m->eng.reset(); }));
		menu->addChild(createIndexSubmenuItem("Cycle mode", {"Cycle ALL", "Follow the Leader"},
			[=] { return m->eng.cycleMode; }, [=](int i) { m->eng.cycleMode = i; }));
		menu->addChild(createBoolPtrMenuItem("Bipolar oscillation", "", &m->eng.bipolar));
		menu->addChild(createBoolPtrMenuItem("Submixing", "", &m->eng.submix));
		menu->addChild(createBoolPtrMenuItem("Output 8: polyphonic (all 8 channels)", "", &m->polyOut));
	}
};

Model* modelMetchaPoliSlope = createModel<MetchaPoliSlope, MetchaPoliSlopeWidget>("MetchaPoliSlope");
