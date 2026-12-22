#include "mind.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define LOG_FILE "log.txt"
#define INPUT_SIZE 64

/* Read a full line safely, without scanf's common leftover-newline issue. */
static int read_line(char *text, size_t size)
{
    size_t len;
    int c;

    if (fgets(text, (int)size, stdin) == NULL) {
        return 0;
    }
    len = strlen(text);
    if (len > 0 && text[len - 1] == '\n') {
        text[len - 1] = '\0';
    } else {
        while ((c = getchar()) != '\n' && c != EOF) {
            /* Discard extra input characters. */
        }
    }
    return 1;
}

/* Convert user input to lowercase and remove surrounding spaces. */
static void normalize(char *text)
{
    char *start = text;
    size_t len;
    size_t i;

    while (*start != '\0' && isspace((unsigned char)*start)) {
        ++start;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }
    len = strlen(text);
    while (len > 0 && isspace((unsigned char)text[len - 1])) {
        text[--len] = '\0';
    }
    for (i = 0; text[i] != '\0'; ++i) {
        text[i] = (char)tolower((unsigned char)text[i]);
    }
}

static int parse_feedback(const char *input, Feedback *feedback)
{
    if (strcmp(input, "h") == 0 || strcmp(input, "higher") == 0) {
        *feedback = FEEDBACK_HIGHER;
    } else if (strcmp(input, "l") == 0 || strcmp(input, "lower") == 0) {
        *feedback = FEEDBACK_LOWER;
    } else if (strcmp(input, "c") == 0 || strcmp(input, "correct") == 0) {
        *feedback = FEEDBACK_CORRECT;
    } else {
        return 0;
    }
    return 1;
}

static void print_help(void)
{
    puts("\nHOW TO PLAY");
    puts("1. Think of an integer from 1 to 100. Do not tell the computer.");
    puts("2. The computer guesses your number.");
    puts("3. Reply H (higher), L (lower), or C (correct).");
    puts("   Example: For secret 73, if guess is 50, reply H.");
    puts("4. Honest answers guarantee success within 7 guesses.");
    puts("5. Each finished or aborted game is appended to log.txt.");
    puts("Type Q during a game to return to the menu.\n");
}

static void show_log(void)
{
    FILE *file = fopen(LOG_FILE, "r");
    char line[256];

    if (file == NULL) {
        puts("\nNo game history yet. Play a game first.\n");
        return;
    }

    puts("\n========== GAME LOGS ==========");
    while (fgets(line, sizeof(line), file) != NULL) {
        fputs(line, stdout);
    }
    puts("========== END OF LOG =========\n");
    fclose(file);
}

/* Demonstrates a POINTER to a STRUCT, using the game engine functions. */
static int play_game(void)
{
    MindGame game;
    char reply[INPUT_SIZE];

    mind_init(&game);
    puts("\nThink of your number (1 to 100). Ready!");

    while (!game.finished) {
        int guess = mind_next_guess(&game);
        Feedback feedback;
        MindStatus status;

        if (guess == -1) {
            puts("No more valid guesses. Restart and answer consistently.");
            break;
        }

        printf("\nGuess %d/%d: Is your number %d?\n",
               game.guesses_used + 1, MIND_MAX_GUESSES, guess);
        printf("Reply [H]igher, [L]ower, [C]orrect, or [Q]uit: ");

        if (!read_line(reply, sizeof(reply))) {
            puts("\nInput closed; leaving game.");
            if (game.guesses_used > 0 && !mind_save_log(&game, LOG_FILE)) {
                puts("Warning: could not write the log file.");
            }
            return 0;
        }
        normalize(reply);

        if (strcmp(reply, "q") == 0 || strcmp(reply, "quit") == 0) {
            puts("Game stopped.");
            break;
        }
        if (!parse_feedback(reply, &feedback)) {
            puts("Invalid reply. Please enter H, L, C, or Q.");
            continue;
        }

        status = mind_submit_feedback(&game, feedback);
        if (status == MIND_INCONSISTENT) {
            puts("That answer contradicts the remaining range.");
            puts("Please check your secret number and reply again.");
            continue;
        }
        if (status == MIND_INVALID) {
            puts("Unexpected engine error.");
            break;
        }
        if (status == MIND_WON) {
            const GameResult *result =
                &game.history[game.guesses_used].data.result;
            printf("\n*** MIND READ! Your number is %d. ***\n",
                   result->secret_number);
            printf("Solved in %d out of %d guesses!\n",
                   result->total_guesses, MIND_MAX_GUESSES);
        }
    }

    if (game.guesses_used > 0) {
        if (mind_save_log(&game, LOG_FILE)) {
            puts("Game saved in log.txt.\n");
        } else {
            puts("Warning: unable to save log.txt.\n");
        }
    }
    return 1;
}

int main(void)
{
    char choice[INPUT_SIZE];

    puts("==========================================");
    puts("             MIND READER 1.0");
    puts("      Number Guessing by Binary Search");
    puts("==========================================");

    for (;;) {
        puts("\n1. Start game");
        puts("2. How to play");
        puts("3. View saved game logs");
        puts("4. Exit");
        printf("Choose an option (1-4): ");

        if (!read_line(choice, sizeof(choice))) {
            puts("\nGoodbye!");
            return 0;
        }
        normalize(choice);

        if (strcmp(choice, "1") == 0) {
            if (!play_game()) {
                return 0;
            }
        } else if (strcmp(choice, "2") == 0) {
            print_help();
        } else if (strcmp(choice, "3") == 0) {
            show_log();
        } else if (strcmp(choice, "4") == 0) {
            puts("Goodbye!");
            return 0;
        } else {
            puts("Please enter a valid menu option.");
        }
    }
}