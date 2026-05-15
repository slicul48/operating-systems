#include <cstddef>
#include <iostream>
#include <pthread.h>
#include <unistd.h>
#include <cstdlib> //za random brojeve
#include <ctime> // za srand(time(NULL))

using namespace std;

struct boks{
    pthread_mutex_t m;

    pthread_cond_t red_za_ulazak_u_boks;
    pthread_cond_t lollipop_man_ceka_da_vozac_stane;
    pthread_cond_t mehanicari_cekaju_dopustenje;
    pthread_cond_t lollipop_man_ceka_kotace;
    pthread_cond_t vozac_ceka_izlazak;
    pthread_cond_t lollipop_ceka_da_boks_bude_prazan;

    bool zauzet_boks = false;
    bool mehanicari_mogu = false;
    bool gotovo = false;

    int brGotovihKotaca = 0;
    int brZamjenaGuma = 0;
};

boks boxs[2];
pthread_mutex_t startMonitor;
pthread_cond_t startRed;
bool pocetak_utrke = false;

int rendom(int a, int b){
    return a + rand() % (b -  a + 1);
}

void cekajPocetakUtrke() {
    pthread_mutex_lock(&startMonitor);

    while(!pocetak_utrke){
        pthread_cond_wait(&startRed, &startMonitor);
        //ide u red i oredaje monitor
    }
    pthread_mutex_unlock(&startMonitor);
}

void goInBox(int tim, int broj){
    pthread_mutex_lock(&boxs[tim].m);

    while(boxs[tim].zauzet_boks){
        cout << "Vozac " << broj + 1 << " iz tima " << tim + 1 << " ne moze uc u boks jer je zauzet." << endl;
        pthread_cond_wait(&boxs[tim].red_za_ulazak_u_boks, &boxs[tim].m);
    }

    boxs[tim].zauzet_boks = true;

    int brZamjenaGuma = boxs[tim].brZamjenaGuma;

    cout << "Vozac " << broj + 1 << " iz tima " << tim + 1 << " je usao u box" << endl;

    pthread_cond_signal(&boxs[tim].lollipop_man_ceka_da_vozac_stane);

    while( brZamjenaGuma == boxs[tim].brZamjenaGuma){ //dok zamjena jos traje, ovaj od boxs mijenja lolipop
        pthread_cond_wait(&boxs[tim].vozac_ceka_izlazak, &boxs[tim].m);
    }

    cout << "Vozac " << broj + 1 << " iz tima " << tim + 1 << " je izasao iz boxa" << endl;

    boxs[tim].zauzet_boks = false;
    pthread_cond_signal(&boxs[tim].lollipop_ceka_da_boks_bude_prazan);
    pthread_cond_signal(&boxs[tim].red_za_ulazak_u_boks);
    pthread_mutex_unlock(&boxs[tim].m);
}

void *vozac(void *idd){
    int id = *(int *) idd;

    int tim = id / 3;
    int broj = id % 3;

    cekajPocetakUtrke();

    int x = rendom(2000, 5000);

    usleep(x*1000);
    
    goInBox(tim, broj);
    
    usleep((7000-x) *1000);
    goInBox(tim, broj);

    int y = rendom(2000, 3000);
    usleep(y * 1000);

    cout << "Vozac " << broj + 1 << " iz tima " << tim + 1 << " je zavrsio utrku" << endl;
    return NULL;
}

void *mehanicar(void *idd){
    int id = * (int *) idd;

    int tim = id / 4;
    int broj = id % 4;

    int zadnji_servis_na_kojem_sam_radio = -1;

    while(true){
        //mehanicar mora zavrsiti 6 servisa
        pthread_mutex_lock(&boxs[tim].m);

        //mehanicar mora cekati ako 
        //ne smije raditi ili
        //vec je radio na servisu
        while((!boxs[tim].mehanicari_mogu ||
            boxs[tim].brZamjenaGuma == zadnji_servis_na_kojem_sam_radio) && !boxs[tim].gotovo){
                pthread_cond_wait(&boxs[tim].mehanicari_cekaju_dopustenje, &boxs[tim].m);
        }
        if(boxs[tim].gotovo){
            pthread_mutex_unlock(&boxs[tim].m);
            break;
        }
        pthread_mutex_unlock(&boxs[tim].m);

        int z = rendom(2000, 4000);
        usleep(z* 1000);

        //-------------------------
        pthread_mutex_lock(&boxs[tim].m);

        zadnji_servis_na_kojem_sam_radio = boxs[tim].brZamjenaGuma;
        boxs[tim].brGotovihKotaca++;

        cout << "Mehanicar " << broj + 1 << " iz tima " << tim + 1 << " zamijenio kotac (" << boxs[tim].brGotovihKotaca << "/4)" << endl; 

        if(boxs[tim].brGotovihKotaca == 4){
            pthread_cond_signal(&boxs[tim].lollipop_man_ceka_kotace);
        }

        pthread_mutex_unlock(&boxs[tim].m);
    }
    return NULL;
}

