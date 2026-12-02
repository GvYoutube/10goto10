#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#define MAX_LINES 1000
#define MAX_TEXT 512
#define MAX_INPUT 1024
typedef struct {
    int number;
    char text[MAX_TEXT];
} ProgramLine;
static ProgramLine program[MAX_LINES];
static size_t line_count;
static double variables[26];
static const char *cursor;
static char error[128];
static void skip_spaces(void)
{
    while (isspace((unsigned char)*cursor))
        cursor++;
}
static int take_word(const char *word)
{
    size_t length = strlen(word);
    skip_spaces();
    if (strncasecmp(cursor, word, length) != 0 ||
        (isalnum((unsigned char)cursor[length]) || cursor[length] == '_'))
        return 0;
    cursor += length;
    return 1;
}
static double parse_expression(void);
static double parse_factor(void)
{
    skip_spaces();
    if (*cursor == '+') {
        cursor++;
        return parse_factor();
    }
    if (*cursor == '-') {
        cursor++;
        return -parse_factor();
    }
    if (*cursor == '(') {
        cursor++;
        double value = parse_expression();
        skip_spaces();
        if (*cursor != ')')
            snprintf(error, sizeof(error), "expected ')'");
        else
            cursor++;
        return value;
    }
    if (isalpha((unsigned char)*cursor)) {
        int index = toupper((unsigned char)*cursor) - 'A';
        cursor++;
        if (isalnum((unsigned char)*cursor))
            snprintf(error, sizeof(error), "variables must be one letter");
        return variables[index];
    }
    char *end;
    double value = strtod(cursor, &end);
    if (end == cursor) {
        snprintf(error, sizeof(error), "expected a number or variable");
        return 0;
    }
    cursor = end;
    return value;
}
static double parse_power(void)
{
    double value = parse_factor();
    skip_spaces();
    if (*cursor == '^') {
        cursor++;
        value = pow(value, parse_power());
    }
    return value;
}
static double parse_term(void)
{
    double value = parse_power();
    for (;;) {
        skip_spaces();
        char operation = *cursor;
        if (operation != '*' && operation != '/')
            return value;
        cursor++;
        double right = parse_power();
        if (operation == '/' && right == 0) {
            snprintf(error, sizeof(error), "division by zero");
            return 0;
        }
        value = operation == '*' ? value * right : value / right;
    }
}
static double parse_expression(void)
{
    double value = parse_term();
    for (;;) {
        skip_spaces();
        char operation = *cursor;
        if (operation != '+' && operation != '-')
            return value;
        cursor++;
        double right = parse_term();
        value = operation == '+' ? value + right : value - right;
    }
}
static int find_line(int number)
{
    for (size_t i = 0; i < line_count; i++)
        if (program[i].number == number)
            return (int)i;
    return -1;
}
static int set_line(int number, const char *text)
{
    int index = find_line(number);
    if (index >= 0) {
        if (*text == '\0') {
            memmove(&program[index], &program[index + 1],
                    (line_count - (size_t)index - 1) * sizeof(program[0]));
            line_count--;
        } else {
            snprintf(program[index].text, sizeof(program[index].text), "%s", text);
        }
        return 1;
    }
    if (*text == '\0')
        return 1;
    if (line_count == MAX_LINES) {
        fprintf(stderr, "?OUT OF MEMORY\n");
        return 0;
    }
    size_t position = 0;
    while (position < line_count && program[position].number < number)
        position++;
    memmove(&program[position + 1], &program[position],
            (line_count - position) * sizeof(program[0]));
    program[position].number = number;
    snprintf(program[position].text, sizeof(program[position].text), "%s", text);
    line_count++;
    return 1;
}
static int execute(const char *statement, int *jump)
{
    cursor = statement;
    error[0] = '\0';
    skip_spaces();
    if (*cursor == '\0' || take_word("REM"))
        return 1;
    if (take_word("END") || take_word("STOP"))
        return 0;
    if (take_word("LET")) {
        skip_spaces();
        if (!isalpha((unsigned char)*cursor)) {
            snprintf(error, sizeof(error), "expected a variable");
            goto failed;
        }
        int index = toupper((unsigned char)*cursor++) - 'A';
        skip_spaces();
        if (*cursor++ != '=') {
            snprintf(error, sizeof(error), "expected '='");
            goto failed;
        }
        variables[index] = parse_expression();
    } else if (take_word("PRINT")) {
        int printed = 0;
        do {
            skip_spaces();
            if (*cursor == '"') {
                cursor++;
                while (*cursor && *cursor != '"') {
                    putchar(*cursor++);
                    printed = 1;
                }
                if (*cursor != '"') {
                    snprintf(error, sizeof(error), "unterminated string");
                    goto failed;
                }
                cursor++;
            } else {
                double value = parse_expression();
                if (error[0])
                    goto failed;
                printf("%.10g", value);
                printed = 1;
            }
            skip_spaces();
            if (*cursor == ',' || *cursor == ';') {
                putchar(*cursor++ == ',' ? ' ' : '\t');
                skip_spaces();
                if (*cursor == '\0')
                    break;
            } else {
                break;
            }
        } while (*cursor);
        if (printed)
            putchar('\n');
    } else if (take_word("GOTO")) {
        double target = parse_expression();
        if (error[0])
            goto failed;
        *jump = (int)target;
    } else if (take_word("IF")) {
        double left = parse_expression();
        skip_spaces();
        char relation = *cursor++;
        if (relation != '=' && relation != '<' && relation != '>') {
            snprintf(error, sizeof(error), "expected =, <, or >");
            goto failed;
        }
        int not_equal = 0;
        if ((*cursor == '=' || *cursor == '>') &&
            (relation == '<' || relation == '>')) {
            not_equal = *cursor == '>';
            if (*cursor == '=' || (relation == '<' && *cursor == '>'))
                cursor++;
        }
        double right = parse_expression();
        if (error[0])
            goto failed;
        if (!take_word("THEN")) {
            snprintf(error, sizeof(error), "expected THEN");
            goto failed;
        }
        double target = parse_expression();
        int condition = relation == '=' ? left == right :
                        not_equal ? left != right :
                        relation == '<' ? left < right : left > right;
        if (condition)
            *jump = (int)target;
    } else {
        snprintf(error, sizeof(error), "unknown statement");
        goto failed;
    }
    skip_spaces();
    if (*cursor != '\0') {
        snprintf(error, sizeof(error), "unexpected text");
        goto failed;
    }
    return 1;
failed:
    fprintf(stderr, "?%s\n", error);
    return -1;
}
static void list_program(void)
{
    for (size_t i = 0; i < line_count; i++)
        printf("%d %s\n", program[i].number, program[i].text);
}
static void run_program(void)
{
    memset(variables, 0, sizeof(variables));
    size_t pc = 0;
    size_t steps = 0;
    while (pc < line_count) {
        if (++steps > 100000) {
            fprintf(stderr, "?TOO MANY STEPS\n");
            return;
        }
        int jump = 0;
        int result = execute(program[pc].text, &jump);
        if (result <= 0)
            return;
        if (jump) {
            int target = find_line(jump);
            if (target < 0) {
                fprintf(stderr, "?UNDEFINED LINE %d\n", jump);
                return;
            }
            pc = (size_t)target;
        } else {
            pc++;
        }
    }
}
static void prompt(void)
{
    char input[MAX_INPUT];
    for (;;) {
        fputs("] ", stdout);
        fflush(stdout);
        if (!fgets(input, sizeof(input), stdin))
            break;
        input[strcspn(input, "\r\n")] = '\0';
        char *start = input;
        while (isspace((unsigned char)*start))
            start++;
        if (*start == '\0')
            continue;
        char *end;
        long number = strtol(start, &end, 10);
        if (end != start && isspace((unsigned char)*end)) {
            while (isspace((unsigned char)*end))
                end++;
            set_line((int)number, end);
        } else if (strcasecmp(start, "RUN") == 0) {
            run_program();
        } else if (strcasecmp(start, "LIST") == 0) {
            list_program();
        } else if (strcasecmp(start, "NEW") == 0) {
            line_count = 0;
            memset(variables, 0, sizeof(variables));
        } else if (strcasecmp(start, "QUIT") == 0 || strcasecmp(start, "EXIT") == 0) {
            break;
        } else {
            int jump = 0;
            execute(start, &jump);
        }
    }
}
static void show_startup_screen(void)
{
    printf("\033[32;40m\033[2J\033[H");
    puts("****************************************");
    puts("*  APPLESOFT ][ FLOATING POINT BASIC   *");
    puts("****************************************");
    // cpyright notice
    puts("Use for 10goto10. All rights go to Apple Inc. 10goto10 is not an official Apple software product nor endorsed by Apple.");
    puts("\nREADY");
}
static int run_file(const char *path)
{
    FILE *file = fopen(path, "r");
    if (!file) {
        perror("10goto10");
        return 0;
    }
    char input[MAX_INPUT];
    int source_line = 0;
    line_count = 0;
    while (fgets(input, sizeof(input), file)) {
        source_line++;
        input[strcspn(input, "\r\n")] = '\0';
        char *start = input;
        while (isspace((unsigned char)*start))
            start++;
        if (*start == '\0')
            continue;
        char *end;
        long number = strtol(start, &end, 10);
        if (end == start || number < 0 || number > INT_MAX ||
            !isspace((unsigned char)*end)) {
            fprintf(stderr, "?INVALID BASIC FILE AT LINE %d\n", source_line);
            fclose(file);
            line_count = 0;
            return 0;
        }
        while (isspace((unsigned char)*end))
            end++;
        if (!set_line((int)number, end)) {
            fclose(file);
            line_count = 0;
            return 0;
        }
    }
    if (ferror(file)) {
        perror("10goto10");
        fclose(file);
        line_count = 0;
        return 0;
    }
    fclose(file);
    run_program();
    return 1;
}
int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "r") == 0) {
        char path[MAX_INPUT];
        printf("Path to .bas file: ");
        fflush(stdout);
        if (!fgets(path, sizeof(path), stdin))
            return 0;
        path[strcspn(path, "\r\n")] = '\0';
        char *start = path;
        while (isspace((unsigned char)*start))
            start++;
        run_file(start);
        return 0;
    }
    show_startup_screen();
    prompt();
    printf("\033[0m\n");
    return 0;
}
