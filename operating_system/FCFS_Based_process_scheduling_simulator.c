#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include <windows.h>

// macros

#define READY 1
#define RUNNING 2
#define WAITING 3
#define TERMINATED 4

#define HASH_SIZE 100

#define MAX_PROCESSES 500

struct PCB{
    int pid;
    char name[50];

    // cpu
    int total_burst;
    int remaining_burst;
    int executed_time;

    // i/o
    int io_start;
    int io_duration;
    int io_remaining;
    int io_consumed;
    int io_started;

    // process
    int state;
    int completion_time;

};


struct Node {
    struct PCB *process;
    struct Node *next;
};

struct Queue {
    struct Node *front;
    struct Node *rear;
    int size;
};


struct HashNode
{
    int pid;
    struct PCB *process;
    struct HashNode *next;
};

struct HashMap
{
    struct HashNode *table[HASH_SIZE];
};

// create process 

struct PCB *createProcess(char name[] , int pid , int burst , int io_start , int io_duration){
    struct PCB *p = malloc(sizeof(struct PCB));

    if(p == NULL){
        printf("Memory allocation failed.\n");
        return NULL;
    }

    if(strlen(name) == 0 ||
    strlen(name) >= sizeof(p->name) ||
    pid <= 0 ||
    burst <= 0 ||
    io_start < 0 ||
    io_duration < 0)
    {
        printf("Invalid process details.\n");
        free(p);
        return NULL;
    }

    if(io_duration > 0 &&
    (io_start == 0 || io_start >= burst))
    {
        printf("Invalid I/O details.\n");
        free(p);
        return NULL;
    }

    strcpy(p->name , name);
    p->pid = pid;

    p->total_burst = burst;
    p->remaining_burst = burst;
    p->executed_time = 0;

    p->io_start = io_start;
    p->io_duration = io_duration;
    p->io_remaining = io_duration;
    p->io_consumed = 0;
    p->io_started = 0;

    p->state = READY;
    p->completion_time = -1;

    return p;
}



struct Queue* createQueue()
{
    struct Queue *q = malloc(sizeof(struct Queue));

    if(q == NULL)
    {
        printf("Queue memory allocation failed.\n");
        return NULL;
    }

    q->front = NULL;
    q->rear = NULL;
    q->size = 0;

    return q;
}

int isEmpty(struct Queue *q)
{
    if(q == NULL || q->front == NULL)
    {
        return 1;
    }

    return 0;
}

int enqueue(struct Queue *q, struct PCB *p)
{
    if(q == NULL || p == NULL)
    {
        return 0;
    }

    struct Node *newNode = malloc(sizeof(struct Node));

    if(newNode == NULL)
    {
        printf("Node memory allocation failed.\n");
        return 0;
    }

    newNode->process = p;
    newNode->next = NULL;

    if(isEmpty(q))
    {
        q->front = newNode;
        q->rear = newNode;
    }
    else
    {
        q->rear->next = newNode;
        q->rear = newNode;
    }

    q->size++;

    return 1;
}

struct PCB* dequeue(struct Queue *q)
{
    if(isEmpty(q))
    {
        printf("Queue is empty.\n");
        return NULL;
    }

    struct Node *temp = q->front;
    struct PCB *p = temp->process;

    q->front = q->front->next;

    if(q->front == NULL)
    {
        q->rear = NULL;
    }

    free(temp);
    q->size--;

    return p;
}

void displayQueue(struct Queue *q)
{
    if(isEmpty(q))
    {
        printf("Queue is empty.\n");
        return;
    }

    struct Node *temp = q->front;

    printf("\nPID\tProcess Name\n");

    while(temp != NULL)
    {
        printf("%d\t%s\n",
               temp->process->pid,
               temp->process->name);

        temp = temp->next;
    }
}



int hashFunction(int pid)
{
    return pid % HASH_SIZE;
}


struct HashMap* createHashMap()
{
    struct HashMap *map = malloc(sizeof(struct HashMap));

    if(map == NULL)
    {
        printf("HashMap memory allocation failed.\n");
        return NULL;
    }

    for(int i = 0; i < HASH_SIZE; i++)
    {
        map->table[i] = NULL;
    }

    return map;
}


int insertProcess(struct HashMap *map, struct PCB *p)
{
    if(map == NULL || p == NULL)
    {
        return 0;
    }

    int index = hashFunction(p->pid);

    struct HashNode *temp = map->table[index];

    while(temp != NULL)
    {
        if(temp->pid == p->pid)
        {
            printf("Duplicate PID not allowed.\n");
            return 0;
        }

        temp = temp->next;
    }

    struct HashNode *newNode = malloc(sizeof(struct HashNode));

    if(newNode == NULL)
    {
        printf("HashNode memory allocation failed.\n");
        return 0;
    }

    newNode->pid = p->pid;
    newNode->process = p;

    newNode->next = map->table[index];
    map->table[index] = newNode;

    return 1;
}


