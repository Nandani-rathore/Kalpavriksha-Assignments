#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<limits.h>

#define MAX_HASH_TABLE_SIZE 1000


struct Node {
    int key;
    char *data;
    struct Node *prev;
    struct Node *next;
};

struct Hash{
    int key;
    struct Node *node;
    struct Hash *next;
};


struct  Cache{
    int capacity;
    int size;

    struct Node *head;
    struct Node *tail;

    struct Hash **buckets;
};


struct Cache *createCache(int capacity);
int hashFunction(int key);
struct Node *searchHash(struct Cache *cache, int key);
int insertHash(struct Cache *cache, int key, struct Node *node);
void deleteHash(struct Cache *cache, int key);
void insertAtHead(struct Cache *cache, struct Node *node);
void removeNode(struct Cache *cache, struct Node *node);
void moveToHead(struct Cache *cache, struct Node *node);
char *get(struct Cache *cache, int key);
int put(struct Cache *cache, int key, char *data);

struct Cache *createCache(int capacity) {

    if (capacity < 1 || capacity > MAX_HASH_TABLE_SIZE) {
        printf("Invalid cache capacity.\n");
        return NULL;
    }
    struct Cache *cache = (struct Cache *)malloc(sizeof(struct Cache));

    if (cache == NULL) {
        printf("Memory allocation failed.\n");
        return NULL;
    }

    cache->capacity = capacity;
    cache->size = 0;

    cache->head = NULL;
    cache->tail = NULL;

    cache->buckets = (struct Hash **)calloc(
        MAX_HASH_TABLE_SIZE, sizeof(struct Hash *)
    );

    if (cache->buckets == NULL) {
        printf("Memory allocation failed.\n");
        free(cache);
        return NULL;
    }

    return cache;
}


int hashFunction(int key) {
    int index = key % MAX_HASH_TABLE_SIZE;

    if (index < 0) {
        index = index + MAX_HASH_TABLE_SIZE;
    }

    return index;
}


struct Node *searchHash(struct Cache *cache, int key) {
    int index = hashFunction(key);

    struct Hash *temp = cache->buckets[index];

    while (temp != NULL) {
        if (temp->key == key) {
            return temp->node;
        }

        temp = temp->next;
    }

    return NULL;
}


int insertHash(struct Cache *cache, int key, struct Node *node) {
    int index = hashFunction(key);

    struct Hash *newEntry = (struct Hash *)malloc(sizeof(struct Hash));

    if (newEntry == NULL) {
        printf("Memory allocation failed.\n");
        return 0;
    }

    newEntry->key = key;
    newEntry->node = node;

    newEntry->next = cache->buckets[index];
    cache->buckets[index] = newEntry;

    return 1;
}


void deleteHash(struct Cache *cache, int key) {
    int index = hashFunction(key);

    struct Hash *temp = cache->buckets[index];
    struct Hash *prev = NULL;

    while (temp != NULL) {
        if (temp->key == key) {

            if (prev == NULL) {
                cache->buckets[index] = temp->next;
            }
            else {
                prev->next = temp->next;
            }

            free(temp);
            return;
        }

        prev = temp;
        temp = temp->next;
    }
}

void insertAtHead(struct Cache *cache, struct Node *node) {
    node->prev = NULL;
    node->next = cache->head;

    if (cache->head != NULL) {
        cache->head->prev = node;
    }

    cache->head = node;

    if (cache->tail == NULL) {
        cache->tail = node;
    }
}



void removeNode(struct Cache *cache, struct Node *node) {
    if (node->prev != NULL) {
        node->prev->next = node->next;
    }
    else {
        cache->head = node->next;
    }

    if (node->next != NULL) {
        node->next->prev = node->prev;
    }
    else {
        cache->tail = node->prev;
    }

    node->prev = NULL;
    node->next = NULL;
}


void moveToHead(struct Cache *cache, struct Node *node) {
    if (cache->head == node) {
        return;
    }

    removeNode(cache, node);
    insertAtHead(cache, node);
}



char *get(struct Cache *cache, int key) {
    if (cache == NULL) {
        return NULL;
    }

    struct Node *node = searchHash(cache, key);

    if (node == NULL) {
        return NULL;
    }

    moveToHead(cache, node);

    return node->data;
}


