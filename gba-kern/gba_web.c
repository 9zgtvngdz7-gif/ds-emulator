/* GBA-Kern fuer den DS-Emulator im Browser: schmale Schnittstelle um mGBA (https://mgba.io).
 * Nach aussen gleiche Funktionen wie beim DS-Kern, damit die Oberflaeche beide gleich behandeln kann.
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include <mgba/core/blip_buf.h>
#include <mgba/core/cheats.h>
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/core/serialize.h>
#include <mgba/gba/core.h>
#include <mgba/internal/gba/cheats.h>
#include <mgba/internal/gba/gba.h>
#include <mgba-util/vfs.h>
#include <stdlib.h>
#include <string.h>

#define EXPORT(N) __attribute__((export_name(#N)))
#define W 240
#define H 160
#define AUDIO_MAX 8192

static struct mCore* core;
static color_t video[W * H], shown[W * H];
static int16_t audio[AUDIO_MAX * 2];
static uint8_t* rom;
static uint8_t* sav;
static size_t savSize;
static struct VFile* savFile;
static struct VFile* state;
static unsigned rate = 48000;
static int saveChanged;
static int64_t clockOffset;

static void quiet(struct mLogger* l, int c, enum mLogLevel v, const char* f, va_list a) { (void) l; (void) c; (void) v; (void) f; (void) a; }
static struct mLogger logger = { .log = quiet };
static void onSave(void* ctx) { (void) ctx; saveChanged = 1; }
static struct mCoreCallbacks callbacks = { .savedataUpdated = onSave };

static void applyRate(void) {
	if (!core) return;
	int i;
	for (i = 0; i < 2; ++i) blip_set_rates(core->getAudioChannel(core, i), core->frequency(core), rate);
}

EXPORT(setSampleRate) void setSampleRate(unsigned r) { rate = r; applyRate(); }
/* Sekunden, die zur Weltzeit dazukommen (WebAssembly kennt keine Zeitzone) */
EXPORT(setClockOffset) void setClockOffset(int s) { clockOffset = s; if (core) core->rtc.value = clockOffset * 1000; }
EXPORT(prepareRomBuffer) void* prepareRomBuffer(size_t size) { free(rom); rom = malloc(size); return rom; }

/* n > 0: Platz fuer einen Spielstand, n == 0: Zeiger auf den zuletzt gelesenen */
EXPORT(savGetPointer) void* savGetPointer(size_t n) {
	if (n) { free(sav); sav = calloc(1, n); savSize = n; }
	return sav;
}
EXPORT(savGetSize) int savGetSize(void) {
	if (!core) return 0;
	void* d = NULL;
	size_t n = core->savedataClone(core, &d);
	if (!n) { free(d); return 0; }
	free(sav); sav = d; savSize = n;
	return n;
}
EXPORT(savUpdateChangeFlag) int savUpdateChangeFlag(void) { int c = saveChanged; saveChanged = 0; return c; }

EXPORT(loadROM) int loadROM(size_t size) {
	mLogSetDefaultLogger(&logger);
	struct VFile* vf = VFileFromMemory(rom, size);
	if (!vf || !GBAIsROM(vf)) return -1;
	core = GBACoreCreate();
	if (!core || !core->init(core)) return -2;
	mCoreInitConfig(core, NULL);
	struct mCoreOptions opts = { .useBios = false, .skipBios = true, .volume = 0x100, .sampleRate = 48000, .audioBuffers = 2048 };
	mCoreConfigLoadDefaults(&core->config, &opts);
	mCoreConfigSetDefaultValue(&core->config, "idleOptimization", "detect");
	mCoreLoadConfig(core);
	core->setVideoBuffer(core, video, W);
	core->setAudioBufferSize(core, 4096);
	if (!core->loadROM(core, vf)) return -3;
	savFile = VFileMemChunk(savSize > 1 ? sav : NULL, savSize > 1 ? savSize : 0);
	core->loadSave(core, savFile);
	core->rtc.override = RTC_WALLCLOCK_OFFSET;
	core->rtc.value = clockOffset * 1000;
	core->addCoreCallbacks(core, &callbacks);
	core->reset(core);
	applyRate();
	saveChanged = 0;
	return 1;
}