struct PCB* searchProcess(struct HashMap *map, int pid)
{
    if(map == NULL)
    {
        return NULL;
    }

    int index = hashFunction(pid);

    struct HashNode *temp = map->table[index];

    while(temp != NULL)
    {
        if(temp->pid == pid)
        {
            return temp->process;
        }

        temp = temp->next;
    }

    return NULL;
}



int deleteProcess(struct HashMap *map, int pid)
{
    if(map == NULL)
    {
        return 0;
    }

    int index = hashFunction(pid);

    struct HashNode *temp = map->table[index];
    struct HashNode *previous = NULL;

    while(temp != NULL)
    {
        if(temp->pid == pid)
        {
            if(previous == NULL)
            {
                map->table[index] = temp->next;
            }
            else
            {
                previous->next = temp->next;
            }

            free(temp);
            return 1;
        }

        previous = temp;
        temp = temp->next;
    }

    return 0;
}


int registerProcess(
    struct HashMap *map,
    struct Queue *readyQueue,
    char name[],
    int pid,
    int burst,
    int io_start,
    int io_duration)
{
    if(searchProcess(map, pid) != NULL)
    {
        printf("PID already exists.\n");
        return 0;
    }

    struct PCB *p = createProcess(
        name, pid, burst, io_start, io_duration
    );

    if(p == NULL)
    {
        return 0;
    }

    if(insertProcess(map, p) == 0)
    {
        free(p);
        return 0;
    }

    if(enqueue(readyQueue, p) == 0)
    {
        deleteProcess(map, pid);
        free(p);
        return 0;
    }

    printf("Process %s registered successfully.\n", name);

    return 1;
}



struct PCB* executeCPUTick(
    struct Queue *readyQueue,
    struct Queue *waitingQueue,
    struct Queue *terminatedQueue,
    struct PCB *running,
    int system_time)
{
    
    if(running != NULL && running->remaining_burst == 0)
    {
        if(enqueue(terminatedQueue, running))
        {
            printf("%s completed.\n", running->name);
            running = NULL;
        }

        return running;
    }


    if(running != NULL &&
       running->io_started == 1 &&
       running->state == RUNNING &&
       running->executed_time == running->io_start)
    {
        if(enqueue(waitingQueue, running))
        {
            running->state = WAITING;
            printf("%s moved to Waiting Queue.\n", running->name);
            running = NULL;
        }

        return running;
    }


    if(running == NULL)
    {
        running = dequeue(readyQueue);

        if(running == NULL)
        {
            printf("CPU is idle.\n");
            return NULL;
        }

        running->state = RUNNING;

        printf("Process %s started.\n", running->name);
    }

    running->remaining_burst--;
    running->executed_time++;

    printf("Time %d: %s executing.\n",
           system_time, running->name);

 
    if(running->remaining_burst == 0)
    {
        running->state = TERMINATED;
        running->completion_time = system_time + 1;

        if(enqueue(terminatedQueue, running))
        {
            printf("%s completed.\n", running->name);
            running = NULL;
        }
    }
  
    else if(running->io_started == 0 &&
            running->io_duration > 0 &&
            running->executed_time == running->io_start)
    {
        running->io_started = 1;

        if(enqueue(waitingQueue, running))
        {
            running->state = WAITING;
            printf("%s moved to Waiting Queue.\n",
                   running->name);
            running = NULL;
        }
    }

    return running;
}



struct PCB* removeFromQueue(struct Queue *q, int pid)
{
    if(q == NULL)
    {
        return NULL;
    }

    struct Node *temp = q->front;
    struct Node *previous = NULL;

    while(temp != NULL)
    {
        if(temp->process->pid == pid)
        {
            if(previous == NULL)
            {
                q->front = temp->next;
            }
            else
            {
                previous->next = temp->next;
            }

            if(temp == q->rear)
            {
                q->rear = previous;
            }

            struct PCB *p = temp->process;

            free(temp);
            q->size--;

            return p;
        }

        previous = temp;
        temp = temp->next;
    }

    return NULL;
}


struct KillEvent
{
    int pid;
    int kill_time;
    int processed;
};