void *lollipop_man(void *id){
    int tim = *(int *) id;

    cekajPocetakUtrke();
    while(true){
        pthread_mutex_lock(&boxs[tim].m);

        if(boxs[tim].brZamjenaGuma == 6){
            boxs[tim].gotovo = true;
            //probudimo sve mehanicare da zavrse svoju dretvu
            pthread_cond_broadcast(&boxs[tim].mehanicari_cekaju_dopustenje);
            pthread_mutex_unlock(&boxs[tim].m);
            break;
        }
        //cout << "Lollipop man iz tima " << tim + 1 << " pokazuje vozacu da moze uci" << endl;

        while(!boxs[tim].zauzet_boks){
            pthread_cond_wait(&boxs[tim].lollipop_man_ceka_da_vozac_stane, &boxs[tim].m);
        }

        cout << "Lollipop man iz tima " << tim + 1 << " spusta zastavicu" << endl;

        boxs[tim].brGotovihKotaca = 0;
        boxs[tim].mehanicari_mogu = true;

        pthread_cond_broadcast(&boxs[tim].mehanicari_cekaju_dopustenje);

        while(boxs[tim].brGotovihKotaca < 4){
            pthread_cond_wait(&boxs[tim].lollipop_man_ceka_kotace, &boxs[tim].m);
        }

        boxs[tim].mehanicari_mogu = false;
        boxs[tim].brZamjenaGuma++;

        cout << "Lollipop man iz tima " << tim + 1 << " dize zastavicu" << endl;

        pthread_cond_signal(&boxs[tim].vozac_ceka_izlazak);
        while(boxs[tim].zauzet_boks){
            pthread_cond_wait(&boxs[tim].lollipop_ceka_da_boks_bude_prazan, &boxs[tim].m);
        }
        pthread_mutex_unlock(&boxs[tim].m);

    }
    return NULL;
}


int main(){
    srand(time(NULL)); //da budu slucajni brojevi

    pthread_mutex_init(&startMonitor, NULL);
    //zelim inicijalizirati monitor na toj adresi
    //NULL -> napravi obicni normalni monitor

    pthread_cond_init(&startRed, NULL);

    for(int i = 0; i < 2; ++i){
        pthread_mutex_init(&boxs[i].m, NULL);
        pthread_cond_init(&boxs[i].lollipop_ceka_da_boks_bude_prazan, NULL);
        pthread_cond_init(&boxs[i].red_za_ulazak_u_boks ,NULL);
        pthread_cond_init(&boxs[i].lollipop_man_ceka_da_vozac_stane ,NULL);
        pthread_cond_init(&boxs[i].mehanicari_cekaju_dopustenje ,NULL);
        pthread_cond_init(&boxs[i].lollipop_man_ceka_kotace ,NULL);
        pthread_cond_init(&boxs[i].vozac_ceka_izlazak ,NULL);
    }

    pthread_t vozaci[6];
    pthread_t mehanicari[8];
    pthread_t lollipop[2];

    int idVozaci[6]; 
    int idMehanicari[8];
    int idLollipop[2];

    //6 dretvi vozac
    for(int i = 0; i < 6; ++i){
        idVozaci[i] = i;
        pthread_create(&vozaci[i] , NULL, vozac, &idVozaci[i]);
        //trece je koju funkciju ce izvrsavati
    }

    //8 dretvi mehanicara
    for(int i = 0; i < 8; ++i){
        idMehanicari[i] = i;
        pthread_create(&mehanicari[i], NULL, mehanicar, &idMehanicari[i]);
    }

    //2 dretve lollipop
    for(int i = 0; i < 2; ++i){
        idLollipop[i] = i;
        pthread_create(&lollipop[i], NULL, lollipop_man, &idLollipop[i]);
    }

    //----------------------------------
    pthread_mutex_lock(&startMonitor);
    pocetak_utrke = true;

    cout << "Utrka je pocela" << endl;

    pthread_cond_broadcast(&startRed);
    pthread_mutex_unlock(&startMonitor);

    for(int i = 0; i < 6; ++i){
        pthread_join(vozaci[i], NULL);
    }
    for(int i = 0; i < 8; ++i){
        pthread_join(mehanicari[i], NULL);
    }
    for(int i = 0; i < 2; ++i){
        pthread_join(lollipop[i], NULL);
    }    

    cout << "Utrka je gotova" << endl;
    return 0;
}