// Real-time viewer for make_loop() in main_p2.cc and try_each_cell() in main_p2_2.cc
// (the solver tells the viewer which one it is running; see Mode in viz_shm.hh).
//
// Build the solver with -DVIZ (cmake -DVIZ=ON), run it, then run this viewer in
// another terminal (order doesn't matter; the viewer waits for / follows restarts).
// try_each_cell() finishes in a fraction of a second, so start it paused:
//   AOC_VIZ_PAUSE=1 ./build/AOC      then N / M / Space here. Each step is one shape
//   trial or one cell verdict. Pause/speed carry over between try_each_cell() passes.
//   When a trial's solve() returns Done, the panel shows MAP SOLVED with the score, and
//   that trial's frame (and the final one) draw the solved grid: the loop through the
//   winning cell in green, the winning cell boxed in gold.
//
//   ./build/viz_viewer [shm-path]      (default /tmp/aoc09_viz.shm, or $AOC_VIZ_SHM)
//
// To watch a run from its first step: AOC_VIZ_PAUSE=1 ./build/AOC
// (the solver waits paused until you press Space or N here).
//
// Keys:
//   V          publishing on/off (off = stats only; grid freezes)
//   Space      pause / resume the solver
//   N / Right  single step (pauses first)      M  step 100
//   [ ]        slower / faster (full speed .. 2 iterations/s)
//   B          show best-so-far state vs current state (make_loop only)
//   D          diagnostic overlays on/off
//   F          follow the head (zoomed in)     0  fit whole grid
//   wheel      zoom at cursor                  drag  pan
//   Q / Esc    quit (solver keeps running at full speed)
//
// Dev hooks: AOC_VIZ_SCREENSHOT=out.bmp saves one rendered frame and exits;
// AOC_VIZ_FOLLOW=1 starts in follow mode.

#include "viz_shm.hh"

#include <SDL.h>
#include <SDL_ttf.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <csignal>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

using namespace viz;

// ---------------------------------------------------------------- shm attach

struct Attach {
	const char *path;
	Shared *sh = nullptr;
	ino_t ino = 0;
	dev_t dev = 0;

	void detach() {
		if (sh)
			munmap(sh, sizeof(Shared));
		sh = nullptr;
	}

	// (Re)attach if the file appeared or was replaced by a new solver run. Returns true if (re)attached.
	bool poll() {
		struct stat st;
		if (stat(path, &st) != 0 || st.st_size < (off_t)sizeof(Shared)) {
			return false;
		}
		if (sh && st.st_ino == ino && st.st_dev == dev)
			return false;
		int fd = open(path, O_RDWR);
		if (fd < 0)
			return false;
		void *p = mmap(nullptr, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
		close(fd);
		if (p == MAP_FAILED)
			return false;
		auto *s = static_cast<Shared *>(p);
		if (reinterpret_cast<std::atomic<uint32_t> *>(&s->magic)->load(std::memory_order_acquire) != Magic ||
			s->version != Version)
		{
			munmap(p, sizeof(Shared));
			return false; // solver still initializing; try again next poll
		}
		detach();
		sh = s;
		ino = st.st_ino;
		dev = st.st_dev;
		return true;
	}
};

// ---------------------------------------------------------------- grid analysis

enum Dir { DN = 0, DE = 1, DS = 2, DW = 3 };
constexpr int DX[4] = {0, 1, 0, -1};
constexpr int DY[4] = {-1, 0, 1, 0};
constexpr int opp(int d) { return (d + 2) & 3; }

// direction mask (bit d) of a single pipe
constexpr uint8_t pipe_dirs(uint8_t p) {
	switch (p) {
		case H: return (1 << DE) | (1 << DW);
		case V: return (1 << DN) | (1 << DS);
		case F: return (1 << DE) | (1 << DS);
		case S: return (1 << DW) | (1 << DS);
		case J: return (1 << DN) | (1 << DW);
		case L: return (1 << DN) | (1 << DE);
	}
	return 0;
}
// union of directions over all possibilities
constexpr uint8_t poss_dirs(uint8_t bits) {
	uint8_t m = 0;
	for (int i = 0; i < 6; i++)
		if (bits & (1 << i))
			m |= pipe_dirs(1 << i);
	return m;
}
constexpr char to_char(uint8_t p) {
	return p == H ? '-' : p == V ? '|' : p == F ? 'F' : p == L ? 'L' : p == S ? '7' : p == J ? 'J' : p == 0 ? '#' : '.';
}
std::string poss_str(uint8_t bits) {
	if (bits == 0)
		return "(none)";
	std::string s;
	for (uint8_t b : {H, V, F, S, J, L})
		if (bits & b)
			s += to_char(b);
	return s;
}
bool single(uint8_t b) { return b && std::has_single_bit(b); }

enum CellClass : uint8_t { Obstacle, Open, Doomed, Impossible, PipeChain, PipeFixed, PipeOrphan };

struct Analysis {
	int w = 0, h = 0;
	std::vector<uint8_t> cls;
	std::vector<uint8_t> broken; // per cell: dir mask of pipe arms that cannot connect
	int chain_len = 0;
	bool chain_closed = false;
	int chain_end[2] = {-1, -1};
	int n_open = 0, n_doomed = 0, n_impossible = 0, n_broken = 0, n_orphan = 0;

	void run(const uint8_t *g, const uint8_t *init, int w_, int h_, int start) {
		w = w_;
		h = h_;
		int n = w * h;
		cls.assign(n, Open);
		broken.assign(n, 0);
		chain_len = 0;
		chain_closed = false;
		chain_end[0] = chain_end[1] = -1;
		n_open = n_doomed = n_impossible = n_broken = n_orphan = 0;

		auto inb = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h; };

		for (int c = 0; c < n; c++) {
			int x = c % w, y = c / w;
			uint8_t b = g[c];
			if (init[c] == 0) {
				cls[c] = Obstacle;
				continue;
			}
			if (b == 0) {
				cls[c] = Impossible;
				n_impossible++;
				continue;
			}
			if (single(b)) {
				cls[c] = (init[c] == b) ? PipeFixed : PipeOrphan; // orphan is downgraded to chain below
				uint8_t dm = pipe_dirs(b);
				for (int d = 0; d < 4; d++) {
					if (!(dm & (1 << d)))
						continue;
					int nx = x + DX[d], ny = y + DY[d];
					bool ok = inb(nx, ny);
					if (ok) {
						uint8_t nb = g[ny * w + nx];
						ok = (poss_dirs(nb) & (1 << opp(d))) && !(single(nb) && !(pipe_dirs(nb) & (1 << opp(d))));
					}
					if (!ok) {
						broken[c] |= 1 << d;
						n_broken++;
					}
				}
				continue;
			}
			// undetermined: count directions that could still connect, and determined neighbours forcing us
			n_open++;
			uint8_t my = poss_dirs(b);
			int viable = 0, forced = 0;
			for (int d = 0; d < 4; d++) {
				int nx = x + DX[d], ny = y + DY[d];
				if (!inb(nx, ny))
					continue;
				uint8_t nb = g[ny * w + nx];
				bool nfaces = poss_dirs(nb) & (1 << opp(d));
				if (single(nb) && nfaces)
					forced++;
				if ((my & (1 << d)) && nfaces)
					viable++;
			}
			if (viable < 2 || forced > 2) {
				cls[c] = Doomed;
				n_doomed++;
			}
		}