static uint32_t mapKeys(uint32_t k) { /* DS: rechts links unten oben select start B A Y X L R */
	static const int8_t to[12] = { 4, 5, 7, 6, 2, 3, 1, 0, -1, -1, 9, 8 };
	uint32_t r = 0;
	int i;
	for (i = 0; i < 12; ++i) if (((k >> i) & 1) && to[i] >= 0) r |= 1u << to[i];
	return r;
}

EXPORT(runFrame) void runFrame(int draw, uint32_t keys, int touched, uint32_t x, uint32_t y) {
	(void) touched; (void) x; (void) y;
	if (!core) return;
	struct GBA* gba = core->board;
	gba->video.frameskipCounter = draw ? 0 : 1;
	core->setKeys(core, mapKeys(keys));
	core->runFrame(core);
	if (draw) {
		int i;
		for (i = 0; i < W * H; ++i) shown[i] = video[i] | 0xFF000000;
	}
}

EXPORT(fillAudioBuffer) int fillAudioBuffer(int max) {
	if (!core) return 0;
	struct blip_t* l = core->getAudioChannel(core, 0);
	struct blip_t* r = core->getAudioChannel(core, 1);
	int n = blip_samples_avail(l);
	if (n > max) n = max;
	if (n > AUDIO_MAX) n = AUDIO_MAX;
	if (n > 0) { blip_read_samples(l, audio, n, true); blip_read_samples(r, audio + 1, n, true); }
	return n;
}

EXPORT(stateSave) int stateSave(void) {
	if (!core) return 0;
	if (state) state->close(state);
	state = VFileMemChunk(NULL, 0);
	if (!mCoreSaveStateNamed(core, state, SAVESTATE_SAVEDATA | SAVESTATE_RTC)) return 0;
	return state->size(state);
}
EXPORT(stateBuffer) void* stateBuffer(size_t n) { /* n > 0: Platz zum Laden */
	if (n) { if (state) state->close(state); state = VFileMemChunk(NULL, n); }
	return state ? state->map(state, state->size(state), MAP_WRITE) : NULL;
}
EXPORT(stateLoad) int stateLoad(void) {
	if (!core || !state) return 0;
	state->seek(state, 0, SEEK_SET);
	return mCoreLoadStateNamed(core, state, SAVESTATE_SAVEDATA | SAVESTATE_RTC);
}

