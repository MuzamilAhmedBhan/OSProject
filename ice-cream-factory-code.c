#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>

// prices of flavours and toppings
#define priceFlav_1 1.05
#define priceFlav_2 2.00
#define priceFlav_3 1.67
#define priceTopp_1 0.8
#define priceTopp_2 0.5

// resources (shared)
int ticket = 30;
int _flavors[3] = {29, 34, 18};
int _toppings[2] = {20, 34};
double revenue = 0.0;

// function prototypes
void *iceCream(void *_id);

// semaphores
sem_t ticketC, flavorC, f1, f2, f3, toppingC, t1, t2, paymentC;
// mutex for neat printing
pthread_mutex_t print_mutex;

int main()
{
    // semaphore initialization
    sem_init(&ticketC, 0, 1);

    sem_init(&flavorC, 0, 3);
    sem_init(&f1, 0, 1);
    sem_init(&f2, 0, 1);
    sem_init(&f3, 0, 1);

    sem_init(&toppingC, 0, 2);
    sem_init(&t1, 0, 1);
    sem_init(&t2, 0, 1);

    sem_init(&paymentC, 0, 1);

    pthread_mutex_init(&print_mutex, NULL);

    int noC;

    printf("\n\nEnter Number Of Customers [1-%d]: ", ticket);
    if (scanf("%d", &noC) != 1) {
        fprintf(stderr, "Failed to read number of customers\n");
        return 1;
    }
    printf("\n\n");

    if(noC > ticket || noC <= 0)
    {
        printf("\n\nInvalid Input!\n\n");
        return 0;
    }

    // allocate ids and thread array on heap (safe)
    int *ids = malloc(noC * sizeof(int));
    if (!ids) {
        perror("malloc ids");
        return 1;
    }

    pthread_t *customers = malloc(noC * sizeof(pthread_t));
    if (!customers) {
        perror("malloc customers");
        free(ids);
        return 1;
    }

    for(int i = 0; i < noC; ++i)
        ids[i] = i + 100;

    // threading
    for(int i = 0; i < noC; ++i) {
        int rc = pthread_create(&customers[i], NULL, &iceCream, (void*)&ids[i]);
        if (rc != 0) {
            // create failed: print and continue to join any created threads
            pthread_mutex_lock(&print_mutex);
            fprintf(stderr, "Failed to create thread %d: %s\n", i, strerror(rc));
            pthread_mutex_unlock(&print_mutex);
            customers[i] = 0; // mark invalid (will skip join later)
        }
    }

    for(int i = 0; i < noC; ++i) {
        if (customers[i]) pthread_join(customers[i], NULL);
    }

    pthread_mutex_lock(&print_mutex);
    printf("\n\nBusiness Journal - At Closing\n\n");
    printf("Number Of Customers: %d", noC);
    printf("\nRevenue Generated: $ %.2f", revenue);
    printf("\nTickets Remaining: %d\n\n", ticket);
    pthread_mutex_unlock(&print_mutex);

    // destroy semaphores
    sem_destroy(&ticketC);
    sem_destroy(&flavorC);
    sem_destroy(&f1);
    sem_destroy(&f2);
    sem_destroy(&f3);
    sem_destroy(&toppingC);
    sem_destroy(&t1);
    sem_destroy(&t2);
    sem_destroy(&paymentC);

    pthread_mutex_destroy(&print_mutex);

    free(ids);
    free(customers);

    return 0;
}