		// walk the chain from start in both directions
		if (start >= 0 && start < n && single(g[start])) {
			cls[start] = PipeChain;
			chain_len = 1;
			uint8_t sd = pipe_dirs(g[start]);
			int end_i = 0;
			for (int d0 = 0; d0 < 4 && !chain_closed; d0++) {
				if (!(sd & (1 << d0)))
					continue;
				int cur = start, d = d0;
				while (true) {
					int nx = cur % w + DX[d], ny = cur / w + DY[d];
					if (!inb(nx, ny)) {
						chain_end[end_i] = cur;
						break;
					}
					int nc = ny * w + nx;
					uint8_t nb = g[nc];
					if (!single(nb) || !(pipe_dirs(nb) & (1 << opp(d)))) {
						chain_end[end_i] = cur;
						break;
					}
					if (nc == start) {
						chain_closed = true;
						break;
					}
					if (cls[nc] == PipeChain) { // shouldn't happen; guard against cycles not through start
						chain_end[end_i] = cur;
						break;
					}
					cls[nc] = PipeChain;
					chain_len++;
					uint8_t rest = pipe_dirs(nb) & ~(1 << opp(d));
					d = std::countr_zero(rest);
					cur = nc;
				}
				end_i = 1;
			}
		}
		for (int c = 0; c < n; c++)
			if (cls[c] == PipeOrphan)
				n_orphan++;
	}
};

// ---------------------------------------------------------------- rendering helpers

constexpr int CS = 8; // texture pixels per cell

struct RGB {
	uint8_t r, g, b;
};
constexpr uint32_t pack(RGB c) { return 0xff000000u | (c.r << 16) | (c.g << 8) | c.b; }

constexpr RGB C_BG{14, 16, 22}, C_OBST{58, 58, 70}, C_DOOM_BG{120, 24, 24}, C_IMPOSS{230, 40, 40},
	C_CHAIN{80, 220, 120}, C_FIXED{150, 150, 165}, C_ORPHAN{90, 170, 255}, C_BROKEN{255, 60, 255},
	C_HEAD{255, 220, 0}, C_TRIAL{255, 140, 0}, C_START{255, 255, 255}, C_CHAIN_BG{18, 34, 24};
// scan mode: verdict backgrounds, this trial's solve() footprint, and the cell solve() gave up on
constexpr RGB C_V_SOLVED{24, 70, 36}, C_V_AMBIG{78, 66, 18}, C_V_NONE{86, 22, 30}, C_V_MISMATCH{120, 40, 120},
	C_TRIAL_CHANGED{20, 74, 104}, C_FAIL{255, 50, 50};

struct Texture {
	SDL_Texture *tex = nullptr;
	int w = 0, h = 0;
	std::vector<uint32_t> px;
};

// cell_bg (optional): per-cell background, alpha 0 = none. init (optional): dots of undecided cells
// narrowed since the start are drawn blue.
struct BG {
	RGB c;
	bool on;
};
void draw_grid(Texture &t, const uint8_t *g, const Analysis &a, bool diag, const BG *cell_bg = nullptr,
			   const uint8_t *init = nullptr) {
	int W = a.w, Hh = a.h;
	t.px.assign(size_t(W * CS) * (Hh * CS), pack(C_BG));
	auto fill = [&](int x0, int y0, int x1, int y1, RGB c) {
		uint32_t p = pack(c);
		for (int y = y0; y < y1; y++)
			for (int x = x0; x < x1; x++)
				t.px[size_t(y) * t.w + x] = p;
	};
	for (int c = 0; c < W * Hh; c++) {
		int x0 = (c % W) * CS, y0 = (c / W) * CS;
		uint8_t b = g[c];
		if (cell_bg && cell_bg[c].on && a.cls[c] != Obstacle)
			fill(x0, y0, x0 + CS, y0 + CS, cell_bg[c].c);
		switch (a.cls[c]) {
			case Obstacle: fill(x0 + 1, y0 + 1, x0 + CS - 1, y0 + CS - 1, C_OBST); break;
			case Impossible: fill(x0, y0, x0 + CS, y0 + CS, diag ? C_IMPOSS : C_BG); break;
			case Open:
			case Doomed: {
				if (a.cls[c] == Doomed && diag)
					fill(x0, y0, x0 + CS, y0 + CS, C_DOOM_BG);
				int pc = std::popcount(b);			// 2..6 possibilities
				uint8_t v = uint8_t(150 - pc * 18); // fewer options = brighter dot
				if (init && init[c] != b)
					fill(x0 + 2, y0 + 2, x0 + 6, y0 + 6, {60, 120, 210}); // narrowed since the start
				else
					fill(x0 + 3, y0 + 3, x0 + 5, y0 + 5, {v, v, uint8_t(v + 20)});
				break;
			}
			default: {
				RGB col = a.cls[c] == PipeChain ? C_CHAIN : a.cls[c] == PipeFixed ? C_FIXED : C_ORPHAN;
				if (a.cls[c] == PipeChain)
					fill(x0, y0, x0 + CS, y0 + CS, C_CHAIN_BG);
				fill(x0 + 3, y0 + 3, x0 + 5, y0 + 5, col);
				uint8_t dm = pipe_dirs(b);
				for (int d = 0; d < 4; d++) {
					if (!(dm & (1 << d)))
						continue;
					RGB ac = (diag && (a.broken[c] & (1 << d))) ? C_BROKEN : col;
					switch (d) {
						case DN: fill(x0 + 3, y0, x0 + 5, y0 + 3, ac); break;
						case DS: fill(x0 + 3, y0 + 5, x0 + 5, y0 + CS, ac); break;
						case DW: fill(x0, y0 + 3, x0 + 3, y0 + 5, ac); break;
						case DE: fill(x0 + 5, y0 + 3, x0 + CS, y0 + 5, ac); break;
					}
				}
			}
		}
	}
}

