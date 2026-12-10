#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdatomic.h>
#include <sched.h> 

#define P 4             
#define K 3             
#define W 2             
#define S 3             

int total_pizzas = 0; 

volatile int free_places = W;         
volatile int free_slots = S;          
volatile int pizzas_ready = 0;        
volatile int pizzas_made = 0;         
volatile int pizzas_delivered = 0;    
volatile int active_cooks = P;        

atomic_flag monitor_lock = ATOMIC_FLAG_INIT;

void monitor_enter() {
    while (atomic_flag_test_and_set_explicit(&monitor_lock, memory_order_acquire)) {
        sched_yield(); 
    }
}

void monitor_exit() {
    atomic_flag_clear_explicit(&monitor_lock, memory_order_release);
}

void* cook_routine(void* arg) {
    long id = (long)arg;
    
    while (1) {
        monitor_enter();

        if (pizzas_made >= total_pizzas) {
            active_cooks--; 
            monitor_exit();
            printf("[Повар %ld] Ушел домой. (Осталось: %d)\n", id, active_cooks);
            return NULL;
        }

        while (free_places == 0) {
            monitor_exit(); 
            sched_yield();  
            monitor_enter();
        }
        
        free_places--;
        pizzas_made++; 
        monitor_exit(); 

        monitor_enter();
        
        while (free_slots == 0) {
            monitor_exit(); 
            sched_yield(); 
            monitor_enter();
        }
        free_slots--;
        pizzas_ready++;

        free_places++;
        monitor_exit();
    }
    return NULL;
}

void* courier_routine(void* arg) {
    long id = (long)arg;
    
    while (1) {
        monitor_enter();

        if (pizzas_ready == 0 && active_cooks == 0) {
            monitor_exit();
            printf("[Курьер %ld] Ушел домой.\n", id);
            return NULL;
        }

        while (pizzas_ready == 0) {
            if (active_cooks == 0 && pizzas_ready == 0) {
                monitor_exit();
                return NULL;
            }
            monitor_exit(); 
            sched_yield(); 
            monitor_enter();
        }

        pizzas_ready--;
        pizzas_delivered++;
        free_slots++;

        monitor_exit();

        usleep(150000); 
        
        printf("[Курьер %ld] Доставил пиццу №%d\n", id, pizzas_delivered);
    }
    return NULL;
}

int main() {
    printf("Введите количество пицц: ");
    if (scanf("%d", &total_pizzas) != 1 || total_pizzas <= 0) return 1;

    pthread_t cooks[P];
    pthread_t couriers[K];

    printf("\n--- ЗАПУСК (без mutex и cond) ---\n");

    for (long i = 0; i < P; i++) {
        pthread_create(&cooks[i], NULL, cook_routine, (void*)(i + 1));
    }
    for (long i = 0; i < K; i++) {
        pthread_create(&couriers[i], NULL, courier_routine, (void*)(i + 1));
    }

    for (int i = 0; i < P; i++) pthread_join(cooks[i], NULL);
    for (int i = 0; i < K; i++) pthread_join(couriers[i], NULL);

    printf("\n--- ВСЕ ЗАВЕРШЕНО ---\n");
    return 0;
}