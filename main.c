#include <stdio.h>
#include <windows.h>
#include <string.h>
#include <limits.h>

#define MAX 10
#define MAX_BURST 1000
#define MAX_ARRIVAL 10000
#define MAX_SEGMENTS 10020
#define QUANTUM 2

typedef struct
{
    int pid;
    int start;
    int end;
} Segment;

typedef struct
{
    Segment items[MAX_SEGMENTS];
    int count;
} GanttChart;

typedef struct
{
    int n;
    int arrival[MAX];
    int burst[MAX];

    double avgWaiting[3];
    double avgTurnaround[3];

} SchedulerData;

CRITICAL_SECTION outputLock;


// ========================================
// GANTT CHART HELPER
// ========================================

void addSegment(GanttChart *chart, int pid,
                int start, int end)
{
    if (end <= start)
        return;

    // Merge consecutive CPU idle periods
    if (pid == -1 && chart->count > 0)
    {
        Segment *last = &chart->items[chart->count - 1];

        if (last->pid == -1 && last->end == start)
        {
            last->end = end;
            return;
        }
    }

    if (chart->count < MAX_SEGMENTS)
    {
        chart->items[chart->count].pid = pid;
        chart->items[chart->count].start = start;
        chart->items[chart->count].end = end;

        chart->count++;
    }
}


void printGantt(GanttChart *chart)
{
    if (chart->count == 0)
    {
        printf("No execution segments.\n");
        return;
    }

    printf("%d", chart->items[0].start);

    for (int i = 0; i < chart->count; i++)
    {
        if (chart->items[i].pid == -1)
        {
            printf(" -- IDLE -- %d",
                   chart->items[i].end);
        }
        else
        {
            printf(" -- P%d -- %d",
                   chart->items[i].pid,
                   chart->items[i].end);
        }
    }

    printf("\n");
}


// ========================================
// COMMON RESULTS DISPLAY
// ========================================

void displayResults(
    const char *name,
    int index,
    SchedulerData *data,
    int completion[],
    int waiting[],
    int turnaround[],
    GanttChart *chart)
{
    double totalWaiting = 0;
    double totalTurnaround = 0;

    for (int i = 0; i < data->n; i++)
    {
        totalWaiting += waiting[i];
        totalTurnaround += turnaround[i];
    }

    data->avgWaiting[index] =
        totalWaiting / data->n;

    data->avgTurnaround[index] =
        totalTurnaround / data->n;

    EnterCriticalSection(&outputLock);

    printf("\n====================================\n");
    printf("       %s RESULTS\n", name);
    printf("====================================\n");

    printf("\nGANTT CHART:\n");
    printGantt(chart);

    printf("\nPID\tARR\tBURST\tWAIT\tTURNAROUND\n");

    for (int i = 0; i < data->n; i++)
    {
        printf("P%d\t%d\t%d\t%d\t%d\n",
               i + 1,
               data->arrival[i],
               data->burst[i],
               waiting[i],
               turnaround[i]);
    }

    printf("\nAverage Waiting Time: %.2f",
           data->avgWaiting[index]);

    printf("\nAverage Turnaround Time: %.2f\n",
           data->avgTurnaround[index]);

    LeaveCriticalSection(&outputLock);
}


// ========================================
// THREAD 1: FCFS
// ========================================

DWORD WINAPI fcfsThread(LPVOID param)
{
    SchedulerData *data = (SchedulerData *)param;

    int order[MAX];
    int completion[MAX];
    int waiting[MAX];
    int turnaround[MAX];

    GanttChart chart = {0};

    int time = 0;

    for (int i = 0; i < data->n; i++)
        order[i] = i;

    // Sort by arrival time (stable for equal arrivals)
    for (int i = 0; i < data->n - 1; i++)
    {
        for (int j = 0; j < data->n - i - 1; j++)
        {
            if (data->arrival[order[j]] >
                data->arrival[order[j + 1]])
            {
                int temp = order[j];
                order[j] = order[j + 1];
                order[j + 1] = temp;
            }
        }
    }

    for (int i = 0; i < data->n; i++)
    {
        int p = order[i];

        if (time < data->arrival[p])
        {
            addSegment(&chart, -1,
                       time, data->arrival[p]);

            time = data->arrival[p];
        }

        int start = time;

        time += data->burst[p];

        addSegment(&chart, p + 1, start, time);

        completion[p] = time;

        turnaround[p] =
            completion[p] - data->arrival[p];

        waiting[p] =
            turnaround[p] - data->burst[p];
    }

    displayResults("FCFS", 0, data,
                   completion, waiting,
                   turnaround, &chart);

    return 0;
}