void outline_cell(Texture &t, int W, int c, RGB col) {
	if (c < 0 || c >= W * (t.h / CS))
		return;
	int x0 = (c % W) * CS, y0 = (c / W) * CS;
	uint32_t p = pack(col);
	for (int i = 0; i < CS; i++) {
		t.px[size_t(y0) * t.w + x0 + i] = p;
		t.px[size_t(y0 + CS - 1) * t.w + x0 + i] = p;
		t.px[size_t(y0 + i) * t.w + x0] = p;
		t.px[size_t(y0 + i) * t.w + x0 + CS - 1] = p;
	}
}

struct Text {
	TTF_Font *font = nullptr;
	SDL_Renderer *r = nullptr;
	int line_h = 16;

	void draw(int x, int y, RGB c, const char *fmt, ...) {
		if (!font)
			return;
		char buf[512];
		va_list ap;
		va_start(ap, fmt);
		vsnprintf(buf, sizeof buf, fmt, ap);
		va_end(ap);
		if (!buf[0])
			return;
		SDL_Surface *s = TTF_RenderUTF8_Blended(font, buf, {c.r, c.g, c.b, 255});
		if (!s)
			return;
		SDL_Texture *tx = SDL_CreateTextureFromSurface(r, s);
		SDL_Rect dst{x, y, s->w, s->h};
		SDL_RenderCopy(r, tx, nullptr, &dst);
		SDL_DestroyTexture(tx);
		SDL_FreeSurface(s);
	}
};

std::string commas(uint64_t v) {
	std::string s = std::to_string(v);
	for (int i = int(s.size()) - 3; i > 0; i -= 3)
		s.insert(size_t(i), ",");
	return s;
}

const char *status_name(uint32_t s) {
	switch (s) {
		case Running: return "RUNNING";
		case Paused: return "PAUSED";
		case Goal: return "GOAL FOUND";
		case Exhausted: return "EXHAUSTED (todo empty, no loop)";
		case Aborted: return "ABORTED (too many branches)";
		case Done: return "DONE (scan finished)";
		case MapSolved: return "MAP SOLVED";
	}
	return "?";
}

constexpr uint32_t SpeedDelays[] = {0, 100, 1000, 10000, 100000, 500000}; // us per iteration
constexpr const char *SpeedNames[] = {"full speed", "~10k it/s", "~1k it/s", "~100 it/s", "~10 it/s", "~2 it/s"};
constexpr int NumSpeeds = 6;

struct Sample {
	int32_t depth, best, floor;
};

