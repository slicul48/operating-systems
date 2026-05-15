#include <cstdlib>
#include <iostream>
#include <string>
#include <unistd.h> /*za getcwd() i chdir()*/
#include <utility>
#include <vector>
#include <signal.h>
#include <sys/types.h>
#include <sstream>
#include <sys/wait.h> /* za waitpid */
#include <termios.h> /*za spremanje i vracanje terminala*/
#include <cstring>

using namespace std;

struct sigaction previousAction; /*spremamo staro ponasanje SIGINT*/
struct termios shellTermSettings; /* spremamo stanje terminala ljuske*/
pid_t foregroundPid = 0; /*pamtimo koji proces je trenutno u foregroundu*/


string GetCurrentDirectory(){
    char currentDirectory[1024];
    
    if(getcwd(currentDirectory, sizeof(currentDirectory)) == NULL){
        /*funkcija nije uspjela dohvatiti direktorij*/
        return "?";
    }
    return string(currentDirectory);
}

string GetUserName() {
  const char *userName = getenv("USER");

  if (userName == NULL) {
    return "?";
  }

  return string(userName);
}

string GetPromptDirectory() {
  string currentDirectory = GetCurrentDirectory();
  const char *homeDirectory = getenv("HOME");

  if (homeDirectory != NULL) {
    string home = string(homeDirectory);

    if (currentDirectory == home) {
      return "~";
    }

    if (currentDirectory.substr(0, home.size()) == home) {
      return "~" + currentDirectory.substr(home.size());
    }
  }

  return currentDirectory;
}

void MakniGotveProcese(vector<pair<pid_t, string>> &runningProcesses){
    vector<pair<pid_t, string>> activeProcesses;

    for(size_t i = 0; i < runningProcesses.size(); ++i){
        pid_t pid = runningProcesses[i].first;

        if(kill(pid, 0) == 0){
            activeProcesses.push_back(runningProcesses[i]);
        }
    }
    runningProcesses = activeProcesses;
}
/*primjer stvaranja procesa i u njemu pokretanja programa*/
pid_t PokreniProgram(char *naredba[], int uPozadini)
{
	pid_t pidNovi;
	if ((pidNovi = fork()) == 0) {
		//printf("[dijete %d] krenuo s radom\n", (int) getpid());
		sigaction(SIGINT, &previousAction, NULL); /*resetiraj signale*/
		setpgid(pidNovi, pidNovi); /*stvori novu grupu za ovaj proces*/
		if (!uPozadini)
			tcsetpgrp(STDIN_FILENO, getpgid(pidNovi)); /*dodijeli terminal*/

		execvp(naredba[0], naredba); /*pokrece program cije je ime naredba[0] s argumentima iz naredba*/
		perror("Nisam pokrenuo program!");
		exit(1);
	}

	return pidNovi; 
}

vector<string> SplitCommand(const string &line){
    vector<string> parts;
    string currentPart;
    bool insideQuotes = false;

    for(size_t i = 0; i < line.size(); ++i){
        char c = line[i];

        if(c == '"'){
            insideQuotes = !insideQuotes;
        }
        else if(c == ' ' && !insideQuotes){
            if(!currentPart.empty()){
                parts.push_back(currentPart);
                currentPart.clear();
            }
        }
        else{
            currentPart += c;
        }
    }

    if(!currentPart.empty()){
        parts.push_back(currentPart);
    }

    return parts;
}

void ObradiSigchld(int sig)
{
  pid_t pidZavrsio;

  while((pidZavrsio = waitpid(-1, NULL, WNOHANG)) > 0) {
  }
}

void ObradiSigint(int sig)
{
	printf("\n[signal SIGINT] proces %d primio signal %d\n", (int) getpid(), sig);
	/*proslijedi ga ako se program izvodi u prvom planu*/

    if(foregroundPid > 0){
        kill(-foregroundPid, SIGINT);
        /*minus ispred PID-a jer zelimo poslati signali cijeloj procesnoj grupi*/
    }
}

void PrintHistory(const vector<string> &commandHistory){
    for(size_t i = 0; i < commandHistory.size(); ++i){
        cout << "   " << i + 1 << "  " << commandHistory[i] << endl;
    }
}

bool IsOurProcess(pid_t pid, const vector<pair<pid_t, string>> &runningProcesses){
    for(size_t i = 0; i < runningProcesses.size(); ++i){
        if(runningProcesses[i].first == pid){
            return true;
        }
    }
    return false;
}
void PrintProcesses(const vector<pair<pid_t, string>> &runningProcesses){
    cout << "PID\time" << endl; /* /t je za tabulator */

    for(size_t i = 0; i < runningProcesses.size(); ++i){
        pid_t pid = runningProcesses[i].first;
        string name = runningProcesses[i].second;

        /*provjravamo postoji li uopce taj proces*/
        /*kill(pid,0) ne ubija proces, ako vrati 0 proces postoji*/
        if(kill(pid,0) == 0){
            cout << pid << "\t" << name << endl;
        }
    }
}

