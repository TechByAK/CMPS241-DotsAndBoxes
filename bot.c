#include "bot.h"
#include <limits.h>
#include <pthread.h>
#include <stdint.h>

enum {
    HORIZONTAL_EDGES = (ROWS + 1) * COLS,
    EDGE_COUNT = HORIZONTAL_EDGES + ROWS * (COLS + 1),
    BOX_COUNT = ROWS * COLS,
    MAX_WORKERS = 3,
    SCORE_UNIT = 32,
    INFINITY_SCORE = INT_MAX / 2
};

_Static_assert(EDGE_COUNT < 64, "The bot uses one bit per edge.");

typedef struct {
    Move moves[EDGE_COUNT];
    uint64_t boxes[BOX_COUNT];
    int neighbors[EDGE_COUNT][2];
    int counts[EDGE_COUNT];
} SearchBoard;

typedef struct {
    int edge;
    int captured;
    int exposed;
} Candidate;

typedef struct {
    const SearchBoard *board;
    uint64_t drawn;
    int depth;
    Candidate candidates[EDGE_COUNT];
    int count;
    int next;
    int scores[EDGE_COUNT];
    pthread_mutex_t lock;
} SearchWork;

static uint64_t edge_bit(int edge)
{
    return UINT64_C(1) << edge;
}

static void add_side(SearchBoard *search, int box, int edge)
{
    search->boxes[box] |= edge_bit(edge);
    search->neighbors[edge][search->counts[edge]++] = box;
}

static uint64_t search_board_init(SearchBoard *search, const Board *board)
{
    uint64_t drawn = 0;
    int edge = 0;
    for (int row = 0; row <= ROWS; row++) {
        for (int col = 0; col < COLS; col++, edge++) {
            search->moves[edge] = (Move){'h', row + 1, col + 1};
            if (board->horizontal[row][col])
                drawn |= edge_bit(edge);
        }
    }
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col <= COLS; col++, edge++) {
            search->moves[edge] = (Move){'v', row + 1, col + 1};
            if (board->vertical[row][col])
                drawn |= edge_bit(edge);
        }
    }
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < COLS; col++) {
            int box = row * COLS + col;
            int top = row * COLS + col;
            int left = HORIZONTAL_EDGES + row * (COLS + 1) + col;
            add_side(search, box, top);
            add_side(search, box, top + COLS);
            add_side(search, box, left);
            add_side(search, box, left + 1);
        }
    }
    return drawn;
}

static int list_candidates(const SearchBoard *board, uint64_t drawn,
                           Candidate candidates[EDGE_COUNT])
{
    int count = 0;
    for (int edge = 0; edge < EDGE_COUNT; edge++) {
        uint64_t bit = edge_bit(edge);
        if (drawn & bit)
            continue;
        Candidate move = { .edge = edge };
        uint64_t after = drawn | bit;
        for (int i = 0; i < board->counts[edge]; i++) {
            int box = board->neighbors[edge][i];
            uint64_t missing = board->boxes[box] & ~after;
            if (missing == 0)
                move.captured++;
            else if ((missing & (missing - 1)) == 0)
                move.exposed++;
        }
        candidates[count++] = move;
    }
    return count;
}

static int evaluate(const SearchBoard *board, uint64_t drawn)
{
    int available = 0;
    // At the depth limit, estimate how many boxes the current player can
    // take in sequence before being forced to hand the turn over.
    for (int box = 0; box < BOX_COUNT; box++) {
        uint64_t missing = board->boxes[box] & ~drawn;
        if (!missing || (missing & (missing - 1)) != 0)
            continue;
        drawn |= missing;
        available++;
        // The same edge can close a second box immediately.
        for (int other = 0; other < BOX_COUNT; other++) {
            if (other != box && (board->boxes[other] & ~(drawn ^ missing)) == missing)
                available++;
        }
        box = -1;
    }
    return available * (SCORE_UNIT - 1);
}

static int move_priority(Candidate move)
{
    if (move.captured)
        return 3;
    return 2 - move.exposed;
}

static int search(const SearchBoard *board, uint64_t drawn, int remaining,
                  int depth, int alpha, int beta);

static int move_value(const SearchBoard *board, uint64_t drawn, int remaining,
                      int depth, int alpha, int beta, Candidate move)
{
    uint64_t after = drawn | edge_bit(move.edge);
    if (move.captured) {
        int gain = move.captured * SCORE_UNIT;
        return gain + search(board, after, remaining - 1, depth - 1,
                             alpha - gain, beta - gain);
    }
    return -search(board, after, remaining - 1, depth - 1, -beta, -alpha);
}

static int search(const SearchBoard *board, uint64_t drawn, int remaining,
                  int depth, int alpha, int beta)
{
    if (remaining == 0)
        return 0;
    if (depth == 0)
        return evaluate(board, drawn);

    Candidate candidates[EDGE_COUNT];
    int count = list_candidates(board, drawn, candidates);
    int best = -INFINITY_SCORE;
    // Search captures first, then moves that give away fewer boxes.
    for (int priority = 3; priority >= 0; priority--) {
        for (int i = 0; i < count; i++) {
            Candidate move = candidates[i];
            if (move_priority(move) != priority)
                continue;
            int value = move_value(board, drawn, remaining, depth, alpha, beta, move);
            if (value > best)
                best = value;
            if (best > alpha)
                alpha = best;
            if (alpha >= beta)
                return best;
        }
    }
    return best;
}

static void *search_worker(void *argument)
{
    SearchWork *work = argument;
    for (;;) {
        pthread_mutex_lock(&work->lock);
        int task = work->next++;
        pthread_mutex_unlock(&work->lock);
        if (task >= work->count)
            return NULL;

        work->scores[task] = move_value(work->board, work->drawn, work->count,
                                        work->depth, -INFINITY_SCORE, INFINITY_SCORE,
                                        work->candidates[task]);
    }
}

static void score_candidates(SearchWork *work)
{
    if (pthread_mutex_init(&work->lock, NULL) != 0) {
        for (int task = 0; task < work->count; task++) {
            work->scores[task] = move_value(work->board, work->drawn, work->count,
                                            work->depth, -INFINITY_SCORE, INFINITY_SCORE,
                                            work->candidates[task]);
        }
        return;
    }

    pthread_t threads[MAX_WORKERS - 1];
    int running = 0;
    while (running < MAX_WORKERS - 1 && running + 1 < work->count) {
        if (pthread_create(&threads[running], NULL, search_worker, work) != 0)
            break;
        running++;
    }
    search_worker(work);
    for (int i = 0; i < running; i++)
        pthread_join(threads[i], NULL);
    pthread_mutex_destroy(&work->lock);
}

bool bot_choose(const Board *board, Move *move)
{
    SearchBoard search_board = {0};
    uint64_t drawn = search_board_init(&search_board, board);
    SearchWork work = { .board = &search_board, .drawn = drawn };
    work.count = list_candidates(&search_board, drawn, work.candidates);
    if (work.count == 0)
        return false;

    work.depth = 3;
    if (work.count <= 24)
        work.depth = 5;
    if (work.count <= 8)
        work.depth = work.count;
    score_candidates(&work);

    int best = 0;
    for (int i = 1; i < work.count; i++) {
        Candidate candidate = work.candidates[i];
        Candidate current = work.candidates[best];
        if (work.scores[i] > work.scores[best] ||
            (work.scores[i] == work.scores[best] &&
             move_priority(candidate) > move_priority(current)))
            best = i;
    }
    *move = search_board.moves[work.candidates[best].edge];
    return true;
}
