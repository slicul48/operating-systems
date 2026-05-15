#include <iostream>
#include <unistd.h> // za sleep(1) i getpid()
#include <signal.h>
#include <stack>

using namespace std;

int nije_kraj = 1;

int KZ[5] = {0, 0, 0, 0, 0};
int TP[5] = {0, 0, 0, 0, 0};

stack<int> stog;

int max_kz(){
    for(int i = 4; i >= 1; --i){
        if(KZ[i] == 1) return i;
    }
    return 0;
}

int max_tp(){
    for(int i = 4; i >= 1; --i){
        if(TP[i] == 1) return i;
    }
    return 0;
}

void postavi_tp(int prioritet){
    for(int i = 1; i <= 4; ++i){
        TP[i] = 0;
    }
    if(prioritet != 0){
        TP[prioritet] = 1;
    }
}

void ispisi_polje(int polje[]){
    for(int i = 1; i <= 4; ++i){
        cout << polje[i] << " ";
    }
}

void ispisi_stanje(){
    cout << "KZ: ";
    ispisi_polje(KZ);

    cout << "   ";
    
    cout << "TP: ";
    ispisi_polje(TP);

    cout << "   ";

    cout << "stog: ";

    if(stog.empty()){
        cout << "-";
    }else{
        stack<int> tmp = stog;
        while(!tmp.empty()){
            cout << tmp.top() << " ";
            tmp.pop();
        }
    }

    cout << endl;
}

void obradi_sigint(int sig)
{ //samo zabiljezi novi zahtjev
    int prioritet;
    cout << "Unesi prioritet prekida [1-4]: " << endl;
    cin >> prioritet;
    if(prioritet < 1 || prioritet > 4){
        cout << "Krivi prioritet!" << endl;
        return;
    }
    KZ[prioritet] = 1;
}


void prekid(int prioritet){
    int stari_prioritet = max_tp();

    stog.push(stari_prioritet);
    KZ[prioritet] = 0;
    postavi_tp(prioritet);

    cout << "Obrada prekida P" << prioritet << " je zapocela." << endl;
    ispisi_stanje();

    for(int i = 1; i <= 5; ++i){
        cout << "P" << prioritet << ": korak " << i << "/5" << endl;
        sleep(1);

        while(max_kz() > max_tp()){
            int veci = max_kz();
            cout << "Stigao je veci prekid P" << veci << "." << endl;
            ispisi_stanje();

            prekid(veci);
        }
    }

    cout << "Obrada prekida P" << prioritet << " je zavrsena." << endl;
    ispisi_stanje();
    
    int vrati = stog.top();
    stog.pop();
    postavi_tp(vrati);

    if(vrati == 0){
        cout << "Nastavlja se glavni program." << endl;
    }else {
        cout << "Nastavlja se obrada prekida P" << vrati << "." << endl;
    }
    ispisi_stanje();

}

void obradi_sigterm(int sig)
{
 printf("Primio signal SIGTERM, pospremam prije izlaska iz programa\n");
 nije_kraj = 0;
}


int main()
{
    struct sigaction act;
 

    act.sa_handler = obradi_sigterm;
    sigemptyset(&act.sa_mask);
    sigaction(SIGTERM, &act, NULL);
    

    act.sa_handler = obradi_sigint;
    sigaction(SIGINT, &act, NULL);

    printf("Program s PID=%ld krenuo s radom\n", (long) getpid());
 
    int i = 1;
    while(nije_kraj) {
        while(max_kz() > max_tp()){
            cout << "Sklop salje PREKID" << endl;
            prekid(max_kz());
        }

        cout << "GP: iteracija " << i++ << endl;
        sleep(1);
    }

    cout << "Zavrsno stanje: " << endl;
    ispisi_stanje();

    printf("Program s PID=%ld zavrsio s radom\n", (long) getpid());
    return 0;
}