// ========================================
// THREAD 2: SJF (NON-PREEMPTIVE)
// ========================================

DWORD WINAPI sjfThread(LPVOID param)
{
    SchedulerData *data = (SchedulerData *)param;

    int done[MAX] = {0};
    int completion[MAX];
    int waiting[MAX];
    int turnaround[MAX];

    GanttChart chart = {0};

    int time = 0;
    int finished = 0;

    while (finished < data->n)
    {
        int best = -1;

        // Find shortest arrived process
        for (int i = 0; i < data->n; i++)
        {
            if (!done[i] && data->arrival[i] <= time)
            {
                if (best == -1 ||
                    data->burst[i] < data->burst[best] ||
                    (data->burst[i] == data->burst[best] &&
                     data->arrival[i] < data->arrival[best]))
                {
                    best = i;
                }
            }
        }

        // CPU is idle if no process has arrived
        if (best == -1)
        {
            int nextArrival = INT_MAX;

            for (int i = 0; i < data->n; i++)
            {
                if (!done[i] &&
                    data->arrival[i] < nextArrival)
                {
                    nextArrival = data->arrival[i];
                }
            }

            addSegment(&chart, -1, time, nextArrival);

            time = nextArrival;

            continue;
        }

        int start = time;

        time += data->burst[best];

        addSegment(&chart, best + 1, start, time);

        completion[best] = time;

        turnaround[best] =
            completion[best] - data->arrival[best];

        waiting[best] =
            turnaround[best] - data->burst[best];

        done[best] = 1;

        finished++;
    }

    displayResults("SJF", 1, data,
                   completion, waiting,
                   turnaround, &chart);

    return 0;
}


// ========================================
// THREAD 3: ROUND ROBIN
// ========================================

void enqueue(int queue[], int *tail,
             int *count, int process)
{
    queue[*tail] = process;

    *tail = (*tail + 1) % (MAX + 1);

    (*count)++;
}

int dequeue(int queue[], int *head, int *count)
{
    int process = queue[*head];

    *head = (*head + 1) % (MAX + 1);

    (*count)--;

    return process;
}


DWORD WINAPI rrThread(LPVOID param)
{
    SchedulerData *data = (SchedulerData *)param;

    int remaining[MAX];
    int completion[MAX] = {0};
    int waiting[MAX];
    int turnaround[MAX];

    int queue[MAX + 1];

    int inQueue[MAX] = {0};

    int head = 0;
    int tail = 0;
    int count = 0;

    int time = 0;
    int finished = 0;

    GanttChart chart = {0};

    for (int i = 0; i < data->n; i++)
        remaining[i] = data->burst[i];

    while (finished < data->n)
    {
        // Add all newly arrived processes
        for (int i = 0; i < data->n; i++)
        {
            if (remaining[i] > 0 &&
                !inQueue[i] &&
                data->arrival[i] <= time)
            {
                enqueue(queue, &tail, &count, i);

                inQueue[i] = 1;
            }
        }

        // If queue is empty, advance to next arrival
        if (count == 0)
        {
            int nextArrival = INT_MAX;

            for (int i = 0; i < data->n; i++)
            {
                if (remaining[i] > 0 &&
                    data->arrival[i] < nextArrival)
                {
                    nextArrival = data->arrival[i];
                }
            }

            if (nextArrival == INT_MAX)
                break;

            addSegment(&chart, -1, time, nextArrival);

            time = nextArrival;

            for (int i = 0; i < data->n; i++)
            {
                if (remaining[i] > 0 &&
                    !inQueue[i] &&
                    data->arrival[i] <= time)
                {
                    enqueue(queue, &tail, &count, i);

                    inQueue[i] = 1;
                }
            }
        }

        // Get next process from ready queue
        int p = dequeue(queue, &head, &count);

        inQueue[p] = 0;

        int execution;

        if (remaining[p] > QUANTUM)
            execution = QUANTUM;
        else
            execution = remaining[p];

        int start = time;

        time += execution;

        remaining[p] -= execution;

        addSegment(&chart, p + 1, start, time);

        // Add processes that arrived during execution
        // before re-adding the unfinished current process
        for (int i = 0; i < data->n; i++)
        {
            if (i != p &&
                remaining[i] > 0 &&
                !inQueue[i] &&
                data->arrival[i] <= time)
            {
                enqueue(queue, &tail, &count, i);

                inQueue[i] = 1;
            }
        }

        if (remaining[p] > 0)
        {
            enqueue(queue, &tail, &count, p);

            inQueue[p] = 1;
        }
        else
        {
            completion[p] = time;

            finished++;
        }
    }

    for (int i = 0; i < data->n; i++)
    {
        turnaround[i] =
            completion[i] - data->arrival[i];

        waiting[i] =
            turnaround[i] - data->burst[i];
    }

    displayResults("ROUND ROBIN", 2, data,
                   completion, waiting,
                   turnaround, &chart);

    return 0;
}


