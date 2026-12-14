#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <unistd.h>

#define NAME_LEN 32
#define TOKEN_LEN 32
#define MAX_TOKENS 8
#define LINE_LEN 256
#define MAP_SIZE 101
#define MAX_VALUE 100000
#define PROCESS_TOKEN_COUNT 5
#define EVENT_TOKEN_COUNT 3

typedef enum {
    STATE_NEW,
    STATE_READY,
    STATE_RUNNING,
    STATE_WAITING,
    STATE_TERMINATED
} State;

typedef enum {
    EVENT_KILL,
    EVENT_STATUS
} EventType;

static const char *state_names[] = {
    [STATE_NEW] = "NEW",
    [STATE_READY] = "READY",
    [STATE_RUNNING] = "RUNNING",
    [STATE_WAITING] = "WAITING",
    [STATE_TERMINATED] = "TERMINATED"
};

typedef struct Pcb {
    char name[NAME_LEN];
    int pid;
    int burst_time;
    int io_start;
    int io_duration;
    int cpu_done;
    int io_left;
    int input_order;
    int finish_time;
    bool killed;
    State state;
    struct Pcb *next_in_map;
    struct Pcb *next_in_queue;
} Pcb;

typedef struct {
    Pcb *head;
    Pcb *tail;
    int size;
} Queue;

typedef struct Event {
    EventType type;
    int id;
    int time;
    struct Event *next;
} Event;

typedef struct {
    Event *head;
    Event *tail;
} EventList;

typedef struct {
    Pcb *slots[MAP_SIZE];
} HashMap;

typedef struct {
    Pcb **items;
    int count;
    int capacity;
} ProcessList;

typedef struct {
    Queue ready;
    Queue waiting;
    Queue finished;
    Pcb *running;
    int clock;
} Scheduler;

static void memory_error(void)
{
    fputs("Error: out of memory\n", stderr);
    exit(1);
}

static void queue_add(Queue *queue, Pcb *process)
{
    process->next_in_queue = NULL;
    if (queue->tail == NULL)
        queue->head = process;
    else
        queue->tail->next_in_queue = process;
    queue->tail = process;
    queue->size++;
}

static Pcb *queue_take(Queue *queue)
{
    Pcb *process = queue->head;

    if (process == NULL)
        return NULL;
    queue->head = process->next_in_queue;
    if (queue->head == NULL)
        queue->tail = NULL;
    process->next_in_queue = NULL;
    queue->size--;
    return process;
}

static void queue_remove(Queue *queue, Pcb *target)
{
    Pcb *previous = NULL;
    Pcb *current = queue->head;

    while (current != NULL && current != target) {
        previous = current;
        current = current->next_in_queue;
    }
    if (current == NULL)
        return;
    if (previous == NULL)
        queue->head = current->next_in_queue;
    else
        previous->next_in_queue = current->next_in_queue;
    if (queue->tail == current)
        queue->tail = previous;
    current->next_in_queue = NULL;
    queue->size--;
}

static unsigned int map_slot(int id)
{
    return (unsigned int)id % MAP_SIZE;
}

static Pcb *map_find(HashMap *map, int id)
{
    Pcb *process = map->slots[map_slot(id)];

    while (process != NULL && process->pid != id)
        process = process->next_in_map;
    return process;
}

static void map_add(HashMap *map, Pcb *process)
{
    unsigned int slot = map_slot(process->pid);

    process->next_in_map = map->slots[slot];
    map->slots[slot] = process;
}

static void list_add(ProcessList *processes, Pcb *process)
{
    if (processes->count == processes->capacity) {
        int new_capacity = processes->capacity == 0 ? 8 : processes->capacity * 2;
        Pcb **bigger = realloc(processes->items, new_capacity * sizeof(Pcb *));

        if (bigger == NULL)
            memory_error();
        processes->items = bigger;
        processes->capacity = new_capacity;
    }
    process->input_order = processes->count;
    processes->items[processes->count] = process;
    processes->count++;
}

