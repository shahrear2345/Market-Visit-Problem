#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <pthread.h>
#include <semaphore.h>

#define MAX_CONCURRENT_VIEWERS 2   

typedef struct {
    int market_vase;
    int online_vase;
    int sold_by;
    pthread_mutex_t lock;   
    sem_t viewers;         
} shared_state_t;

shared_state_t *state;
int customers;

void init_shared_state();
void market_visit();
pid_t start_market_process();
void sync_inventory();
void online_search();
void* customer(void* arg);
void result(pid_t market_pid);

int main() {
    init_shared_state();
    market_visit();

    pid_t market_pid = start_market_process();

    sync_inventory();   
    online_search();    

    result(market_pid);

    return 0;
}

void init_shared_state() {
    srand(time(NULL)); 

    printf("Enter number of customers: ");
    scanf("%d", &customers);

    state = mmap(NULL, sizeof(shared_state_t), PROT_READ | PROT_WRITE,
                 MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (state == MAP_FAILED) {
        perror("mmap");
        exit(1);
    }

    state->market_vase = 1;
    state->online_vase = 1;
    state->sold_by = -1;

    pthread_mutexattr_t mattr;
    pthread_mutexattr_init(&mattr);
    pthread_mutexattr_setpshared(&mattr, PTHREAD_PROCESS_SHARED);
    pthread_mutex_init(&state->lock, &mattr);

    sem_init(&state->viewers, 1, MAX_CONCURRENT_VIEWERS); /* pshared = 1 */
}

void market_visit() {
    printf("\nAlice goes to market...\n");
    printf("She sees the vase but doesn't buy it\n");
}

pid_t start_market_process() {
    fflush(stdout); 
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        exit(1);
    }

    if (pid == 0) {
        srand(time(NULL) ^ getpid());
        usleep((rand() % 800) * 1000);

        pthread_mutex_lock(&state->lock);
        if (state->market_vase == 1 && rand() % 3 == 0) { /* ~1/3 chance */
            printf("[Market] A walk-in customer buys the vase in person!\n");
            state->market_vase = 0;
        } else {
            printf("[Market] No in-store sale this time.\n");
        }
        pthread_mutex_unlock(&state->lock);

        exit(0);
    }

    return pid; 
}

void sync_inventory() {
    pthread_mutex_lock(&state->lock);
    state->online_vase = state->market_vase;
    pthread_mutex_unlock(&state->lock);

    printf("Inventory synchronized between market and online (vase available: %d)\n",
           state->online_vase);
}

void online_search() {
    printf("\nAlice regrets and searches online...\n");

    pthread_t t[customers];
    int id[customers];

    for (int i = 0; i < customers; i++) {
        id[i] = i + 1;
        pthread_create(&t[i], NULL, customer, &id[i]);
    }
    for (int i = 0; i < customers; i++) {
        pthread_join(t[i], NULL);
    }
}

void* customer(void* arg) {
    int id = *(int*)arg;

    printf("Customer %d trying...\n", id);
    usleep((rand() % 1000) * 1000);

    sem_wait(&state->viewers);
    printf("Customer %d is viewing the listing...\n", id);
    usleep((rand() % 300) * 1000);
    sem_post(&state->viewers);

    pthread_mutex_lock(&state->lock);
    if (state->online_vase == 1) {
        printf("Customer %d bought the vase\n", id);
        state->online_vase = 0;
        state->market_vase = 0;
        state->sold_by = id;
    } else {
        printf("Customer %d failed\n", id);
    }
    pthread_mutex_unlock(&state->lock);

    return NULL;
}

void result(pid_t market_pid) {
    waitpid(market_pid, NULL, 0);

    printf("\n--- FINAL RESULT ---\n");
    if (state->sold_by != -1)
        printf("Vase sold online to Customer %d\n", state->sold_by);
    else if (state->market_vase == 0)
        printf("Vase was sold in-store before Alice could buy it online\n");
    else
        printf("No one bought the vase\n");

    pthread_mutex_destroy(&state->lock);
    sem_destroy(&state->viewers);
    munmap(state, sizeof(shared_state_t));
}
