#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MESSAGES 100
#define MAX_SENDER 64
#define MAX_BODY 512
#define MAX_CATEGORY 16
#define DB_FILE "messages_db.txt"

typedef struct {
    int id;
    char sender[MAX_SENDER];
    char body[MAX_BODY];
    int char_count;
    int word_count;
    int digit_count;
    int upper_count;
    char category[MAX_CATEGORY];
} MessageRecord;

/* Function prototypes */
void clear_stdin(void);
void trim_newline(char *str);
void to_lowercase_copy(const char *src, char *dst, size_t dst_size);
void analyze_message_text(const char *body, MessageRecord *rec);
void add_message(MessageRecord records[], int *count, int *next_id);
void view_all_messages(const MessageRecord records[], int count);
void search_messages(const MessageRecord records[], int count);
void delete_message(MessageRecord records[], int *count);
void save_to_file(const MessageRecord records[], int count);
void load_from_file(MessageRecord records[], int *count, int *next_id);
void print_menu(void);

int main(void) {
    MessageRecord records[MAX_MESSAGES];
    int count = 0;
    int next_id = 1;
    int choice = 0;

    load_from_file(records, &count, &next_id);

    do {
        print_menu();
        if (scanf("%d", &choice) != 1) {
            printf("\nInvalid input. Please enter a number.\n");
            clear_stdin();
            continue;
        }
        clear_stdin();

        switch (choice) {
            case 1:
                add_message(records, &count, &next_id);
                break;
            case 2:
                view_all_messages(records, count);
                break;
            case 3:
                search_messages(records, count);
                break;
            case 4:
                delete_message(records, &count);
                break;
            case 5:
                save_to_file(records, count);
                break;
            case 6:
                save_to_file(records, count);
                printf("\nExiting Text Message Analyzer. Goodbye!\n");
                break;
            default:
                printf("\nInvalid option (%d). Choose 1 to 6.\n", choice);
                break;
        }
    } while (choice != 6);

    return 0;
}

void print_menu(void) {
    printf("\n========================================\n");
    printf("      TEXT MESSAGE ANALYZER SYSTEM      \n");
    printf("========================================\n");
    printf("1. Analyze & Add New Message\n");
    printf("2. View All Message Records\n");
    printf("3. Search Messages (Sender / Keyword)\n");
    printf("4. Delete Message Record by ID\n");
    printf("5. Save Records to File\n");
    printf("6. Save & Exit\n");
    printf("Enter choice: ");
}

void clear_stdin(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* discard leftover characters */
    }
}

void trim_newline(char *str) {
    size_t len = strlen(str);
    if (len > 0 && str[len - 1] == '\n') {
        str[len - 1] = '\0';
    }
}

void to_lowercase_copy(const char *src, char *dst, size_t dst_size) {
    size_t i = 0;
    if (dst_size == 0) return;
    while (src[i] != '\0' && i < dst_size - 1) {
        dst[i] = (char)tolower((unsigned char)src[i]);
        i++;
    }
    dst[i] = '\0';
}

/* Computes text metrics and assigns a simple rule-based category */
void analyze_message_text(const char *body, MessageRecord *rec) {
    int i = 0;
    int in_word = 0;
    char lower_body[MAX_BODY];

    rec->char_count = (int)strlen(body);
    rec->word_count = 0;
    rec->digit_count = 0;
    rec->upper_count = 0;

    while (body[i] != '\0') {
        unsigned char ch = (unsigned char)body[i];

        if (isdigit(ch)) {
            rec->digit_count++;
        }
        if (isupper(ch)) {
            rec->upper_count++;
        }
        if (isspace(ch)) {
            in_word = 0;
        } else if (!in_word) {
            in_word = 1;
            rec->word_count++;
        }
        i++;
    }

    to_lowercase_copy(body, lower_body, sizeof(lower_body));

    if (strstr(lower_body, "promo") != NULL ||
        strstr(lower_body, "winner") != NULL ||
        strstr(lower_body, "claim") != NULL ||
        strstr(lower_body, "free") != NULL ||
        strstr(lower_body, "click link") != NULL) {
        snprintf(rec->category, sizeof(rec->category), "SPAM");
    } else if (strstr(lower_body, "urgent") != NULL ||
               strstr(lower_body, "asap") != NULL ||
               strstr(lower_body, "emergency") != NULL ||
               strstr(lower_body, "alert") != NULL) {
        snprintf(rec->category, sizeof(rec->category), "URGENT");
    } else {
        snprintf(rec->category, sizeof(rec->category), "NORMAL");
    }
}

