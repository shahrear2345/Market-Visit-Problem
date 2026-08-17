#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

int market_vase = 1;    
int online_vase = 1;    
int customers;
int sold_by = -1;

pthread_mutex_t lock;
sem_t sem;


void init();
void market_visit();
void sync_inventory();
void online_search();
void* customer(void* arg);
void result();

int main() {

    init();
    market_visit();    
    sync_inventory();  
    online_search();  
    result();

    return 0;
}

void init() {
    printf("Enter number of customers: ");
    scanf("%d", &customers);

    pthread_mutex_init(&lock, NULL);
    sem_init(&sem, 0, 1);
}

void market_visit() {
    printf("\nAlice goes to market...\n");
    printf("She sees the vase but doesn't buy it\n");
}

void sync_inventory() {
    pthread_mutex_lock(&lock);

    online_vase = market_vase;

    pthread_mutex_unlock(&lock);

    printf("Inventory synchronized between market and online\n");
}

void online_search() {

    printf("\n Alice regrets and searches online...\n");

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

    sem_wait(&sem);
    pthread_mutex_lock(&lock);

    if (online_vase == 1) {
        printf("Customer %d bought the vase\n", id);
        online_vase = 0;
        market_vase = 0;
        sold_by = id;
    } else {
        printf("Customer %d failed\n", id);
    }

    pthread_mutex_unlock(&lock);
    sem_post(&sem);

    return NULL;
}

void result() {

    printf("\n--- FINAL RESULT ---\n");

    if (sold_by != -1)
        printf("Vase sold to Customer %d\n", sold_by);
    else
        printf("No one bought the vase\n");

    pthread_mutex_destroy(&lock);
    sem_destroy(&sem);
}