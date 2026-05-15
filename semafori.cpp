#include <cstdlib>
#include <iostream>
#include <semaphore.h> 
#include <fcntl.h> //O_CREAT
#include <sys/types.h> //za shared memory
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h> //fork, sleep, getpid
#include <sys/wait.h>

using namespace std;

struct zajednicki_prostor {
    int ULAZ;
    int IZLAZ;
    char M[5];

    sem_t *PISI;
    sem_t *PORUKE;
    sem_t *PRETINCI;
};

zajednicki_prostor *memorija;

void proizvodac(int broj, char s[]){
    for(int i = 0; ;++i){
        sem_wait(memorija->PRETINCI);
        sem_wait(memorija->PISI);

        memorija->M[memorija->ULAZ] = s[i];
        cout << "PROIZVODAC" << broj << " -> " << s[i] << endl; 
        memorija->ULAZ = (memorija->ULAZ + 1) % 5;
        
        sem_post(memorija->PISI);
        sem_post(memorija->PORUKE);

        if(s[i] == '\0'){
            break;
        }
        sleep(1);
    }

    exit(0);
}

void potrosac(int brojProizvodaca){
    char s[1000];
    int i = 0;
    int brojKrajeva = 0;

    while(brojKrajeva < brojProizvodaca){
        sem_wait(memorija->PORUKE);
        
        char znak = memorija->M[memorija->IZLAZ];
        cout << "POTROSAC <- " << znak << endl;

        memorija->IZLAZ = (memorija->IZLAZ + 1) % 5;

        sem_post(memorija->PRETINCI);

        if(znak == '\0'){
            brojKrajeva++;
        }else{
            s[i] = znak;
            ++i;
        }
    }

    s[i] = '\0';
    cout << endl;
    cout << "Primljeno je " << s << endl;
    
    exit(0);
}

int main(int argc, char *argv[]){
    int brojProizvodaca = argc - 1; // jer je argv[0] = "./program"
    int id = shmget (IPC_PRIVATE, sizeof(zajednicki_prostor), 0600);

    memorija = (zajednicki_prostor *) shmat(id, NULL, 0);
    //zajednicka memorija se spaja na proces

    memorija->ULAZ = 0;
    memorija->IZLAZ = 0;
    
    sem_unlink("/PISI");
    sem_unlink("/PORUKE");
    sem_unlink("/PRETINCI");

    memorija->PISI = sem_open("/PISI", O_CREAT, 0600, 1); //posatvljamo na 1
    memorija->PORUKE = sem_open("/PORUKE", O_CREAT, 0600, 0);
    memorija->PRETINCI = sem_open("/PRETINCI", O_CREAT, 0600, 5);

    //---------------------------------------------------------
    for(int i = 1; i < argc; ++i){
        if(fork() == 0){
            proizvodac(i, argv[i]);
        }
    }

    if(fork() == 0){
        potrosac(brojProizvodaca);
    }

    for(int i = 0; i < brojProizvodaca + 1; ++i){ // + 1 ZBOG POTROSACAAA
        wait(NULL); // NULL jer me ne zanima kako je child proces zavrsio
    }

    sem_close(memorija->PISI);
    sem_close(memorija->PORUKE);
    sem_close(memorija->PRETINCI);

    sem_unlink("/PISI");
    sem_unlink("/PORUKE");
    sem_unlink("/PRETINCI");

    shmdt((char *) memorija);
    shmctl(id, IPC_RMID, NULL);

    return 0;

}