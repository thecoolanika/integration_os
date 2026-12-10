#include "input.h"

#include "util/memset.h"
#include "util/string.h"

#include <stdio.h>  // setvbuf — show "> " without changing shell.c
#include <stdlib.h> // for malloc, realloc, free only!

void userinput_init() {
    /* stdout is line-buffered on a tty, so fprintf("> ") stays invisible
     * until a newline. Unbuffer here so shell.c needs no fflush. */
    setvbuf(stdout, NULL, _IONBF, 0);
    input_length = 0;
    num_tokens = 0;
    tokens = NULL;
}

void userinput_reset() {
    for(int i = 0; i < input_length; i++){
        input_buffer[i] = '\0'; // clear the raw input buffer
    }
    for(int i = 0; i < num_tokens - 1; i++){
        // clear the whole token, not just 2 bytes of it
        tokens[i] = memset(tokens[i], strlen(tokens[i]), '\0');
    }
    input_length = 0;
    num_tokens = 0;
}


void userinput_cleanup() {
    for(int i = 0; i < input_length; i++){
        input_buffer[i] = '\0';
    }
    for(int i = 0; i < num_tokens; i++){
        free(tokens[i]); // free each token string
    }
    free(tokens); // free the token array itself
    input_length = 0;
    num_tokens = 0;
}


long handle_user_input(const char *user_input, long str_len, char **command) {
    if(command == NULL || user_input == NULL || str_len == 0){
        return -1;
    }
    char* buf = (char* ) malloc(str_len + 1);
    //userinput_reset();
    //strncat(buf, user_input, str_len);

    long i = 0;
    long j = 0;
    //skip leading whitespaces
    while(user_input[i] == ' '){
        i++;
    }
     // trim trailing spaces/newlines, walking back from the buffer's real
    // length so newlines at the end always get stripped
    while(user_input[i]!='\0'){
        char c = user_input[i];

        if (c == '\n') {
            break; // newline signifies end of command 
        }
        // leading or repeated whitespace: skip
        if (c == ' ' || c == '\t') {
            if (j != 0 && buf[j - 1] != ' ') { 
                buf[j] = ' '; 
                j++; 
            }
        } 
        else {
            buf[j] = c; // normal character: copy it
            j++;
        }
        i++;
    }
    buf[j] = '\0'; // required before strlen / caller use
    long buf_len = j;
    if (buf_len > 0 && buf[buf_len - 1] == ' ') {
        buf[buf_len - 1] = '\0';
        buf_len--;
    }
    *command = buf;
    input_length = buf_len;
    return buf_len;
}

long tokenize_input(char *str, long strlen_, char ***user_tokens) {
    if (str == NULL) {
        return -1;
    }

    // free tokens from any previous call so we don't leak them
    for (int i = 0; i < num_tokens; i++) {
        free(tokens[i]);
    }

    // count words by counting spaces that are actually followed by a new
    // word, so consecutive spaces don't inflate the count
    long words = 0;
    int in_word = 0;
    for (int i = 0; i < strlen_; i++) {
        if (str[i] != ' ') {
            if (!in_word) words++;
            in_word = 1;
        } else {
            in_word = 0;
        }
    }

    tokens = (char **) realloc(tokens, (words + 1) * sizeof(char *));

    char word[strlen_ + 1];
    int str_i = 0;
    int word_i = 0;
    int i = 0;

    while (str[str_i] != '\0') {
        if (str[str_i] != ' ') {
            word[word_i] = str[str_i]; // accumulate current word
            word_i++;
        }
        else if (word_i != 0) {
            // only flush a token when we've actually built up a word,
            // so runs of spaces don't create empty tokens
            tokens[i] = malloc(sizeof(char) * (word_i + 1));

            for (int j = 0; j < word_i; j++) {
                tokens[i][j] = word[j];
            }

            tokens[i][word_i] = '\0';

            word_i = 0;
            i++;
        }

        str_i++;
    }

    if (word_i != 0) {
        // flush the final word (no trailing space to trigger it above)
        tokens[i] = malloc(sizeof(char) * (word_i + 1));

        for (int j = 0; j < word_i; j++) {
            tokens[i][j] = word[j];
        }

        tokens[i][word_i] = '\0';
        i++;
    }

    tokens[i] = NULL;

    *user_tokens = tokens;
    num_tokens = i + 1;

    return num_tokens;
}