void applyKillEvents(
    struct KillEvent events[],
    int eventCount,
    int system_time,
    struct HashMap *map,
    struct Queue *readyQueue,
    struct Queue *waitingQueue,
    struct Queue *terminatedQueue,
    struct PCB **running)
{
    for(int i = 0; i < eventCount; i++)
    {
        if(events[i].processed == 0 &&
           events[i].kill_time == system_time)
        {
            events[i].processed = 1;

            int pid = events[i].pid;

            struct PCB *p = searchProcess(map, pid);

            if(p == NULL || p->state == TERMINATED)
            {
                printf("Kill event ignored for PID %d.\n", pid);
                continue;
            }

            if(*running != NULL && (*running)->pid == pid)
            {
                *running = NULL;
            }
            else
            {
                p = removeFromQueue(readyQueue, pid);

                if(p == NULL)
                {
                    p = removeFromQueue(waitingQueue, pid);
                }
            }

            p = searchProcess(map, pid);

            if(p != NULL && p->state != TERMINATED)
            {
                p->state = TERMINATED;
                p->completion_time = system_time;

                if(enqueue(terminatedQueue, p))
                {
                    printf("PID %d killed at time %d.\n",
                           pid, system_time);
                }
            }
        }
    }
}



void displayFinalReport(struct Queue *terminatedQueue)
{
    printf("\n");
    printf("=============== FINAL PROCESS REPORT ===============\n");

    printf("%-8s %-12s %-10s %-10s %-12s %-12s\n",
           "PID",
           "Name",
           "CPU Time",
           "IO Time",
           "Turnaround",
           "Waiting");

    struct Node *temp = terminatedQueue->front;

    while(temp != NULL)
    {
        struct PCB *p = temp->process;

        int turnaround = p->completion_time;
        int waiting = turnaround -
                      p->executed_time -
                      p->io_consumed;

        printf("%-8d %-12s %-10d %-10d %-12d %-12d\n",
               p->pid,
               p->name,
               p->executed_time,
               p->io_consumed,
               turnaround,
               waiting);

        temp = temp->next;
    }

    printf("====================================================\n");
}



void destroyQueue(struct Queue *q)
{
    if(q == NULL)
    {
        return;
    }

    struct Node *temp = q->front;

    while(temp != NULL)
    {
        struct Node *nextNode = temp->next;

        free(temp);
        temp = nextNode;
    }

    free(q);
}


void destroyHashMap(struct HashMap *map)
{
    if(map == NULL)
    {
        return;
    }

    for(int i = 0; i < HASH_SIZE; i++)
    {
        struct HashNode *temp = map->table[i];

        while(temp != NULL)
        {
            struct HashNode *nextNode = temp->next;

            free(temp->process);
            free(temp);

            temp = nextNode;
        }
    }

    free(map);
}


int readProcessInput(
    struct HashMap *map,
    struct Queue *readyQueue)
{
    char line[150];
    char name[50];
    char extra;

    int pid;
    int burst;
    int io_start;
    int io_duration;

    while(1)
    {
        printf("\nEnter process details: ");

        if(fgets(line, sizeof(line), stdin) == NULL)
        {
            return 0;
        }

        int result = sscanf(
            line,
            " %49s %d %d %d %d %c",
            name,
            &pid,
            &burst,
            &io_start,
            &io_duration,
            &extra
        );

        if(result != 5)
        {
            printf("Invalid format. Try again.\n");
            continue;
        }

        if(burst <= 0 ||
           pid <= 0 ||
           io_start < 0 ||
           io_start >= burst ||
           io_duration < 0)
        {
            if(io_duration == 0 &&
               io_start == 0 &&
               burst > 0 &&
               pid > 0)
            {
                // Valid process without I/O
            }
            else
            {
                printf("Invalid process details. Try again.\n");
                continue;
            }
        }

        if(registerProcess(
            map,
            readyQueue,
            name,
            pid,
            burst,
            io_start,
            io_duration))
        {
            return 1;
        }

        printf("Process registration failed. Try again.\n");
    }
}


void updateIO(
    struct Queue *waitingQueue,
    struct Queue *readyQueue)
{
    int count = waitingQueue->size;

    for(int i = 0; i < count; i++)
    {
        struct PCB *p = dequeue(waitingQueue);

        if(p == NULL)
        {
            break;
        }

        if(p->io_remaining == 0)
        {
            if(enqueue(readyQueue, p))
            {
                p->state = READY;

                printf("%s completed I/O and returned to Ready Queue.\n",
                       p->name);
            }
            else
            {
                enqueue(waitingQueue, p);
            }

            continue;
        }

        p->io_remaining--;
        p->io_consumed++;

        if(enqueue(waitingQueue, p) == 0)
        {
            printf("Unable to reinsert process into Waiting Queue.\n");
            return;
        }
    }
}