static int parse_number(const char *text, int *value)
{
    char *end;
    long result;

    errno = 0;
    result = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno != 0 || result < 0 || result > MAX_VALUE)
        return 0;
    *value = (int)result;
    return 1;
}

static int parse_io_field(const char *text, int *value)
{
    if (strcmp(text, "-") == 0) {
        *value = 0;
        return 1;
    }
    return parse_number(text, value);
}

static int split_tokens(const char *line, char tokens[][TOKEN_LEN], int max_tokens)
{
    int count = 0;
    int length;

    while (*line != '\0') {
        line += strspn(line, " \t\r\n");
        if (*line == '\0')
            break;
        length = (int)strcspn(line, " \t\r\n");
        if (count == max_tokens)
            return max_tokens + 1;
        if (length >= TOKEN_LEN)
            return -1;
        memcpy(tokens[count], line, length);
        tokens[count][length] = '\0';
        count++;
        line += length;
    }
    return count;
}

static const char *check_process(const Pcb *process, HashMap *map)
{
    if (process->pid <= 0)
        return "PID must be between 1 and 100000";
    if (process->burst_time <= 0)
        return "burst time must be between 1 and 100000";
    if (process->io_duration > 0 && (process->io_start < 1 || process->io_start >= process->burst_time))
        return "I/O start must be at least 1 and less than burst time";
    if (map_find(map, process->pid) != NULL)
        return "duplicate PID";
    return NULL;
}

static int read_line(char *line, int size)
{
    int letter;
    int length;

    if (fgets(line, size, stdin) == NULL)
        return 0;
    length = (int)strlen(line);
    if (length == size - 1 && line[length - 1] != '\n') {
        letter = getchar();
        if (letter == EOF || letter == '\n')
            return 1;
        while (letter != '\n' && letter != EOF)
            letter = getchar();
        return -1;
    }
    return 1;
}

static void add_process(char tokens[][TOKEN_LEN], int count, int line_no,
                        HashMap *map, ProcessList *processes)
{
    Pcb draft;
    Pcb *process;
    const char *error;

    if (count != PROCESS_TOKEN_COUNT) {
        printf("Line %d ignored: expected <name> <pid> <burst> <io_start> <io_duration>\n", line_no);
        return;
    }
    if (strlen(tokens[0]) >= NAME_LEN) {
        printf("Line %d ignored: process name too long\n", line_no);
        return;
    }
    memset(&draft, 0, sizeof(draft));
    snprintf(draft.name, NAME_LEN, "%s", tokens[0]);
    if (!parse_number(tokens[1], &draft.pid) ||
        !parse_number(tokens[2], &draft.burst_time) ||
        !parse_io_field(tokens[3], &draft.io_start) ||
        !parse_io_field(tokens[4], &draft.io_duration)) {
        printf("Line %d ignored: numbers must be whole values from 0 to 100000 ('-' means no I/O)\n", line_no);
        return;
    }
    error = check_process(&draft, map);
    if (error != NULL) {
        printf("Line %d ignored: %s\n", line_no, error);
        return;
    }
    if (draft.io_duration == 0)
        draft.io_start = 0;

    process = malloc(sizeof(Pcb));
    if (process == NULL)
        memory_error();
    *process = draft;
    process->state = STATE_NEW;
    map_add(map, process);
    list_add(processes, process);
}

static void add_event(EventList *events, EventType type, char tokens[][TOKEN_LEN],
                      int count, int line_no)
{
    Event *event;
    int id;
    int time;

    if (count != EVENT_TOKEN_COUNT || !parse_number(tokens[1], &id) ||
        !parse_number(tokens[2], &time) || id <= 0) {
        if (type == EVENT_KILL)
            printf("Line %d ignored: expected KILL <pid> <kill_time>\n", line_no);
        else
            printf("Line %d ignored: expected STATUS <pid> <time>\n", line_no);
        return;
    }
    event = malloc(sizeof(Event));
    if (event == NULL)
        memory_error();
    event->type = type;
    event->id = id;
    event->time = time;
    event->next = NULL;
    if (events->tail == NULL)
        events->head = event;
    else
        events->tail->next = event;
    events->tail = event;
}