// thread function
void *iceCream(void *_id)
{
    // read the real integer id (do NOT cast pointer to int)
    int _ID = *(int*)_id;
    int checkRaceCond_1 = 0;
    double bill = 0.0;

    // ticket counter
    sem_wait(&ticketC);

    if(ticket <= 0)
    {
        pthread_mutex_lock(&print_mutex);
        printf("Customer[%d]: Leaving Shop. [REASON]: Tickets Finished\n", _ID);
        pthread_mutex_unlock(&print_mutex);
        sleep(1);
        sem_post(&ticketC); // release just in case
        pthread_exit(NULL);
    }

    ticket--;
    pthread_mutex_lock(&print_mutex);
    printf("Customer[%d]: Got Ticket.\n", _ID);
    pthread_mutex_unlock(&print_mutex);

    sem_post(&ticketC);

    sleep(2);

    // flavour counter
    sem_wait(&flavorC);

    if(_flavors[0] <= 0 && _flavors[1] <= 0 && _flavors[2] <= 0)
    {
        pthread_mutex_lock(&print_mutex);
        printf("Customer[%d]: Leaving Shop. [REASON]: Flavours Finished\n", _ID);
        pthread_mutex_unlock(&print_mutex);
        sleep(1);
        sem_post(&flavorC); // release before exit
        pthread_exit(NULL);
    }
    else
    {
        // flavour 1
        sem_wait(&f1);
        if(_flavors[0] > 0)
        {
            _flavors[0]--;
            checkRaceCond_1++;
            bill += priceFlav_1;
            pthread_mutex_lock(&print_mutex);
            printf("Customer[%d]: Got Flavour[0].\n", _ID);
            pthread_mutex_unlock(&print_mutex);
            sleep(1);
        }
        sem_post(&f1);

        // flavour 2
        sem_wait(&f2);
        if(_flavors[1] > 0)
        {
            _flavors[1]--;
            checkRaceCond_1++;
            bill += priceFlav_2;
            pthread_mutex_lock(&print_mutex);
            printf("Customer[%d]: Got Flavour[1].\n", _ID);
            pthread_mutex_unlock(&print_mutex);
            sleep(1);
        }
        sem_post(&f2);

        // flavour 3
        sem_wait(&f3);
        if(_flavors[2] > 0)
        {
            _flavors[2]--;
            checkRaceCond_1++;
            bill += priceFlav_3;
            pthread_mutex_lock(&print_mutex);
            printf("Customer[%d]: Got Flavour[2].\n", _ID);
            pthread_mutex_unlock(&print_mutex);
            sleep(1);
        }
        sem_post(&f3);

        if(checkRaceCond_1 == 0)
        {
            pthread_mutex_lock(&print_mutex);
            printf("Customer[%d]: Leaving Shop. [REASON]: Flavours Finished\n", _ID);
            pthread_mutex_unlock(&print_mutex);
            sleep(1);
            sem_post(&flavorC);
            pthread_exit(NULL);
        }
    }

    pthread_mutex_lock(&print_mutex);
    printf("Customer[%d]: Got Flavour(s). Leaving Flavor Counter\n", _ID);
    pthread_mutex_unlock(&print_mutex);

    sem_post(&flavorC);

    // toppings counter
    sem_wait(&toppingC);

    sem_wait(&t1);
    if(_toppings[0] > 0) {
        _toppings[0]--;
        bill += priceTopp_1;
    }
    sem_post(&t1);

    sem_wait(&t2);
    if(_toppings[1] > 0) {
        _toppings[1]--;
        bill += priceTopp_2;
    }
    sem_post(&t2);

    pthread_mutex_lock(&print_mutex);
    printf("Customer[%d]: Leaving Topping Counter.\n", _ID);
    pthread_mutex_unlock(&print_mutex);

    sem_post(&toppingC);

    sleep(2);

    // payment counter
    sem_wait(&paymentC);

    revenue += bill;
    pthread_mutex_lock(&print_mutex);
    printf("Customer[%d]: Billed: $ %.2f.\n", _ID, bill);
    pthread_mutex_unlock(&print_mutex);

    sem_post(&paymentC);

    sleep(2);

    pthread_mutex_lock(&print_mutex);
    printf("Customer[%d]: Leaving Ice-Cream Shop.\n\n", _ID);
    pthread_mutex_unlock(&print_mutex);

    return NULL;
}
