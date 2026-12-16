#pragma once
// Shared-memory layout between the solver and the viewer (viz_viewer).
// Two solver modes share it: make_loop() in main_p2.cc (Mode::MakeLoop) and
// try_each_cell() in main_p2_2.cc (Mode::Scan). The solver creates the file and mmaps it; the viewer
// mmaps the same file. Both are single-writer per field, so relaxed atomics are
// enough everywhere except the frame handshake (acquire/release).

#include <atomic>
#include <cstdint>

namespace viz
{

constexpr const char *DefaultPath = "/tmp/aoc09_viz.shm";
constexpr uint32_t Magic = 0xA0C0'0902;
constexpr uint32_t Version = 4;
constexpr int MaxCells = 256 * 256;

// Pipe bits, same as main_p2.cc
enum : uint8_t { H = 1 << 5, V = 1 << 4, F = 1 << 3, S = 1 << 2, J = 1 << 1, L = 1 << 0, All = 0x3f };

// MapSolved: scan mode, a trial's solve() returned Done (every cell decided)
enum Status : uint32_t { Running = 0, Paused = 1, Goal = 2, Exhausted = 3, Aborted = 4, Done = 5, MapSolved = 6 };

enum Mode : uint32_t { MakeLoop = 0, Scan = 1 };

// Scan mode (try_each_cell): what one trial of one shape in one cell did
enum TrialResult : int32_t { TrialNone = 0, TrialOk = 1, TrialDeadEnd = 2, TrialSmallLoop = 3, TrialSolved = 4 };
// Scan mode: per-cell verdict after all its trials
// (Solved = exactly one shape survived for this cell; MapSolvedHere = a shape tried here solved the whole map)
enum Verdict : uint8_t { Unprobed = 0, Probing = 1, Solved = 2, Ambiguous = 3, NoWinner = 4, MapSolvedHere = 5 };
// Scan mode: which kind of step a frame is
enum FrameKind : int32_t { KindIter = 0, KindTrial = 1, KindVerdict = 2 };

// ctl bits (viewer -> solver). Non-zero ctl sends the solver into the slow path.
enum Ctl : uint32_t { Publish = 1 << 0, Pause = 1 << 1, Slow = 1 << 2 };

struct alignas(64) Shared {
	// --- written once by solver at init ---
	uint32_t magic;
	uint32_t version;
	int32_t width;
	int32_t height;
	int32_t goal;
	int32_t start_cell;
	int32_t start_from;
	int32_t pid;

	// --- viewer -> solver ---
	std::atomic<uint32_t> ctl;		  // Ctl bits
	std::atomic<uint32_t> delay_us;	  // per-iteration delay when Slow is set
	std::atomic<uint64_t> step_req;	  // viewer bumps this to request one step while paused
	std::atomic<uint64_t> frame_req;  // viewer bumps this to request a snapshot
	std::atomic<uint32_t> viewer_alive;

	// --- solver -> viewer: live stats, updated every iteration ---
	std::atomic<uint32_t> status;
	std::atomic<uint64_t> steps_done;
	std::atomic<uint64_t> iterations;
	std::atomic<uint64_t> pushes;
	std::atomic<uint64_t> dead_ends;   // follow() stopped at a cell, but nothing was pushed
	std::atomic<uint64_t> closed_loops; // follow() came back around but cells_covered < goal
	std::atomic<uint64_t> pruned;		// rejected by is_dead_end()
	std::atomic<int64_t> todo_size;
	std::atomic<int64_t> todo_max;
	std::atomic<int32_t> depth;		 // cells_covered of the state just followed
	std::atomic<int32_t> best_depth; // max depth ever seen
	std::atomic<uint64_t> best_iter; // iteration at which best_depth was reached

	// --- solver -> viewer: snapshot of the current state (valid when frame_ack == frame_req) ---
	std::atomic<uint64_t> frame_ack;
	uint64_t f_iter;
	int32_t f_head;		 // state.cell after follow() (the next decision cell)
	int32_t f_head_from; // state.last_cell after follow()
	int32_t f_trial;	 // cell that trace_to_try was placed into this iteration
	int32_t f_trial_from;
	int32_t f_depth;
	uint32_t f_trace; // trace_to_try
	int64_t f_todo;

	// --- best state seen so far (seqlock: odd = being written) ---
	std::atomic<uint64_t> best_seq;
	int32_t b_head;
	int32_t b_trial;
	int32_t b_depth;
	uint64_t b_iter;

	// --- grids (width*height, row-major, same bits as Poss) ---
	uint8_t initial[MaxCells]; // poss as passed into make_loop() (after part 1 solve)
	uint8_t frame[MaxCells];
	uint8_t best[MaxCells];

	// number of entries on the todo stack, by cells_covered
	std::atomic<uint32_t> hist[MaxCells + 1];

	// ================= scan mode (try_each_cell). Unused in make_loop mode. =================
	uint32_t mode;			  // Mode, written once at init
	int32_t undecided_start; // undecided cells when the scan began

	// live counters
	std::atomic<uint64_t> trials;		  // shapes tried
	std::atomic<uint64_t> trial_ok;		  // solve() not DeadEnd and no small loops
	std::atomic<uint64_t> trial_dead;	  // solve() == DeadEnd
	std::atomic<uint64_t> trial_loop;	  // has_small_loops()
	std::atomic<uint64_t> trial_outside; // shape was not in the cell's mask when the cell was probed
	std::atomic<uint64_t> cells_probed;
	std::atomic<uint64_t> cells_solved;	   // exactly one shape won
	std::atomic<uint64_t> cells_ambiguous; // more than one shape won
	std::atomic<uint64_t> cells_nowinner;  // no shape won
	std::atomic<uint64_t> cells_mismatch;  // solved, but the value left in the cell isn't the winner
	std::atomic<int32_t> probe_cell;
	std::atomic<int32_t> probe_index; // 1-based index of probe_cell among the undecided cells

	// frame extras (valid with the frame, like f_*)
	int32_t f_kind;		 // FrameKind
	int32_t f_result;	 // TrialResult (KindTrial)
	int32_t f_in_mask;	 // tried shape was in the probe cell's original mask (KindTrial)
	int32_t f_fail_cell; // first cell with no possibilities after a DeadEnd, else -1 (KindTrial)
	uint32_t f_orig;	 // probe cell's mask before its trials
	uint32_t f_win;		 // shapes that won so far / in total (KindVerdict)
	uint32_t f_left;	 // value left in the probe cell after the verdict (KindVerdict)
	uint8_t f_before[MaxCells]; // grid just before this trial's solve() (KindTrial)

	// per-cell results
	uint8_t verdict[MaxCells];	// Verdict
	uint8_t win_mask[MaxCells]; // shapes that won, for probed cells

	// which try_each_cell() call this is (1-based). Each call re-creates the file.
	std::atomic<uint32_t> pass;

	// the map was solved: a trial's solve() returned Done. Carried over to later passes in the same run.
	// The solver writes the fields below and `best` (the solved grid) before storing solved = 1 (release).
	std::atomic<uint32_t> solved;
	int64_t solved_score;	// score_map() of the solved grid
	int32_t solved_cell;	// cell whose trial solved it
	uint32_t solved_shape;	// shape tried there
	uint32_t solved_pass;	// pass it happened in
	uint64_t solved_step;	// step (frame number) of that trial
};

} // namespace viz
