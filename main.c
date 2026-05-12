#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include "buff.h"

#define SEM_MUTEX 0
#define SEM_EMPTY 1

#define SEM_FULL  2

union semun {
    int val;
    unsigned short *array;
};

void sem_do_2(int semid, int s1, int op1, int s2, int op2) {

    struct sembuf ops[2];
    ops[0].sem_num = s1;
    ops[0].sem_op = op1;
    ops[0].sem_flg = 0;
    ops[1].sem_num = s2;
    ops[1].sem_op = op2;
    ops[1].sem_flg = 0;
    if (semop(semid, ops, 2) == -1) {
        perror("semop");
        exit(1);
    }
}

void producer(shared_buffer *b, int semid, int id) {
    srand(getpid());
    while (1) {
        sem_do_2(semid, SEM_EMPTY, -1, SEM_MUTEX, -1);
        int item = rand() % 1000;
        put_item(b, item);
        printf("Producer %d produced %d\n", id, item);
        sem_do_2(semid, SEM_MUTEX, +1, SEM_FULL, +1);
        usleep(100000);
    }
}

void consumer(shared_buffer *b, int semid) {
    while (1) {
        sem_do_2(semid, SEM_FULL, -1, SEM_MUTEX, -1);
        int x = get_item(b);
        printf("Consumer took %d\n", x);
        sem_do_2(semid, SEM_MUTEX, +1, SEM_EMPTY, +1);
        usleep(150000);
    }
}

int main() {
    int shmid, semid;
    shared_buffer *buf;

    shmid = shmget(IPC_PRIVATE, sizeof(shared_buffer), 0666 | IPC_CREAT);
    if (shmid < 0) {
        perror("shmget");
        exit(1);
    }

    buf = shmat(shmid, NULL, 0);
    if (buf == (void*)-1) {
        perror("shmat");
        exit(1);
    }

    init_buffer(buf);

    semid = semget(IPC_PRIVATE, 3, 0666 | IPC_CREAT);
    if (semid < 0) {
        perror("semget");
        exit(1);
    }

    union semun u;
    unsigned short vals[3];
    vals[SEM_MUTEX] = 1;
    vals[SEM_EMPTY] = BUFF_SIZE;
    vals[SEM_FULL] = 0;
    u.array = vals;

    if (semctl(semid, 0, SETALL, u) == -1) {
        perror("semctl");
        exit(1);
    }

    pid_t p1 = fork();
    if (p1 == 0) {
        producer(buf, semid, 1);
        return 0;
    }

    pid_t p2 = fork();
    if (p2 == 0) {
        producer(buf, semid, 2);
        return 0;
    }

    pid_t c = fork();
    if (c == 0) {
        consumer(buf, semid);
        return 0;
    }

    wait(NULL);
    wait(NULL);
    wait(NULL);

    shmdt(buf);
    shmctl(shmid, IPC_RMID, NULL);
    semctl(semid, 0, IPC_RMID);

    return 0;
}
