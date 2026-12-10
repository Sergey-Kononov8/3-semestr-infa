#include <stdio.h>
#include <stdlib.h>
#include


#define N 5
#define REG 1
#define STICK 2
#define FINISH 3

struct mg {
	long mtype;
	int id;
};

void judge (int N, int msqid) {
	struct msg m;
	for (int i = 0; i < N; i++) {
	    msgrcv(msqid, &m, sizeof(int), REG, 0); //регистрация всех бегунов
	}
	//старт - бегут
	m.mtype = STICK + 0; //даём палочку первому бегуну (индекс 0)
	m.id = 0;
	msgsnd(msqid, &m, sizeof(int), 0); //ждём финиш
	msgrcv(msqid, &m, sizeof(int), FINISH, 0); //финиш
	printf (" %d\n", m.id);
    }

void runner (int i, int N, int msqid) {
	//регистрация
	m.mtype = REG;
	m.id = i;
	msgsnd(msgid, &m, sizeof(int), 0);
	//ждём палочку
	msgrcv(msgid. &m, sizeof(int), STICK + i, 0); //бежим
	sleep 1;
	
	if (i < N -1) {
	    //give stick to next runner 
	    m.mtype = STICK + (i + 1);
	    m.id = i + 1;
	    msgsnd (msqid, &m, sizeof(int), 0);
	} else {
		//finish, give stick to judge
		m.mtype = FINISH;
		m.id = i;
		msgsnd (msqid, &m, sizeof(int), 0);
	}
}

int main () {
	//create msqid
	int msqid = msgget(IPC_PRIVATE, 0666 | IPC_CREAT);
	if (msqid < 0) {
		perror ("msgget");
		exit(1);
	}
	if (fork() == 0) {
		judge(N, msqid);
		exit(0);
	}

	for (int i = 0; i < N; i++) {
		if (fork() == 0) {
			runner (i, N, msqid);
			exit(0);
		}
	}
	//wait
	for (int i = 0; i <= N; i++) {
		wait(NULL);
	}

	msgctl(msqid, IPC_RMID, NULL);
	
	return 0;
}
















