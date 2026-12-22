#include "mind.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

void mind_init(MindGame *game)
{
    if (game == NULL) {
        return;
    }

    /* memset clears all fields, including the history array. */
    memset(game, 0, sizeof(*game));
    game->low = MIND_MIN_NUMBER;
    game->high = MIND_MAX_NUMBER;
}

int mind_next_guess(const MindGame *game)
{
    if (game == NULL || game->finished || game->low > game->high ||
        game->guesses_used >= MIND_MAX_GUESSES) {
        return -1;
    }

    /* BINARY SEARCH: Split the remaining range into two halves. */
    return game->low + (game->high - game->low) / 2;
}

MindStatus mind_submit_feedback(MindGame *game, Feedback feedback)
{
    int guess;
    GameEvent *event;

    if (game == NULL) {
        return MIND_INVALID;
    }
    if (feedback != FEEDBACK_HIGHER && feedback != FEEDBACK_LOWER &&
        feedback != FEEDBACK_CORRECT) {
        return MIND_INVALID;
    }

    guess = mind_next_guess(game);
    if (guess == -1) {
        return MIND_INVALID;
    }

    /* Impossible answers are rejected without counting a guess.
       E.g. saying 'higher' when the upper limit equals our guess. */
    if ((feedback == FEEDBACK_HIGHER && guess >= game->high) ||
        (feedback == FEEDBACK_LOWER && guess <= game->low)) {
        return MIND_INCONSISTENT;
    }

    /* POINTER to the next element of the history ARRAY. */
    event = &game->history[game->guesses_used];
    event->type = EVENT_GUESS;
    event->data.guess.low_before = game->low;
    event->data.guess.high_before = game->high;
    event->data.guess.guessed_number = guess;
    event->data.guess.feedback = feedback;
    game->guesses_used++;

    if (feedback == FEEDBACK_CORRECT) {
        /* The RESULT uses the other member of the UNION. */
        event = &game->history[game->guesses_used];
        event->type = EVENT_RESULT;
        event->data.result.secret_number = guess;
        event->data.result.total_guesses = game->guesses_used;
        game->finished = 1;
        return MIND_WON;
    }

    if (feedback == FEEDBACK_HIGHER) {
        game->low = guess + 1;
    } else {
        game->high = guess - 1;
    }
    return MIND_CONTINUE;
}

const char *mind_feedback_name(Feedback feedback)
{
    switch (feedback) {
        case FEEDBACK_HIGHER:  return "HIGHER";
        case FEEDBACK_LOWER:   return "LOWER";
        case FEEDBACK_CORRECT: return "CORRECT";
        default:               return "UNKNOWN";
    }
}

int mind_save_log(const MindGame *game, const char *filename)
{
    FILE *file;
    time_t now;
    struct tm *local;
    char date_text[32];
    int i;

    if (game == NULL || filename == NULL) {
        return 0;
    }

    file = fopen(filename, "a");  /* File handling: append, don't erase. */
    if (file == NULL) {
        return 0;
    }

    now = time(NULL);
    local = localtime(&now);
    if (local != NULL && strftime(date_text, sizeof(date_text),
                                   "%Y-%m-%d %H:%M:%S", local) > 0) {
        fprintf(file, "Date: %s\n", date_text);
    } else {
        fprintf(file, "Date: unavailable\n");
    }

    fprintf(file, "========================================\n");
    for (i = 0; i < game->guesses_used; ++i) {
        const GuessRecord *record = &game->history[i].data.guess;
        fprintf(file, "Guess %d: %d | Range [%d, %d] | Reply: %s\n",
                i + 1, record->guessed_number,
                record->low_before, record->high_before,
                mind_feedback_name(record->feedback));
    }

    if (game->finished) {
        const GameResult *result = &game->history[game->guesses_used].data.result;
        fprintf(file, "Result: WON | Number: %d | Guesses: %d\n",
                result->secret_number, result->total_guesses);
    } else {
        fprintf(file, "Result: GAME ABORTED | Guesses: %d\n",
                game->guesses_used);
    }
    fprintf(file, "========================================\n\n");

    return fclose(file) == 0;
}