// ========================================
// MAIN FUNCTION
// ========================================

int main(int argc, char *argv[])
{
    // CHILD PROCESS
    if (argc > 1 && strcmp(argv[1], "worker") == 0)
    {
        SchedulerData data = {0};

        printf("\n========== CHILD PROCESS ==========\n");

        printf("Child PID: %lu\n",
               GetCurrentProcessId());

        printf("\nEnter number of processes (1-10): ");

        if (scanf("%d", &data.n) != 1 ||
            data.n < 1 || data.n > MAX)
        {
            printf("Invalid process count!\n");
            return 1;
        }

        printf("\nEnter arrival and burst times:\n");

        for (int i = 0; i < data.n; i++)
        {
            printf("\nProcess P%d\n", i + 1);

            printf("Arrival Time: ");

            if (scanf("%d", &data.arrival[i]) != 1 ||
                data.arrival[i] < 0 ||
                data.arrival[i] > MAX_ARRIVAL)
            {
                printf("Invalid arrival time!\n");
                return 1;
            }

            printf("Burst Time: ");

            if (scanf("%d", &data.burst[i]) != 1 ||
                data.burst[i] < 1 ||
                data.burst[i] > MAX_BURST)
            {
                printf("Invalid burst time!\n");
                return 1;
            }
        }

        InitializeCriticalSection(&outputLock);

        HANDLE threads[3] = {NULL, NULL, NULL};

        printf("\nCreating scheduling threads...\n");

        threads[0] = CreateThread(
            NULL, 0, fcfsThread, &data, 0, NULL);

        threads[1] = CreateThread(
            NULL, 0, sjfThread, &data, 0, NULL);

        threads[2] = CreateThread(
            NULL, 0, rrThread, &data, 0, NULL);

        int failed = 0;

        for (int i = 0; i < 3; i++)
        {
            if (threads[i] == NULL)
            {
                failed = 1;
                break;
            }
        }

        if (failed)
        {
            printf("Thread creation failed!\n");

            for (int i = 0; i < 3; i++)
            {
                if (threads[i] != NULL)
                {
                    WaitForSingleObject(
                        threads[i], INFINITE);

                    CloseHandle(threads[i]);
                }
            }

            DeleteCriticalSection(&outputLock);

            return 1;
        }

        printf("All three threads created successfully!\n");

        WaitForMultipleObjects(
            3, threads, TRUE, INFINITE);

        for (int i = 0; i < 3; i++)
            CloseHandle(threads[i]);

        printf("\n========== COMPARISON ==========\n");

        printf("\nAlgorithm\tAvg Waiting\tAvg Turnaround\n");

        char *names[3] = {
            "FCFS", "SJF", "Round Robin"
        };

        int best = 0;

        for (int i = 0; i < 3; i++)
        {
            printf("%-15s\t%.2f\t\t%.2f\n",
                   names[i],
                   data.avgWaiting[i],
                   data.avgTurnaround[i]);

            if (data.avgWaiting[i] <
                data.avgWaiting[best])
            {
                best = i;
            }
        }

        printf("\nBest algorithm: %s\n", names[best]);

        printf("Lowest average waiting time: %.2f\n",
               data.avgWaiting[best]);

        printf("\nAll scheduling threads completed!\n");

        DeleteCriticalSection(&outputLock);

        return 0;
    }


    // PARENT PROCESS
    printf("====================================\n");
    printf("       CPU SCHEDULING SIMULATOR\n");
    printf("====================================\n");

    printf("\n[Parent] Main process started.\n");
    printf("[Parent] Creating child process...\n");

    char exePath[MAX_PATH];
    char commandLine[MAX_PATH + 20];

    DWORD length = GetModuleFileNameA(
        NULL, exePath, MAX_PATH);

    if (length == 0 || length >= MAX_PATH)
    {
        printf("Cannot find executable path.\n");
        return 1;
    }

    snprintf(commandLine, sizeof(commandLine),
             "\"%s\" worker", exePath);

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;

    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));

    si.cb = sizeof(si);

    if (!CreateProcessA(
        NULL, commandLine, NULL, NULL,
        TRUE, 0, NULL, NULL, &si, &pi))
    {
        printf("Process creation failed: %lu\n",
               GetLastError());

        return 1;
    }

    printf("[Parent] Child PID: %lu\n", pi.dwProcessId);

    WaitForSingleObject(pi.hProcess, INFINITE);

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    printf("\n[Parent] Child process completed.\n");

    return 0;
}