static void read_input(HashMap *map, ProcessList *processes, EventList *events)
{
    char line[LINE_LEN];
    char tokens[MAX_TOKENS][TOKEN_LEN];
    int line_no = 0;
    int status;
    int count;

    printf("Enter processes, KILL and STATUS events (Ctrl+D to finish):\n");
    while ((status = read_line(line, LINE_LEN)) != 0) {
        line_no++;
        if (status < 0) {
            printf("Line %d ignored: line too long\n", line_no);
            continue;
        }
        count = split_tokens(line, tokens, MAX_TOKENS);
        if (count < 0) {
            printf("Line %d ignored: a word is too long\n", line_no);
            continue;
        }
        if (count == 0)
            continue;
        if (count <= 4 && strcasecmp(tokens[0], "KILL") == 0)
            add_event(events, EVENT_KILL, tokens, count, line_no);
        else if (count <= 4 && strcasecmp(tokens[0], "STATUS") == 0)
            add_event(events, EVENT_STATUS, tokens, count, line_no);
        else
            add_process(tokens, count, line_no, map, processes);
    }
}

static void check_events(HashMap *map, EventList *events)
{
    Event **link = &events->head;
    Event *event;

    events->tail = NULL;
    while (*link != NULL) {
        event = *link;
        if (map_find(map, event->id) == NULL) {
            printf("Event ignored: PID %d not found\n", event->id);
            *link = event->next;
            free(event);
        } else {
            events->tail = event;
            link = &event->next;
        }
    }
}

static void kill_process(Scheduler *scheduler, Pcb *process)
{
    if (process->state == STATE_RUNNING)
        scheduler->running = NULL;
    else if (process->state == STATE_READY)
        queue_remove(&scheduler->ready, process);
    else if (process->state == STATE_WAITING)
        queue_remove(&scheduler->waiting, process);

    process->io_left = 0;
    process->killed = true;
    process->finish_time = scheduler->clock;
    process->state = STATE_TERMINATED;
    queue_add(&scheduler->finished, process);
    printf("[t=%d] %s (%d) killed\n", scheduler->clock, process->name, process->pid);
}

static void show_status(const Scheduler *scheduler, const Pcb *process)
{
    printf("[t=%d] STATUS %s (%d): %s, cpu %d/%d, io left %d\n", scheduler->clock,
           process->name, process->pid, state_names[process->state], process->cpu_done,
           process->burst_time, process->io_left);
}

static void apply_events(Scheduler *scheduler, HashMap *map, EventList *events)
{
    Event *event;
    Pcb *process;

    for (event = events->head; event != NULL; event = event->next) {
        if (event->time != scheduler->clock)
            continue;
        process = map_find(map, event->id);
        if (process == NULL)
            continue;
        if (event->type == EVENT_STATUS)
            show_status(scheduler, process);
        else if (process->state != STATE_TERMINATED)
            kill_process(scheduler, process);
    }
}

static void pick_process(Scheduler *scheduler)
{
    if (scheduler->running != NULL)
        return;
    scheduler->running = queue_take(&scheduler->ready);
    if (scheduler->running == NULL)
        return;
    scheduler->running->state = STATE_RUNNING;
    printf("[t=%d] %s (%d) running\n", scheduler->clock,
           scheduler->running->name, scheduler->running->pid);
}