void KillAllProcesses(const vector<pair<pid_t, string>> &runningProcesses){
    for(size_t i = 0; i < runningProcesses.size(); ++i){
        pid_t pid = runningProcesses[i].first;
        kill(-pid, SIGKILL);
        
        /*dozvoljeno jer nije naredba ljuske*/
    }
}
void TrimEnd(string &s){
    while(!s.empty() && s.back() == ' '){
        s.pop_back();
    }
}



int main(){
    struct sigaction act;
    string line;
    vector<pair<pid_t, string>> runningProcesses;
    vector<string> commandHistory;

    act.sa_handler = ObradiSigint;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    sigaction(SIGINT, &act, &previousAction);

    act.sa_handler = ObradiSigchld;
    sigemptyset(&act.sa_mask);
    act.sa_flags = SA_RESTART;
    sigaction(SIGCHLD, &act, NULL);

    act.sa_handler = SIG_IGN;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    sigaction(SIGTTOU, &act, NULL);

	tcgetattr(STDIN_FILENO, &shellTermSettings);


    while(true){
        MakniGotveProcese(runningProcesses);
        cout << "[" << GetUserName() << " " << GetPromptDirectory() << "]> ";
        

        if(!getline(cin, line)){
            if(cin.eof()){
                KillAllProcesses(runningProcesses);
                break;
            }
            cin.clear();
            continue;
        }

        TrimEnd(line);

        


        if(!line.empty() && line[0] == '!'){
            string numberText = line.substr(1);
            stringstream ss(numberText);
            int commandNumber;

            ss >> commandNumber;

            if(ss.fail()){
                cout << "Neispravan history poziv." << endl;
                continue;
            }

            if(commandNumber < 1 || commandNumber > commandHistory.size()){
                cout << "Ne postoji ta naredba u history." << endl;
                continue;
            }

            line = commandHistory[commandNumber - 1];
            cout << line << endl;
        }

        if(!line.empty()){
            commandHistory.push_back(line);
        }
        
        
        
        
        if(line == "exit"){
            KillAllProcesses(runningProcesses);
            break;
        }else if(line == "cd"){
            const char *homeDirectory = getenv("HOME");

            if(homeDirectory != NULL){
                if(chdir(homeDirectory) != 0){
                    cout << "Greska pri promjeni direktorija." << endl;
                }
            }
            continue;
        }else if(line.length() > 3 && line.substr(0,3) == "cd "){
            string path = line.substr(3);

            if(chdir(path.c_str()) != 0){
                cout << "Greska pri promjeni direktorija." << endl;
            }

            continue; /*idi odmah na pocetak while*/
        }else if(line == "ps"){
            PrintProcesses(runningProcesses);
            continue;
        }else if(line.substr(0, 5) == "kill " && line.length() > 5){
            stringstream ss(line);

            string command;
            pid_t pid;
            int signalNumber;

            ss >> command >> pid >> signalNumber;

            if(ss.fail()){
                cout << "Neispravna kill naredba." << endl;
                continue;
            }
            if(!IsOurProcess(pid, runningProcesses)){
                cout << "Proces nije pokrenut od strane ove ljuske." << endl;
                continue;
            }
            if(kill(pid, signalNumber) != 0){
                cout << "Greska pri slanju signala."  << endl;
                continue;
            }
            continue; 
        }else if(line == "history"){
            PrintHistory(commandHistory);
            continue;
        }else{
            vector<string> parts = SplitCommand(line);

            if(parts.empty()){
                continue;
            }

            bool uPozadini = false;

            if(parts.back() == "&"){
                uPozadini = true;
                parts.pop_back();
            }

            if(parts.empty()){
                continue;
            }

            vector<char*> argv; /*lista argumenata programa*/

            for(size_t i = 0; i < parts.size(); ++i){
                argv.push_back(&parts[i][0]);
            }

            argv.push_back(NULL); /*Lista argumenata za execvp mora završiti s NULL.*/

            pid_t newPid = PokreniProgram(argv.data(), uPozadini);
            /*argv.data() da imamo oblik koji funkcija ocekuje*/

            if(newPid < 0){
                cout << "Greska pri stvaranju procesa." << endl;
                continue;
            }

            runningProcesses.push_back({newPid, parts[0]});

            if(!uPozadini){
                foregroundPid = newPid; /*da ljuska zna komjem procesu poslati npr sigint*/
                waitpid(newPid, NULL, 0); /*cekamo da foreground proces zavrsi*/
                foregroundPid = 0; /*vise nema foreground procesa*/

                tcsetpgrp(STDIN_FILENO, getpgid(0)); /*vraca kontrolu nad terminalom*/
                tcsetattr(STDIN_FILENO, 0, &shellTermSettings); /*vrati stare postavke terminala*/
            }
            continue;
        }
    }
    return 0;
}