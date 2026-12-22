#ifndef MIND_H
#define MIND_H

/* Public interface for the Mind Reader game engine. */

#define MIND_MIN_NUMBER 1
#define MIND_MAX_NUMBER 100
#define MIND_MAX_GUESSES 7
#define MIND_MAX_EVENTS (MIND_MAX_GUESSES + 1)

typedef enum {
    FEEDBACK_LOWER = -1,
    FEEDBACK_CORRECT = 0,
    FEEDBACK_HIGHER = 1
} Feedback;

typedef enum {
    EVENT_GUESS,
    EVENT_RESULT
} EventType;

/* STRUCT: Stores one guess and the player's reply. */
typedef struct {
    int low_before;
    int high_before;
    int guessed_number;
    Feedback feedback;
} GuessRecord;

/* STRUCT: Stores the final outcome of a completed game. */
typedef struct {
    int secret_number;
    int total_guesses;
} GameResult;

/* UNION: Each history event stores EITHER a guess OR a result.
   A union saves space because its members share memory. */
typedef union {
    GuessRecord guess;
    GameResult result;
} EventData;

typedef struct {
    EventType type; /* Tells us which union member is active. */
    EventData data;
} GameEvent;

/* STRUCT + ARRAY: A game contains up to 7 guess events + 1 result event. */
typedef struct {
    int low;
    int high;
    int guesses_used;
    int finished;
    GameEvent history[MIND_MAX_EVENTS];
} MindGame;

typedef enum {
    MIND_INCONSISTENT = -2,
    MIND_INVALID = -1,
    MIND_CONTINUE = 0,
    MIND_WON = 1
} MindStatus;

/* FUNCTIONS + POINTERS: The engine receives pointers to game structures. */
void mind_init(MindGame *game);
int mind_next_guess(const MindGame *game);
MindStatus mind_submit_feedback(MindGame *game, Feedback feedback);
const char *mind_feedback_name(Feedback feedback);
int mind_save_log(const MindGame *game, const char *filename);

#endif /* MIND_H */