static void update_waiting(Scheduler *scheduler)
{
    Pcb *process;
    int count = scheduler->waiting.size;

    while (count > 0) {
        process = queue_take(&scheduler->waiting);
        process->io_left--;
        if (process->io_left == 0) {
            process->state = STATE_READY;
            queue_add(&scheduler->ready, process);
            printf("[t=%d] %s (%d) I/O done, back to ready\n",
                   scheduler->clock, process->name, process->pid);
        } else {
            queue_add(&scheduler->waiting, process);
        }
        count--;
    }
}

static void run_tick(Scheduler *scheduler)
{
    Pcb *current = scheduler->running;

    if (current != NULL)
        current->cpu_done++;
#ifndef FAST_MODE
    sleep(1);
#endif
    scheduler->clock++;
    update_waiting(scheduler);

    if (current == NULL)
        return;
    if (current->cpu_done == current->burst_time) {
        current->finish_time = scheduler->clock;
        current->state = STATE_TERMINATED;
        queue_add(&scheduler->finished, current);
        scheduler->running = NULL;
        printf("[t=%d] %s (%d) finished\n", scheduler->clock, current->name, current->pid);
    } else if (current->io_duration > 0 && current->cpu_done == current->io_start) {
        current->io_left = current->io_duration;
        current->state = STATE_WAITING;
        queue_add(&scheduler->waiting, current);
        scheduler->running = NULL;
        printf("[t=%d] %s (%d) started I/O\n", scheduler->clock, current->name, current->pid);
    }
}

static void run_scheduler(Scheduler *scheduler, HashMap *map, ProcessList *processes,
                          EventList *events)
{
    Pcb *process;
    int position;

    for (position = 0; position < processes->count; position++) {
        process = processes->items[position];
        process->state = STATE_READY;
        queue_add(&scheduler->ready, process);
    }

    while (scheduler->finished.size < processes->count) {
        apply_events(scheduler, map, events);
        if (scheduler->finished.size == processes->count)
            break;
        pick_process(scheduler);
        run_tick(scheduler);
    }
}

static void print_results(Scheduler *scheduler, ProcessList *processes)
{
    Pcb **sorted = calloc(processes->count, sizeof(Pcb *));
    Pcb *process;
    char status[32];
    int position;

    if (sorted == NULL)
        memory_error();
    while ((process = queue_take(&scheduler->finished)) != NULL)
        sorted[process->input_order] = process;

    printf("\n%-6s %-12s %-6s %-6s %-14s %-11s %-8s\n",
           "PID", "Name", "CPU", "IO", "Status", "Turnaround", "Waiting");
    for (position = 0; position < processes->count; position++) {
        process = sorted[position];
        if (process->killed) {
            snprintf(status, sizeof(status), "KILLED at %d", process->finish_time);
            printf("%-6d %-12s %-6d %-6d %-14s %-11s %-8s\n", process->pid, process->name,
                   process->burst_time, process->io_duration, status, "-", "-");
        } else {
            printf("%-6d %-12s %-6d %-6d %-14s %-11d %-8d\n", process->pid, process->name,
                   process->burst_time, process->io_duration, "OK", process->finish_time,
                   process->finish_time - process->burst_time);
        }
    }
    free(sorted);
}

static void free_events(EventList *events)
{
    Event *next;

    while (events->head != NULL) {
        next = events->head->next;
        free(events->head);
        events->head = next;
    }
}

int main(void)
{
    HashMap map = {0};
    ProcessList processes = {0};
    EventList events = {0};
    Scheduler scheduler = {0};
    int position;

    read_input(&map, &processes, &events);
    check_events(&map, &events);

    if (processes.count == 0) {
        printf("No valid processes to schedule.\n");
        free_events(&events);
        return 0;
    }

    printf("\nExecution timeline:\n");
    run_scheduler(&scheduler, &map, &processes, &events);
    print_results(&scheduler, &processes);

    free_events(&events);
    for (position = 0; position < processes.count; position++)
        free(processes.items[position]);
    free(processes.items);
    return 0;
}