EXPORT(getSymbol) void* getSymbol(int id) {
	size_t n;
	if (id == 4) return shown;
	if (id == 6) return audio;
	if (id == 7 && core) return core->getMemoryBlock(core, REGION_WORKING_RAM, &n);
	if (id == 8 && core) return core->getMemoryBlock(core, REGION_WORKING_IRAM, &n);
	return NULL;
}
EXPORT(redraw) void redraw(void) { int i; for (i = 0; i < W * H; ++i) shown[i] = video[i] | 0xFF000000; }
EXPORT(busWrite) void busWrite(uint32_t a, uint32_t v, int size) { if (!core) return; if (size == 4) core->rawWrite32(core, a, -1, v); else if (size == 2) core->rawWrite16(core, a, -1, v); else core->rawWrite8(core, a, -1, v); }
EXPORT(busRead) uint32_t busRead(uint32_t a) { return core ? core->rawRead32(core, a, -1) : 0; }
/* ---- Cheats: mGBA entschluesselt CodeBreaker, GameShark und Action Replay und wendet sie in jedem Bild an ---- */
static char* cheatBuf;
static struct mCheatSet* patchSet;
EXPORT(cheatText) void* cheatText(size_t n) { free(cheatBuf); cheatBuf = calloc(1, n + 1); return cheatBuf; }
static void dropSet(struct mCheatDevice* d, struct mCheatSet* s) {
	s->enabled = false;
	mCheatRefresh(d, s); /* nimmt Aenderungen am ROM zurueck */
	mCheatRemoveSet(d, s);
	mCheatSetDeinit(s);
}
EXPORT(cheatClear) void cheatClear(void) {
	if (!core) return;
	struct mCheatDevice* d = core->cheatDevice(core);
	size_t n;
	while ((n = mCheatSetsSize(&d->cheats))) dropSet(d, *mCheatSetsGetPointer(&d->cheats, n - 1));
	patchSet = NULL;
}
static void addPatch(struct mCheatSet* s, uint32_t a, uint32_t v, int width) {
	struct mCheatPatch* p = mCheatPatchListAppend(&s->romPatches);
	memset(p, 0, sizeof(*p));
	p->address = a; p->value = v; p->width = width; p->segment = -1;
}
/* "08123456:2000" aendert das ROM, das kann mGBA in dieser Schreibweise nicht von allein */
static bool romLine(struct mCheatSet* s, const char* l) {
	char* e;
	uint32_t a = strtoul(l, &e, 16), v;
	if (e != l + 8 || *e != ':' || a < 0x08000000 || a >= 0x0A000000) return false;
	const char* b = e + 1;
	v = strtoul(b, &e, 16);
	int w = (int) (e - b) / 2;
	if (*e || (w != 1 && w != 2 && w != 4) || (a & (w - 1))) return false;
	addPatch(s, a, v, w);
	return true;
}
/* type 0: Art erkennen, 10 + n: feste GameShark-Version; dry: nur pruefen. Ergebnis: gelesene Zeilen oder -1 */
EXPORT(cheatAdd) int cheatAdd(int type, int dry) {
	if (!core || !cheatBuf) return -1;
	struct mCheatDevice* d = core->cheatDevice(core);
	struct mCheatSet* s = d->createSet(d, NULL);
	struct GBACheatSet* g = (struct GBACheatSet*) s;
	int ok = 0, bad = 0;
	if (type >= 10) GBACheatSetGameSharkVersion(g, type - 10);
	char* l = cheatBuf;
	while (*l) {
		char* e = strchr(l, '\n');
		if (e) *e = 0;
		if (*l) { if (romLine(s, l) || mCheatAddLine(s, l, 0)) ++ok; else ++bad; }
		if (!e) break;
		l = e + 1;
	}
	if (g->incompleteCheat != (size_t) -1 || g->incompletePatch) ++bad;
	for (size_t i = 0; i < mCheatPatchListSize(&s->romPatches); ++i) { /* mGBA laesst diese Felder offen */
		struct mCheatPatch* p = mCheatPatchListGetPointer(&s->romPatches, i);
		p->check = false; p->checkValue = 0; p->segment = -1;
	}
	if (!mCheatListSize(&s->list) && !mCheatPatchListSize(&s->romPatches) && !g->hook) ++bad;
	if (bad || dry) { mCheatSetDeinit(s); return bad ? -1 : ok; }
	mCheatAddSet(d, s);
	return ok;
}
EXPORT(cheatPatch) void cheatPatch(uint32_t a, uint32_t v, int width) {
	if (!core) return;
	struct mCheatDevice* d = core->cheatDevice(core);
	if (!patchSet) { patchSet = d->createSet(d, NULL); mCheatAddSet(d, patchSet); }
	addPatch(patchSet, a, v, width);
}

EXPORT(heapEnd) size_t heapEnd(void) { return __builtin_wasm_memory_size(0) << 16; }

const char* const gitCommit = "";
const char* const gitCommitShort = "";
const char* const gitBranch = "";
const int gitRevision = -1;
const char* const binaryName = "mgba";
const char* const projectName = "mGBA";
const char* const projectVersion = "0.10.2";