void add_message(MessageRecord records[], int *count, int *next_id) {
    if (*count >= MAX_MESSAGES) {
        printf("\nStorage full! Maximum capacity is %d messages.\n", MAX_MESSAGES);
        return;
    }

    MessageRecord new_rec;
    memset(&new_rec, 0, sizeof(new_rec));
    new_rec.id = (*next_id)++;

    printf("\nEnter Sender (name or number): ");
    if (fgets(new_rec.sender, sizeof(new_rec.sender), stdin) == NULL) {
        printf("Error reading sender.\n");
        return;
    }
    trim_newline(new_rec.sender);
    if (strlen(new_rec.sender) == 0) {
        snprintf(new_rec.sender, sizeof(new_rec.sender), "Unknown");
    }

    printf("Enter Message Text: ");
    if (fgets(new_rec.body, sizeof(new_rec.body), stdin) == NULL) {
        printf("Error reading message body.\n");
        return;
    }
    trim_newline(new_rec.body);
    if (strlen(new_rec.body) == 0) {
        printf("Message text cannot be empty. Record not added.\n");
        return;
    }

    /* Replace '|' in body/sender so file delimiter stays clean */
    for (size_t i = 0; new_rec.sender[i] != '\0'; i++) {
        if (new_rec.sender[i] == '|') new_rec.sender[i] = '/';
    }
    for (size_t i = 0; new_rec.body[i] != '\0'; i++) {
        if (new_rec.body[i] == '|') new_rec.body[i] = '/';
    }

    analyze_message_text(new_rec.body, &new_rec);
    records[*count] = new_rec;
    (*count)++;

    printf("\n[Saved Record #%d] Category: %s | Words: %d | Chars: %d | Digits: %d | Uppercase: %d\n",
           new_rec.id, new_rec.category, new_rec.word_count,
           new_rec.char_count, new_rec.digit_count, new_rec.upper_count);
}

void view_all_messages(const MessageRecord records[], int count) {
    if (count == 0) {
        printf("\nNo message records found.\n");
        return;
    }

    printf("\n--- Stored Message Records (%d) ---\n", count);
    for (int i = 0; i < count; i++) {
        printf("ID: %d | From: %s | Tag: [%s]\n",
               records[i].id, records[i].sender, records[i].category);
        printf("   Stats: %d chars, %d words, %d digits, %d uppercase\n",
               records[i].char_count, records[i].word_count,
               records[i].digit_count, records[i].upper_count);
        printf("   Text : \"%s\"\n", records[i].body);
        printf("----------------------------------------\n");
    }
}

void search_messages(const MessageRecord records[], int count) {
    char query[MAX_BODY];
    char lower_query[MAX_BODY];
    char lower_sender[MAX_SENDER];
    char lower_body[MAX_BODY];
    int matches = 0;

    if (count == 0) {
        printf("\nNo records available to search.\n");
        return;
    }

    printf("\nEnter sender name or message keyword to search: ");
    if (fgets(query, sizeof(query), stdin) == NULL) {
        return;
    }
    trim_newline(query);
    if (strlen(query) == 0) {
        printf("Search query cannot be empty.\n");
        return;
    }

    to_lowercase_copy(query, lower_query, sizeof(lower_query));

    printf("\n--- Search Results for \"%s\" ---\n", query);
    for (int i = 0; i < count; i++) {
        to_lowercase_copy(records[i].sender, lower_sender, sizeof(lower_sender));
        to_lowercase_copy(records[i].body, lower_body, sizeof(lower_body));

        if (strstr(lower_sender, lower_query) != NULL ||
            strstr(lower_body, lower_query) != NULL) {
            printf("ID: %d | From: %s | Tag: [%s] | \"%s\"\n",
                   records[i].id, records[i].sender,
                   records[i].category, records[i].body);
            matches++;
        }
    }

    if (matches == 0) {
        printf("No matching messages found.\n");
    }
}