int main(int argc, char **argv) {
	Attach at;
	at.path = argc > 1 ? argv[1] : (getenv("AOC_VIZ_SHM") ? getenv("AOC_VIZ_SHM") : DefaultPath);

	if (SDL_Init(SDL_INIT_VIDEO) != 0) {
		fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
		return 1;
	}
	TTF_Init();
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
	SDL_Window *win = SDL_CreateWindow("make_loop() viewer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1500, 950,
									   SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
	SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
	if (!win || !ren) {
		fprintf(stderr, "SDL window: %s\n", SDL_GetError());
		return 1;
	}

	float scale = 1;
	{
		int ww, wh, ow, oh;
		SDL_GetWindowSize(win, &ww, &wh);
		SDL_GetRendererOutputSize(ren, &ow, &oh);
		scale = float(ow) / float(ww);
	}

	Text text;
	text.r = ren;
	for (const char *fp : {"/System/Library/Fonts/Menlo.ttc", "/System/Library/Fonts/SFNSMono.ttf",
						   "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"})
	{
		if ((text.font = TTF_OpenFont(fp, int(13 * scale))))
			break;
	}
	if (text.font)
		text.line_h = TTF_FontLineSkip(text.font);
	else
		fprintf(stderr, "viewer: no font found, panel text disabled\n");

	// viewer-side desired control state (re-applied every frame so it survives solver restarts)
	bool publish = true, paused = false, show_best = false, diag = true, follow = getenv("AOC_VIZ_FOLLOW") != nullptr;
	int speed = 0;
	const char *shot_path = getenv("AOC_VIZ_SCREENSHOT");
	int shot_countdown = 25; // frames to wait (frame handshake) before saving

	Texture tex;
	std::vector<uint8_t> grid, init;
	// scan mode
	bool scan = false;
	std::vector<uint8_t> before, verdict, winm;
	std::vector<BG> cell_bg;
	int n_trial_changed = 0, n_diff_init = 0, n_narrowed = 0;
	// scan mode: the solved map (shm `best` once `solved` is set)
	bool sol = false, solved_frame = false;
	std::vector<uint8_t> sol_grid;
	int64_t sol_score = 0;
	int sol_cell = -1, sol_loop = 0;
	bool sol_closed = false;
	uint32_t sol_shape = 0, sol_pass = 0;
	uint64_t sol_step = 0;
	Analysis an, sol_an;
	uint64_t my_req = 0;
	bool have_frame = false;
	uint32_t last_status = 0xffffffff;
	uint64_t last_best_seq = ~0ull;

	// frame metadata copy
	struct {
		uint64_t iter;
		int head, head_from, trial, trial_from, depth;
		uint32_t trace;
		int64_t todo;
		int32_t kind, result, in_mask, fail_cell;
		uint32_t orig, win, left;
	} fm{};

	// view transform (texture px -> screen px)
	float zoom = 0, ox = 0, oy = 0;
	bool need_fit = true, dragging = false;
	int drag_x = 0, drag_y = 0;
	int mouse_x = -1, mouse_y = -1;

	std::deque<Sample> samples;
	uint32_t last_sample_ms = 0, last_rate_ms = 0;
	uint64_t last_rate_iter = 0;
	double rate = 0;

	auto apply_ctl = [&] {
		if (!at.sh)
			return;
		uint32_t c = 0;
		if (publish)
			c |= Publish;
		if (paused)
			c |= Pause;
		if (speed)
			c |= Slow;
		at.sh->delay_us.store(SpeedDelays[speed], std::memory_order_relaxed);
		at.sh->ctl.store(c, std::memory_order_relaxed);
		at.sh->viewer_alive.store(1, std::memory_order_relaxed);
	};
	auto step = [&](int n) {
		if (!at.sh)
			return;
		paused = true;
		apply_ctl();
		at.sh->step_req.store(at.sh->steps_done.load() + n, std::memory_order_relaxed);
	};

	uint32_t last_poll = 0;
	bool running = true;
	while (running) {
		uint32_t now = SDL_GetTicks();
		if (!at.sh || now - last_poll > 500) {
			last_poll = now;
			if (at.poll()) {
				// new solver run
				int n = at.sh->width * at.sh->height;
				init.assign(at.sh->initial, at.sh->initial + n);
				grid.assign(at.sh->frame, at.sh->frame + n);
				tex.w = at.sh->width * CS;
				tex.h = at.sh->height * CS;
				if (tex.tex)
					SDL_DestroyTexture(tex.tex);
				tex.tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, tex.w, tex.h);
				my_req = at.sh->frame_ack.load();
				have_frame = true;
				last_status = 0xffffffff;
				last_best_seq = ~0ull;
				samples.clear();
				last_rate_iter = 0;
				need_fit = true;
				fm = {};
				fm.head = fm.trial = at.sh->start_cell;
				fm.fail_cell = -1;
				scan = at.sh->mode == Scan;
				before = grid;
				verdict.assign(at.sh->verdict, at.sh->verdict + n);
				winm.assign(at.sh->win_mask, at.sh->win_mask + n);
				if (scan)
					show_best = false;
				sol = solved_frame = false;
				SDL_SetWindowTitle(win, scan ? "try_each_cell() viewer" : "make_loop() viewer");
				// a solver started with AOC_VIZ_PAUSE=1 is waiting for us
				paused = at.sh->ctl.load() & Pause;
			}
		}

		// ---- events
		SDL_Event e;
		while (SDL_PollEvent(&e)) {
			switch (e.type) {
				case SDL_QUIT: running = false; break;
				case SDL_KEYDOWN:
					switch (e.key.keysym.sym) {
						case SDLK_q:
						case SDLK_ESCAPE: running = false; break;
						case SDLK_v: publish = !publish; break;
						case SDLK_SPACE: paused = !paused; break;
						case SDLK_n:
						case SDLK_RIGHT: step(1); break;
						case SDLK_m: step(100); break;
						case SDLK_LEFTBRACKET: speed = std::min(speed + 1, NumSpeeds - 1); break;
						case SDLK_RIGHTBRACKET: speed = std::max(speed - 1, 0); break;
						case SDLK_b:
							if (scan)
								break; // no best state in scan mode
							show_best = !show_best;
							last_best_seq = ~0ull;
							have_frame = true;
							break;
						case SDLK_d: diag = !diag; break;
						case SDLK_f: follow = !follow; break;
						case SDLK_0:
							need_fit = true;
							follow = false;
							break;
					}
					break;
				case SDL_MOUSEWHEEL: {
					float f = std::pow(1.15f, e.wheel.preciseY);
					float mx = mouse_x, my = mouse_y;
					ox = mx - (mx - ox) * f;
					oy = my - (my - oy) * f;
					zoom *= f;
					break;
				}
				case SDL_MOUSEBUTTONDOWN:
					dragging = true;
					drag_x = int(e.button.x * scale);
					drag_y = int(e.button.y * scale);
					break;
				case SDL_MOUSEBUTTONUP: dragging = false; break;
				case SDL_MOUSEMOTION:
					mouse_x = int(e.motion.x * scale);
					mouse_y = int(e.motion.y * scale);
					if (dragging) {
						ox += mouse_x - drag_x;
						oy += mouse_y - drag_y;
						drag_x = mouse_x;
						drag_y = mouse_y;
						follow = false;
					}
					break;
				case SDL_WINDOWEVENT:
					if (e.window.event == SDL_WINDOWEVENT_LEAVE)
						mouse_x = mouse_y = -1;
					break;
			}
		}

		apply_ctl();
		Shared *sh = at.sh;

		// ---- fetch data
		uint32_t status = sh ? sh->status.load(std::memory_order_acquire) : Running;
		bool finished = status == Goal || status == Exhausted || status == Aborted || status == Done || status == MapSolved;
		bool solver_alive = sh && (kill(sh->pid, 0) == 0 || errno == EPERM);

		if (sh) {
			int n = sh->width * sh->height;
			if (scan && !sol && sh->solved.load(std::memory_order_acquire)) {
				sol = true;
				sol_grid.assign(sh->best, sh->best + n);
				sol_score = sh->solved_score;
				sol_cell = sh->solved_cell;
				sol_shape = sh->solved_shape;
				sol_pass = sh->solved_pass;
				sol_step = sh->solved_step;
				sol_an.run(sol_grid.data(), init.data(), sh->width, sh->height, sol_cell);
				sol_loop = sol_an.chain_len;
				sol_closed = sol_an.chain_closed;
				have_frame = true;
			}
			if (show_best) {
				uint64_t s1 = sh->best_seq.load(std::memory_order_acquire);
				if (s1 != last_best_seq && !(s1 & 1)) {
					std::vector<uint8_t> tmp(sh->best, sh->best + n);
					auto b_head = sh->b_head, b_trial = sh->b_trial, b_depth = sh->b_depth;
					auto b_iter = sh->b_iter;
					std::atomic_thread_fence(std::memory_order_acquire);
					if (sh->best_seq.load(std::memory_order_relaxed) == s1) {
						grid.swap(tmp);
						fm = {};
						fm.head = b_head;
						fm.trial = b_trial;
						fm.depth = b_depth;
						fm.iter = b_iter;
						fm.head_from = fm.trial_from = -1;
						last_best_seq = s1;
						have_frame = true;
					}
				}
			} else if (publish || finished || status != last_status) {
				uint64_t ack = sh->frame_ack.load(std::memory_order_acquire);
				if (ack == my_req || (finished && status != last_status)) {
					grid.assign(sh->frame, sh->frame + n);
					fm.iter = sh->f_iter;
					fm.head = sh->f_head;
					fm.head_from = sh->f_head_from;
					fm.trial = sh->f_trial;
					fm.trial_from = sh->f_trial_from;
					fm.depth = sh->f_depth;
					fm.trace = sh->f_trace;
					fm.todo = sh->f_todo;
					fm.kind = sh->f_kind;
					fm.result = sh->f_result;
					fm.in_mask = sh->f_in_mask;
					fm.fail_cell = sh->f_fail_cell;
					fm.orig = sh->f_orig;
					fm.win = sh->f_win;
					fm.left = sh->f_left;
					if (scan) {
						if (fm.kind == KindTrial)
							before.assign(sh->f_before, sh->f_before + n);
						else
							before = grid; // no per-trial footprint on verdict / final frames
						verdict.assign(sh->verdict, sh->verdict + n);
						winm.assign(sh->win_mask, sh->win_mask + n);
					}
					have_frame = true;
					if (publish && !finished) {
						my_req = ack + 1;
						sh->frame_req.store(my_req, std::memory_order_release);
					}
				}
			}
			last_status = status;

			// samples / rate
			uint64_t it = sh->iterations.load(std::memory_order_relaxed);
			if (now - last_rate_ms >= 500) {
				if (last_rate_ms && it >= last_rate_iter)
					rate = double(it - last_rate_iter) * 1000.0 / double(now - last_rate_ms);
				last_rate_ms = now;
				last_rate_iter = it;
			}
		}

		int floor_depth = -1;
		std::vector<uint32_t> hist;
		int hist_max_d = 0;
		if (sh) {
			int top = std::min(MaxCells, std::max(sh->best_depth.load(std::memory_order_relaxed) + 2, 1));
			hist.resize(size_t(top) + 1);
			for (int d = 0; d <= top; d++) {
				hist[d] = sh->hist[d].load(std::memory_order_relaxed);
				if (hist[d]) {
					if (floor_depth < 0)
						floor_depth = d;
					hist_max_d = d;
				}
			}
			if (!scan && now - last_sample_ms >= 100 && !finished && solver_alive) {
				last_sample_ms = now;
				samples.push_back({sh->depth.load(std::memory_order_relaxed),
								   sh->best_depth.load(std::memory_order_relaxed), floor_depth});
				if (samples.size() > 6000) // 10 minutes at 10 Hz
					samples.pop_front();
			}
		}

		if (sh && have_frame) {
			solved_frame = scan && sol && grid == sol_grid;
			// on the solved grid, walk the loop from the winning cell (drawn green, length in the panel)
			an.run(grid.data(), init.data(), sh->width, sh->height, solved_frame ? sol_cell : sh->start_cell);
			if (scan) {
				int n = sh->width * sh->height;
				cell_bg.assign(n, BG{{0, 0, 0}, false});
				n_trial_changed = n_diff_init = n_narrowed = 0;
				for (int c = 0; c < n; c++) {
					if (grid[c] != init[c]) {
						n_diff_init++;
						if (!single(grid[c]))
							n_narrowed++;
					}
					bool changed = fm.kind == KindTrial && before[c] != grid[c] && c != fm.trial;
					n_trial_changed += changed;
					if (changed && diag)
						cell_bg[c] = {C_TRIAL_CHANGED, true};
					else if (verdict[c] == Solved || verdict[c] == MapSolvedHere)
						cell_bg[c] = {grid[c] == winm[c] ? C_V_SOLVED : C_V_MISMATCH, true};
					else if (verdict[c] == Ambiguous)
						cell_bg[c] = {C_V_AMBIG, true};
					else if (verdict[c] == NoWinner)
						cell_bg[c] = {C_V_NONE, true};
				}
				draw_grid(tex, grid.data(), an, diag, cell_bg.data(), init.data());
				if (diag)
					outline_cell(tex, sh->width, fm.fail_cell, C_FAIL);
				outline_cell(tex, sh->width, fm.trial, C_TRIAL);
				if (solved_frame)
					outline_cell(tex, sh->width, sol_cell, C_HEAD);
			} else {
				draw_grid(tex, grid.data(), an, diag);
				outline_cell(tex, sh->width, sh->start_cell, C_START);
				outline_cell(tex, sh->width, fm.trial, C_TRIAL);
				outline_cell(tex, sh->width, fm.head, C_HEAD);
			}
			SDL_UpdateTexture(tex.tex, nullptr, tex.px.data(), tex.w * 4);
			have_frame = false;
		}

		// ---- layout
		int ow, oh;
		SDL_GetRendererOutputSize(ren, &ow, &oh);
		int panel_w = int(440 * scale);
		int area_w = std::max(ow - panel_w, 100), area_h = oh;

		if (sh && need_fit) {
			zoom = std::min(float(area_w) / tex.w, float(area_h) / tex.h);
			ox = (area_w - tex.w * zoom) / 2;
			oy = (area_h - tex.h * zoom) / 2;
			need_fit = false;
		}
		if (sh && follow && fm.head >= 0) {
			zoom = std::max(zoom, float(area_h) / (40 * CS));
			float hx = (fm.head % sh->width + 0.5f) * CS, hy = (fm.head / sh->width + 0.5f) * CS;
			ox = area_w / 2 - hx * zoom;
			oy = area_h / 2 - hy * zoom;
		}

		SDL_SetRenderDrawColor(ren, 8, 9, 12, 255);
		SDL_RenderClear(ren);

		// ---- grid
		if (sh && tex.tex) {
			SDL_Rect clip{0, 0, area_w, area_h};
			SDL_RenderSetClipRect(ren, &clip);
			SDL_SetTextureScaleMode(tex.tex, zoom >= 1 ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
			SDL_FRect dst{ox, oy, tex.w * zoom, tex.h * zoom};
			SDL_RenderCopyF(ren, tex.tex, nullptr, &dst);
			if (solved_frame) {
				// green frame around the map, and a banner in the corner
				SDL_SetRenderDrawColor(ren, 80, 255, 120, 255);
				for (int i = 0; i < int(3 * scale); i++) {
					SDL_FRect fr{dst.x - i - 1, dst.y - i - 1, dst.w + 2 * i + 2, dst.h + 2 * i + 2};
					SDL_RenderDrawRectF(ren, &fr);
				}
				int bx = int(10 * scale), by = int(10 * scale);
				SDL_SetRenderDrawColor(ren, 10, 40, 18, 235);
				SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
				SDL_Rect br{bx - int(6 * scale), by - int(4 * scale), int(540 * scale), 2 * text.line_h + int(8 * scale)};
				SDL_RenderFillRect(ren, &br);
				SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
				text.draw(bx, by, {80, 255, 120}, "MAP SOLVED   score %s", commas(uint64_t(sol_score)).c_str());
				bool full = an.chain_closed && an.chain_len == sh->goal;
				text.draw(bx, by + text.line_h, full ? RGB{200, 240, 210} : RGB{255, 180, 80},
						  "loop through r%d c%d: %d of %d cells%s", sol_cell / sh->width, sol_cell % sh->width,
						  an.chain_len, sh->goal, !an.chain_closed ? ", NOT closed" : full ? "" : " (other loops exist)");
			}
			SDL_RenderSetClipRect(ren, nullptr);
			if (!publish && !show_best && !finished)
				text.draw(int(10 * scale), int(10 * scale), {255, 180, 80}, "publishing OFF (V) - grid frozen");
		} else {
			text.draw(int(20 * scale), int(20 * scale), {200, 200, 200}, "waiting for solver (%s)...", at.path);
			text.draw(int(20 * scale), int(20 * scale) + text.line_h, {140, 140, 140},
					  "build with: cmake -B build -DVIZ=ON && cmake --build build && ./build/AOC");
			text.draw(int(20 * scale), int(20 * scale) + 2 * text.line_h, {140, 140, 140},
					  "try_each_cell() is fast: AOC_VIZ_PAUSE=1 ./build/AOC, then N / M / Space here");
		}

		// ---- panel
		int px = area_w + int(14 * scale), py = int(10 * scale), lh = text.line_h;
		SDL_SetRenderDrawColor(ren, 20, 22, 28, 255);
		SDL_Rect pr{area_w, 0, panel_w, oh};
		SDL_RenderFillRect(ren, &pr);
		auto line = [&](RGB c, const char *fmt, auto... args) {
			text.draw(px, py, c, fmt, args...);
			py += lh;
		};
		RGB WH{220, 220, 225}, GR{140, 140, 150}, YE{255, 220, 0};

		if (sh) {
			RGB sc = status == Goal || status == MapSolved ? RGB{80, 255, 120} : status == Done ? RGB{120, 200, 255} : finished ? RGB{255, 80, 80} : paused ? YE : WH;
			const char *st = status_name(status);
			if (!solver_alive && !finished)
				st = "SOLVER NOT RUNNING (exited / killed)";
			line(sc, "%s   pid %d", st, sh->pid);
			line(GR, "%dx%d grid, goal %d cells", sh->width, sh->height, sh->goal);
			if (scan) {
				int W = sh->width;
				auto xy = [&](int c, char *buf) {
					if (c < 0)
						snprintf(buf, 32, "-");
					else
						snprintf(buf, 32, "r%d c%d", c / W, c % W);
					return buf;
				};
				char b1[32], b2[32];
				uint64_t it = sh->iterations.load();
				uint64_t probed = sh->cells_probed.load(), solved = sh->cells_solved.load(),
						 ambig = sh->cells_ambiguous.load(), none = sh->cells_nowinner.load();
				int total = std::max(sh->undecided_start, 1);
				line(GR, "try_each_cell() pass %u: %d undecided cells at start", sh->pass.load(), sh->undecided_start);
				if (sol) {
					py += lh / 2;
					line({80, 255, 120}, "MAP SOLVED   score %s", commas(uint64_t(sol_score)).c_str());
					line({200, 240, 210}, "  pass %u step %s: '%c' at %s", sol_pass, commas(sol_step).c_str(),
						 to_char(uint8_t(sol_shape)), xy(sol_cell, b1));
					bool full = sol_closed && sol_loop == sh->goal;
					line(full ? RGB{200, 240, 210} : RGB{255, 180, 80}, "  loop %d cells%s, goal %d%s", sol_loop,
						 sol_closed ? " (closed)" : " (NOT closed)", sh->goal, full ? "  = one loop" : "");
					if (!solved_frame)
						line(GR, "  (solved grid shows on step %s and at the end)", commas(sol_step).c_str());
				}
				py += lh / 2;
				line(WH, "steps        %s  (%s/s)", commas(it).c_str(), commas(uint64_t(rate)).c_str());
				line(WH, "probing      %s  (cell %d of %d)", xy(sh->probe_cell.load(), b1), sh->probe_index.load(),
					 sh->undecided_start);
				line({80, 220, 120}, "solved       %s", commas(solved).c_str());
				if (auto mm = sh->cells_mismatch.load())
					line({230, 110, 230}, "  of which %s left holding a non-winning shape",
						 commas(mm).c_str());
				line({230, 200, 80}, "ambiguous    %s", commas(ambig).c_str());
				line({240, 90, 90}, "no winner    %s", commas(none).c_str());
				line(WH, "trials %s:  ok %s  dead end %s  small loop %s", commas(sh->trials.load()).c_str(),
					 commas(sh->trial_ok.load()).c_str(), commas(sh->trial_dead.load()).c_str(),
					 commas(sh->trial_loop.load()).c_str());
				if (auto o = sh->trial_outside.load())
					line({255, 180, 80}, "  %s shapes tried that weren't in the cell's mask", commas(o).c_str());
				py += lh / 2;

				// progress bar: probed cells by verdict, then unprobed
				{
					int bx = px, bw = panel_w - int(28 * scale), bh = int(12 * scale);
					SDL_SetRenderDrawColor(ren, 10, 11, 15, 255);
					SDL_Rect r0{bx, py, bw, bh};
					SDL_RenderFillRect(ren, &r0);
					int x = bx;
					auto seg = [&](uint64_t v, RGB c) {
						int w_ = int(int64_t(v) * bw / total);
						SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
						SDL_Rect r{x, py, w_, bh};
						SDL_RenderFillRect(ren, &r);
						x += w_;
					};
					seg(solved, {80, 220, 120});
					seg(ambig, {230, 200, 80});
					seg(none, {240, 90, 90});
					py += bh + lh / 4;
					line(GR, "probed %s of %d undecided cells", commas(probed).c_str(), sh->undecided_start);
				}
				py += lh / 2;

				line(publish ? WH : RGB{255, 180, 80}, "publish %s (V)   speed %s ([ ])", publish ? "ON" : "OFF",
					 SpeedNames[speed]);
				line(WH, "overlays %s (D)", diag ? "on" : "off");
				py += lh / 2;

				line(GR, "--- frame (step %s) ---", commas(fm.iter).c_str());
				if (fm.kind == KindTrial) {
					static const char *rn[] = {"?", "OK", "DEAD END", "SMALL LOOP", "SOLVED THE MAP"};
					RGB rc = fm.result == TrialSolved ? RGB{80, 255, 120} : fm.result == TrialOk ? RGB{80, 220, 120} : RGB{240, 90, 90};
					line(C_TRIAL, "trial  %s  mask %s  try '%c'%s", xy(fm.trial, b1), poss_str(uint8_t(fm.orig)).c_str(),
						 to_char(uint8_t(fm.trace)), fm.in_mask ? "" : "  (NOT in mask)");
					line(rc, "  -> %s", rn[std::clamp(fm.result, 0, 4)]);
					if (fm.result == TrialDeadEnd)
						line(C_FAIL, "  first cell with no options: %s", fm.fail_cell >= 0 ? xy(fm.fail_cell, b2) : "(not sampled)");
					line({90, 190, 240}, "  solve() changed %d other cells", n_trial_changed);
					line(WH, "  winners so far: %s", fm.win ? poss_str(uint8_t(fm.win)).c_str() : "none");
				} else if (fm.kind == KindVerdict && fm.trial >= 0 && verdict[fm.trial] == MapSolvedHere) {
					line(C_TRIAL, "verdict %s  mask %s", xy(fm.trial, b1), poss_str(uint8_t(fm.orig)).c_str());
					line({80, 255, 120}, "  '%c' solved the map", to_char(uint8_t(fm.win)));
					line(GR, "  scan stops here");
				} else if (fm.kind == KindVerdict) {
					int nw = std::popcount(fm.win);
					RGB vc = nw == 1 ? RGB{80, 220, 120} : nw > 1 ? RGB{230, 200, 80} : RGB{240, 90, 90};
					line(C_TRIAL, "verdict %s  mask %s", xy(fm.trial, b1), poss_str(uint8_t(fm.orig)).c_str());
					line(vc, "  winners %s -> %s", fm.win ? poss_str(uint8_t(fm.win)).c_str() : "none",
						 nw == 1 ? "SOLVED" : nw > 1 ? "AMBIGUOUS" : "NO WINNER");
					bool mism = nw == 1 && fm.left != fm.win;
					line(mism ? RGB{230, 110, 230} : WH, "  left in cell: %s%s", poss_str(uint8_t(fm.left)).c_str(),
						 mism ? "  (not the winner!)" : "");
				} else {
					line(GR, finished ? "final grid" : "waiting for first step");
					py += 2 * lh;
				}
				line(WH, "differs from start: %d cells (%d narrowed, %d set)", n_diff_init, n_narrowed,
					 n_diff_init - n_narrowed);
				line(WH, "undetermined %d", an.n_open);
				line(an.n_doomed ? RGB{255, 90, 90} : GR, "doomed cells %d   impossible %d", an.n_doomed, an.n_impossible);
				line(an.n_broken ? C_BROKEN : GR, "broken pipe ends %d", an.n_broken);
				py += lh / 2;

				// hover
				if (mouse_x >= 0 && mouse_x < area_w && zoom > 0) {
					int cx = int(std::floor((mouse_x - ox) / zoom / CS)), cy = int(std::floor((mouse_y - oy) / zoom / CS));
					if (cx >= 0 && cy >= 0 && cx < sh->width && cy < sh->height) {
						int c = cy * W + cx;
						static const char *vn[] = {"not probed", "probing", "solved", "ambiguous", "no winner", "solved the map"};
						line(WH, "cursor r%d c%d  cell %d  [%s]", cy, cx, c, init[c] == 0 ? "obstacle" : vn[std::min<int>(verdict[c], 5)]);
						line(WH, "  now: %s   start: %s", poss_str(grid[c]).c_str(), poss_str(init[c]).c_str());
						if (verdict[c] >= Solved)
							line(WH, "  winners: %s", winm[c] ? poss_str(winm[c]).c_str() : "none");
						else
							py += lh;
					} else
						py += 3 * lh;
				} else
					py += 3 * lh;
				py += lh / 2;

				line(GR, "Space pause  N/Right step  M step 100");
				line(GR, "V publish  [ ] speed  D overlays");
				line(GR, "F follow  0 fit  wheel zoom  drag pan");
				py += lh / 2;
				line(GR, "legend:");
				line({80, 200, 110}, "  green bg    solved (one shape won)");
				line({230, 110, 230}, "  purple bg   solved, but cell holds another shape");
				line({230, 200, 80}, "  amber bg    ambiguous (several won)");
				line({240, 90, 90}, "  red bg      no shape won");
				line({90, 190, 240}, "  cyan bg     changed by this trial's solve()");
				line(C_FAIL, "  red box     first cell left with no options");
				line(C_TRIAL, "  orange box  cell being probed");
				line(C_HEAD, "  gold box    shape that solved the map");
				line(C_CHAIN, "  green pipe  solved loop (on the solved grid)");
				line(C_FIXED, "  grey        pipe as it was at the start");
				line(C_ORPHAN, "  blue        set/narrowed since the start");
				line(C_BROKEN, "  magenta     pipe end that can't connect");
			} else {
				py += lh / 2;
				uint64_t it = sh->iterations.load();
				line(WH, "iterations   %s  (%s/s)", commas(it).c_str(), commas(uint64_t(rate)).c_str());
				line(WH, "todo         %s  (max %s)", commas(sh->todo_size.load()).c_str(),
					 commas(sh->todo_max.load()).c_str());
				line(WH, "depth        %d", sh->depth.load());
				line({80, 220, 120}, "best depth   %d  (%.1f%% of goal, iter %s)", sh->best_depth.load(),
					 100.0 * sh->best_depth.load() / std::max(sh->goal, 1), commas(sh->best_iter.load()).c_str());
				line({255, 150, 60}, "floor        %d  (shallowest todo entry)", floor_depth);
				line(WH, "pushes %s  dead-ends %s", commas(sh->pushes.load()).c_str(),
					 commas(sh->dead_ends.load()).c_str());
				line(WH, "closed loops short of goal  %s", commas(sh->closed_loops.load()).c_str());
				line(WH, "pruned (is_dead_end)  %s", commas(sh->pruned.load()).c_str());
				py += lh / 2;
				line(publish ? WH : RGB{255, 180, 80}, "publish %s (V)   speed %s ([ ])", publish ? "ON" : "OFF",
					 SpeedNames[speed]);
				line(WH, "showing %s (B)   overlays %s (D)", show_best ? "BEST" : "CURRENT", diag ? "on" : "off");
				py += lh / 2;

				int W = sh->width;
				auto xy = [&](int c, char *buf) {
					if (c < 0)
						snprintf(buf, 32, "-");
					else
						snprintf(buf, 32, "r%d c%d", c / W, c % W);
					return buf;
				};
				char b1[32], b2[32];
				line(GR, "--- %s state (iter %s) ---", show_best ? "best" : "frame", commas(fm.iter).c_str());
				line(YE, "head   %-12s from %s", xy(fm.head, b1), xy(fm.head_from, b2));
				if (!show_best)
					line({255, 140, 0}, "trial  %-12s from %s  tried '%c'", xy(fm.trial, b1), xy(fm.trial_from, b2),
						 to_char(uint8_t(fm.trace)));
				line(WH, "solver depth %d   todo %s", fm.depth, commas(fm.todo).c_str());
				line(an.chain_len + 1 < fm.depth ? RGB{255, 80, 80} : RGB{80, 220, 120},
					 "chain from start: %d cells%s", an.chain_len, an.chain_closed ? " (CLOSED LOOP)" : "");
				line(GR, "chain ends: %s / %s", xy(an.chain_end[0], b1), xy(an.chain_end[1], b2));
				line(WH, "undetermined %d", an.n_open);
				line(an.n_doomed ? RGB{255, 90, 90} : GR, "doomed cells %d   impossible %d", an.n_doomed,
					 an.n_impossible);
				line(an.n_broken ? C_BROKEN : GR, "broken pipe ends %d", an.n_broken);
				line(an.n_orphan ? C_ORPHAN : GR, "placed pipes not on chain %d", an.n_orphan);
				py += lh / 2;

				// hover
				if (mouse_x >= 0 && mouse_x < area_w && zoom > 0) {
					int cx = int(std::floor((mouse_x - ox) / zoom / CS)), cy = int(std::floor((mouse_y - oy) / zoom / CS));
					if (cx >= 0 && cy >= 0 && cx < sh->width && cy < sh->height) {
						int c = cy * W + cx;
						static const char *cn[] = {"obstacle", "open", "DOOMED", "IMPOSSIBLE", "chain", "fixed (part 1)",
												   "placed, off chain"};
						line(WH, "cursor r%d c%d  cell %d  [%s]", cy, cx, c, cn[an.cls[c]]);
						line(WH, "  now: %s   init: %s", poss_str(grid[c]).c_str(), poss_str(init[c]).c_str());
					} else
						py += 2 * lh;
				} else
					py += 2 * lh;
				py += lh / 2;

				// ---- depth chart
				int ns_ = int(samples.size()), ymax_ = 1;
				for (auto &s : samples)
					ymax_ = std::max(ymax_, s.best);
				line(GR, "depth over time (last %ds), y max %d", ns_ / 10, int(ymax_ * 1.05) + 1);
				int cx0 = px, cw = panel_w - int(28 * scale), ch = int(150 * scale), cy0 = py;
				SDL_SetRenderDrawColor(ren, 10, 11, 15, 255);
				SDL_Rect cr{cx0, cy0, cw, ch};
				SDL_RenderFillRect(ren, &cr);
				int ymax = 1;
				for (auto &s : samples)
					ymax = std::max(ymax, s.best);
				ymax = int(ymax * 1.05) + 1;
				auto Y = [&](int v) { return cy0 + ch - 1 - int(int64_t(v) * (ch - 1) / ymax); };
				int ns = int(samples.size());
				if (ns > 1) {
					for (int col = 0; col < cw; col++) {
						int i0 = int(int64_t(col) * ns / cw), i1 = std::max(i0 + 1, int(int64_t(col + 1) * ns / cw));
						if (ns < cw) { // fewer samples than pixels: one sample per pixel from the left
							i0 = col;
							i1 = col + 1;
							if (i0 >= ns)
								break;
						}
						int dmin = INT32_MAX, dmax = -1, fl = INT32_MAX, be = 0;
						for (int i = i0; i < i1 && i < ns; i++) {
							dmin = std::min(dmin, samples[i].depth);
							dmax = std::max(dmax, samples[i].depth);
							if (samples[i].floor >= 0)
								fl = std::min(fl, samples[i].floor);
							be = std::max(be, samples[i].best);
						}
						SDL_SetRenderDrawColor(ren, 200, 200, 210, 255);
						SDL_RenderDrawLine(ren, cx0 + col, Y(dmin), cx0 + col, Y(dmax));
						SDL_SetRenderDrawColor(ren, 80, 220, 120, 255);
						SDL_RenderDrawPoint(ren, cx0 + col, Y(be));
						if (fl != INT32_MAX) {
							SDL_SetRenderDrawColor(ren, 255, 150, 60, 255);
							SDL_RenderDrawPoint(ren, cx0 + col, Y(fl));
						}
					}
				}
				py = cy0 + ch + lh / 2;
				text.draw(px, py, GR, "white depth   green best   orange floor");
				py += lh + lh / 2;

				// ---- todo histogram by depth
				line(GR, "todo entries by depth (0..%d)", hist_max_d);
				int hh = int(110 * scale), hy0 = py;
				SDL_SetRenderDrawColor(ren, 10, 11, 15, 255);
				SDL_Rect hr{cx0, hy0, cw, hh};
				SDL_RenderFillRect(ren, &hr);
				if (!hist.empty()) {
					int dmax = std::max(hist_max_d, 1);
					std::vector<uint32_t> cols(size_t(cw), 0);
					uint32_t cmax = 1;
					for (int d = 0; d <= dmax && d < int(hist.size()); d++) {
						auto &cc = cols[size_t(int64_t(d) * (cw - 1) / dmax)];
						cc += hist[d];
						cmax = std::max(cmax, cc);
					}
					SDL_SetRenderDrawColor(ren, 90, 140, 255, 255);
					for (int col = 0; col < cw; col++)
						if (cols[col])
							SDL_RenderDrawLine(ren, cx0 + col, hy0 + hh - 1,
											   cx0 + col, hy0 + hh - 1 - int(int64_t(cols[col]) * (hh - lh - 2) / cmax));
				}
				py = hy0 + hh + lh / 2;

				line(GR, "Space pause  N/Right step  M step 100");
				line(GR, "V publish  [ ] speed  B best  D overlays");
				line(GR, "F follow head  0 fit  wheel zoom  drag pan");
				py += lh / 2;
				line(GR, "legend:");
				line(C_CHAIN, "  green  chain connected to start");
				line(C_FIXED, "  grey   fixed pipe from part 1");
				line(C_ORPHAN, "  blue   placed by search, not on chain");
				line(C_BROKEN, "  magenta  pipe end that can't connect");
				line({230, 70, 70}, "  red    doomed / impossible open cell");
				line(YE, "  yellow box head   orange box trial");
			}
		}

		if (shot_path && at.sh && tex.tex && --shot_countdown <= 0) {
			SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, ow, oh, 32, SDL_PIXELFORMAT_ARGB8888);
			if (surf && SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, surf->pixels, surf->pitch) == 0)
				SDL_SaveBMP(surf, shot_path);
			SDL_FreeSurface(surf);
			running = false;
		}
		SDL_RenderPresent(ren);
		if (!(SDL_GetWindowFlags(win) & SDL_WINDOW_SHOWN))
			SDL_Delay(30);
		SDL_Delay(publish ? 15 : 50);
	}

	if (at.sh) {
		// leave the solver running free
		at.sh->ctl.store(0);
		at.sh->viewer_alive.store(0);
	}
	if (text.font)
		TTF_CloseFont(text.font);
	SDL_Quit();
	return 0;
}