int inputProcesses(
    struct HashMap *map,
    struct Queue *readyQueue )
    {
    int totalProcesses;

    printf("Enter number of processes: ");
    if(scanf("%d", &totalProcesses) != 1){
        printf("Invalid input.\n");
        return 0;
    }

    if(totalProcesses <= 0 || totalProcesses > MAX_PROCESSES)
    {
        printf("Invalid number of processes.\n");
        return 0;
    }

    for(int i = 0; i < totalProcesses; i++)
    {
        char name[50];
        int pid, burst, io_start, io_duration;

        printf("\nEnter details of Process %d\n", i + 1);
        printf("Name PID BurstTime IOStart IODuration: ");

        if(scanf("%49s %d %d %d %d",
                 name, &pid, &burst, &io_start, &io_duration) != 5)
        {
            printf("Invalid input.\n");
            return 0;
        }

        if(registerProcess( map, readyQueue ,name, pid, burst, io_start,
                           io_duration ) == 0)
        {
            printf("Registration failed. Please retry this process.\n");
            i--;
        }
    }

    return totalProcesses;
}


// kill events input
int inputKillEvents(struct KillEvent events[])
{
    int count;

    printf("\nEnter number of kill events: ");
    if(scanf("%d", &count) != 1)
    {
        printf("Invalid input.\n");
        return 0;
    }

    if(count < 0 || count > MAX_PROCESSES)
    {
        printf("Invalid number of kill events.\n");
        return 0;
    }

    for(int i = 0; i < count; i++)
    {
        printf("Enter PID and kill time: ");

        if(scanf("%d %d",
                 &events[i].pid,
                 &events[i].kill_time) != 2)
        {
            printf("Invalid kill event.\n");
            return 0;
        }

        if(events[i].pid <= 0 || events[i].kill_time < 0)
        {
            printf("Invalid PID or kill time.\n");
            return 0;
        }

        events[i].processed = 0;
    }

    return count;
}


// run fcfs schedular
void runScheduler(
    int totalProcesses,
    int eventCount,
    struct KillEvent events[],
    struct HashMap *map,
    struct Queue *readyQueue,
    struct Queue *waitingQueue,
    struct Queue *terminatedQueue
)
{
    int system_time = 0;
    struct PCB *running = NULL;

    while(terminatedQueue->size < totalProcesses)
    {
        printf("\n========== SYSTEM TIME: %d ==========\n",
               system_time);

        // apply kill events
        applyKillEvents(
            events, eventCount, system_time,
            map, readyQueue, waitingQueue,
            terminatedQueue, &running
        );

        // update i/o opearations
        updateIO(waitingQueue, readyQueue);

        if(running == NULL &&
           isEmpty(readyQueue) &&
           isEmpty(waitingQueue) &&
           terminatedQueue->size < totalProcesses)
        {
            printf("Scheduler error: processes are stuck.\n");
            break;
        }

        // execute cpu
        if(running != NULL || !isEmpty(readyQueue))
        {
            running = executeCPUTick(
                readyQueue,
                waitingQueue,
                terminatedQueue,
                running,
                system_time
            );
        }
        else
        {
            printf("CPU is idle at time %d.\n", system_time);
        }

        // increase clock
        system_time++;

        Sleep(1000);
    }

    printf("\nAll processes have terminated.\n");
}


// main function
int main()
{
    struct HashMap *map = createHashMap();

    struct Queue *readyQueue = createQueue();
    struct Queue *waitingQueue = createQueue();
    struct Queue *terminatedQueue = createQueue();

    struct KillEvent events[MAX_PROCESSES];

    int totalProcesses = 0;
    int eventCount = 0;

    if(map == NULL ||
       readyQueue == NULL ||
       waitingQueue == NULL ||
       terminatedQueue == NULL)
    {
        printf("Memory allocation failed.\n");
        return 1;
    }

    // register process
    totalProcesses = inputProcesses(map, readyQueue);

    if(totalProcesses == 0)
    {
        printf("No processes registered. Exiting.\n");
        return 1;
    }

    // kill events
    eventCount = inputKillEvents(events);

    // start schedular
    runScheduler(
        totalProcesses,
        eventCount,
        events,
        map,
        readyQueue,
        waitingQueue,
        terminatedQueue
    );

    //display final report
    displayFinalReport(terminatedQueue);

    // Free allocated memory
    destroyQueue(readyQueue);
    destroyQueue(waitingQueue);
    destroyQueue(terminatedQueue);
    destroyHashMap(map);

    return 0;
}