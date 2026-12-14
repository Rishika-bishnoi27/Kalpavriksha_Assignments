#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Prime number chosen to reduce hash collisions and distribute keys evenly across buckets
#define HASH_TABLE_SIZE 2003
#define MAX_LEN 1024

typedef struct Node {
    int key;
    char* value;
    struct Node* prev;
    struct Node* next;
} Node;

typedef struct Entry {
    int key;
    Node* node;
    struct Entry* next;
} Entry;

typedef struct {
    Node* head;
    Node* tail;
} Queue;

typedef struct {
    int capacity;
    int size;
    Queue queue;
    Entry* table[HASH_TABLE_SIZE];
} LRUCache;

char* copyText(const char* text) {
    char* result = (char*)malloc(strlen(text) + 1);
    if (result == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    strcpy(result, text);
    return result;
}

Node* newNode(int key, const char* value) {
    Node* node = (Node*)malloc(sizeof(Node));
    if (node == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    node->key = key;
    node->value = value == NULL ? NULL : copyText(value);
    node->prev = NULL;
    node->next = NULL;
    return node;
}

void queueInit(Queue* queue) {
    queue->head = newNode(0, NULL);
    queue->tail = newNode(0, NULL);
    queue->head->next = queue->tail;
    queue->tail->prev = queue->head;
}

void queueAddFront(Queue* queue, Node* node) {
    node->next = queue->head->next;
    node->prev = queue->head;
    queue->head->next->prev = node;
    queue->head->next = node;
}

void queueRemoveNode(Node* node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
}

void queueMoveToFront(Queue* queue, Node* node) {
    queueRemoveNode(node);
    queueAddFront(queue, node);
}

Node* queueRemoveLast(Queue* queue) {
    if (queue->tail->prev == queue->head) return NULL;
    Node* last = queue->tail->prev;
    queueRemoveNode(last);
    return last;
}

void queueFree(Queue* queue) {
    Node* current = queue->head;
    while (current != NULL) {
        Node* following = current->next;
        free(current->value);
        free(current);
        current = following;
    }
}

unsigned int hashKey(int key) {
    return (unsigned int)key % HASH_TABLE_SIZE;
}

Node* tableFind(LRUCache* cache, int key) {
    Entry* current = cache->table[hashKey(key)];
    while (current != NULL) {
        if (current->key == key) return current->node;
        current = current->next;
    }
    return NULL;
}

void tableAdd(LRUCache* cache, int key, Node* node) {
    Entry* entry = (Entry*)malloc(sizeof(Entry));
    if (entry == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    unsigned int bucket = hashKey(key);
    entry->key = key;
    entry->node = node;
    entry->next = cache->table[bucket];
    cache->table[bucket] = entry;
}

void tableRemove(LRUCache* cache, int key) {
    unsigned int bucket = hashKey(key);
    Entry* current = cache->table[bucket];
    Entry* before = NULL;
    while (current != NULL) {
        if (current->key == key) {
            if (before == NULL) cache->table[bucket] = current->next;
            else before->next = current->next;
            free(current);
            return;
        }
        before = current;
        current = current->next;
    }
}

LRUCache* createCache(int capacity) {
    if (capacity < 1 || capacity > 1000) return NULL;
    LRUCache* cache = (LRUCache*)calloc(1, sizeof(LRUCache));
    if (cache == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(1);
    }
    cache->capacity = capacity;
    cache->size = 0;
    queueInit(&cache->queue);
    return cache;
}

void freeCache(LRUCache* cache) {
    if (cache == NULL) return;
    for (int bucket = 0; bucket < HASH_TABLE_SIZE; bucket++) {
        Entry* current = cache->table[bucket];
        while (current != NULL) {
            Entry* following = current->next;
            free(current);
            current = following;
        }
    }
    queueFree(&cache->queue);
    free(cache);
}

const char* get(LRUCache* cache, int key) {
    if (cache == NULL) return "NULL";
    Node* node = tableFind(cache, key);
    if (node == NULL) return "NULL";
    queueMoveToFront(&cache->queue, node);
    return node->value;
}

void put(LRUCache* cache, int key, const char* value) {
    if (cache == NULL) return;
    Node* node = tableFind(cache, key);
    if (node != NULL) {
        char* fresh = copyText(value);
        free(node->value);
        node->value = fresh;
        queueMoveToFront(&cache->queue, node);
        return;
    }
    if (cache->size == cache->capacity) {
        Node* last = queueRemoveLast(&cache->queue);
        if (last != NULL) {
            tableRemove(cache, last->key);
            free(last->value);
            free(last);
            cache->size--;
        }
    }
    node = newNode(key, value);
    queueAddFront(&cache->queue, node);
    tableAdd(cache, key, node);
    cache->size++;
}

void skipLine(void) {
    int letter;
    while ((letter = getchar()) != '\n' && letter != EOF) {
    }
}

int main(void) {
    LRUCache* cache = NULL;
    char command[32];
    char value[MAX_LEN];
    int key, capacity;

    while (scanf("%31s", command) == 1) {
        if (strcmp(command, "exit") == 0) break;

        if (strcmp(command, "createCache") == 0) {
            if (scanf("%d", &capacity) != 1) {
                skipLine();
                continue;
            }
            if (capacity < 1 || capacity > 1000) {
                fprintf(stderr, "Invalid capacity: %d (must be between 1 and 1000)\n", capacity);
                skipLine();
                continue;
            }
            freeCache(cache);
            cache = createCache(capacity);
        }
        else if (strcmp(command, "put") == 0) {
            if (scanf("%d %1023s", &key, value) != 2) {
                skipLine();
                continue;
            }
            if (cache != NULL) put(cache, key, value);
        }
        else if (strcmp(command, "get") == 0) {
            if (scanf("%d", &key) != 1) {
                skipLine();
                continue;
            }
            if (cache == NULL) printf("NULL\n");
            else printf("%s\n", get(cache, key));
        }
        else {
            fprintf(stderr, "Unknown command: %s\n", command);
            skipLine();
        }
    }

    freeCache(cache);
    return 0;
}