int put(struct Cache *cache, int key, char *data) {

    if (cache == NULL || data == NULL) {
        return 0;
    }

    int length = strlen(data) + 1;

    struct Node *node = searchHash(cache, key);

    if (node != NULL) {

        char *newData = (char *)malloc(length);

        if (newData == NULL) {
            printf("Memory allocation failed.\n");
            return 0;
        }

        strcpy(newData, data);

        free(node->data);
        node->data = newData;

        moveToHead(cache, node);

        return 1;
    }

    struct Node *newNode = (struct Node *)malloc(sizeof(struct Node));

    if (newNode == NULL) {
        printf("Memory allocation failed.\n");
        return 0;
    }

  
    newNode->data = (char *)malloc(length);

    if (newNode->data == NULL) {
        printf("Memory allocation failed.\n");
        free(newNode);
        return 0;
    }

    strcpy(newNode->data, data);

    newNode->key = key;
    newNode->prev = NULL;
    newNode->next = NULL;

    if (!insertHash(cache, key, newNode)) {
        free(newNode->data);
        free(newNode);
        return 0;
    }

    insertAtHead(cache, newNode);

    cache->size++;

    if (cache->size > cache->capacity) {

        struct Node *lruNode = cache->tail;

        deleteHash(cache, lruNode->key);
        removeNode(cache, lruNode);

        free(lruNode->data);
        free(lruNode);

        cache->size--;
    }

    return 1;
}



void destroyCache(struct Cache *cache) {
    if (cache == NULL) {
        return;
    }

    struct Node *temp = cache->head;

    while (temp != NULL) {
        struct Node *nextNode = temp->next;
        free(temp->data);
        free(temp);
        temp = nextNode;
    }

    for (int i = 0; i < MAX_HASH_TABLE_SIZE; i++) {
        struct Hash *entry = cache->buckets[i];

        while (entry != NULL) {
            struct Hash *nextEntry = entry->next;
            free(entry);
            entry = nextEntry;
        }
    }

    free(cache->buckets);
    free(cache);
}



char *readLine() {

    int capacity = 128;
    int length = 0;

    char *line = (char *)malloc(capacity);

    if (line == NULL) {
        return NULL;
    }

    int ch;

    while ((ch = getchar()) != EOF && ch != '\n') {

        if (length + 1 >= capacity) {

            if (capacity > INT_MAX / 2) {
                free(line);
                return NULL;
            }

            capacity = capacity * 2;

            char *temp = (char *)realloc(line, capacity);

            if (temp == NULL) {
                free(line);
                return NULL;
            }

            line = temp;
        }

        line[length] = (char)ch;
        length++;
    }

    if (ch == EOF && length == 0) {
        free(line);
        return NULL;
    }

    line[length] = '\0';

    return line;
}



void processCommands() {

    printf("--------------- LRU CACHE IMPLEMENTATION ---------------\n\n");

    struct Cache *cache = NULL;

    char *input;
    char *command;
    char *arg1;
    char *arg2;

    while ((input = readLine()) != NULL) {

        command = strtok(input, " \t\r");

        if (command == NULL) {
            free(input);
            continue;
        }

        if (strcmp(command, "createCache") == 0) {

            arg1 = strtok(NULL, " \t\r");

            if (arg1 != NULL) {

                char *end;
                long capacity = strtol(arg1, &end, 10);

                if (*end == '\0' && capacity >= INT_MIN &&
                    capacity <= INT_MAX) {

                    destroyCache(cache);
                    cache = createCache((int)capacity);
                }
            }
        }

        else if (strcmp(command, "put") == 0) {

            arg1 = strtok(NULL, " \t\r");
            arg2 = strtok(NULL, " \t\r");

            if (cache != NULL && arg1 != NULL && arg2 != NULL) {

                char *end;
                long key = strtol(arg1, &end, 10);

                if (*end == '\0' && key >= INT_MIN &&
                    key <= INT_MAX) {

                    put(cache, (int)key, arg2);
                }
            }
        }

        else if (strcmp(command, "get") == 0) {

            arg1 = strtok(NULL, " \t\r");

            if (arg1 != NULL) {

                char *end;
                long key = strtol(arg1, &end, 10);

                if (*end == '\0' && key >= INT_MIN &&
                    key <= INT_MAX) {

                    if (cache == NULL) {
                        printf("NULL\n");
                    }
                    else {
                        char *result = get(cache, (int)key);

                        if (result == NULL) {
                            printf("NULL\n");
                        }
                        else {
                            printf("%s\n", result);
                        }
                    }
                }
            }
        }

        else if (strcmp(command, "exit") == 0) {

            free(input);
            break;
        }

        free(input);
    }

    destroyCache(cache);
}




int main(){
    processCommands();
    return 0;
}