void delete_message(MessageRecord records[], int *count) {
    int target_id = 0;
    int found_index = -1;

    if (*count == 0) {
        printf("\nNo records to delete.\n");
        return;
    }

    printf("\nEnter Message ID to delete: ");
    if (scanf("%d", &target_id) != 1) {
        printf("Invalid ID.\n");
        clear_stdin();
        return;
    }
    clear_stdin();

    for (int i = 0; i < *count; i++) {
        if (records[i].id == target_id) {
            found_index = i;
            break;
        }
    }

    if (found_index == -1) {
        printf("Message with ID %d not found.\n", target_id);
        return;
    }

    for (int i = found_index; i < *count - 1; i++) {
        records[i] = records[i + 1];
    }
    (*count)--;

    printf("Deleted message record with ID %d.\n", target_id);
}

void save_to_file(const MessageRecord records[], int count) {
    FILE *fp = fopen(DB_FILE, "w");
    if (fp == NULL) {
        perror("Error opening database file for writing");
        return;
    }

    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d|%s|%s|%d|%d|%d|%d|%s\n",
                records[i].id,
                records[i].sender,
                records[i].body,
                records[i].char_count,
                records[i].word_count,
                records[i].digit_count,
                records[i].upper_count,
                records[i].category);
    }

    fclose(fp);
    printf("\nSaved %d record(s) to %s.\n", count, DB_FILE);
}

/* Helper to read the next '|' -delimited field while preserving empty fields */
static char *next_pipe_field(char **cursor) {
    if (cursor == NULL || *cursor == NULL) {
        return NULL;
    }
    char *start = *cursor;
    char *sep = strchr(start, '|');
    if (sep != NULL) {
        *sep = '\0';
        *cursor = sep + 1;
    } else {
        *cursor = NULL;
    }
    return start;
}

void load_from_file(MessageRecord records[], int *count, int *next_id) {
    FILE *fp = fopen(DB_FILE, "r");
    char line[1024];

    *count = 0;
    *next_id = 1;

    if (fp == NULL) {
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL && *count < MAX_MESSAGES) {
        MessageRecord rec;
        char *cursor = line;
        char *f1, *f2, *f3, *f4, *f5, *f6, *f7, *f8;

        trim_newline(line);
        if (strlen(line) == 0) {
            continue;
        }

        f1 = next_pipe_field(&cursor);
        f2 = next_pipe_field(&cursor);
        f3 = next_pipe_field(&cursor);
        f4 = next_pipe_field(&cursor);
        f5 = next_pipe_field(&cursor);
        f6 = next_pipe_field(&cursor);
        f7 = next_pipe_field(&cursor);
        f8 = next_pipe_field(&cursor);

        if (!f1 || !f2 || !f3 || !f4 || !f5 || !f6 || !f7 || !f8) {
            continue;
        }

        memset(&rec, 0, sizeof(rec));
        rec.id = atoi(f1);
        snprintf(rec.sender, sizeof(rec.sender), "%s", f2);
        snprintf(rec.body, sizeof(rec.body), "%s", f3);
        rec.char_count = atoi(f4);
        rec.word_count = atoi(f5);
        rec.digit_count = atoi(f6);
        rec.upper_count = atoi(f7);
        snprintf(rec.category, sizeof(rec.category), "%s", f8);

        records[*count] = rec;
        if (rec.id >= *next_id) {
            *next_id = rec.id + 1;
        }
        (*count)++;
    }

    fclose(fp);
}
