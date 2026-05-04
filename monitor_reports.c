#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>

volatile sig_atomic_t keep_running = 1; //variabila globala pentru a tine programul pornit

//handler pentru sigint
void handle_sigint(int sig){
    keep_running = 0; //opreste bucla principala
}

//handler pentru sigusr1, notificare de raport nou
void handle_sigusr1(int sig){
    const char *msg = "\n[MONITOR] Am primit SIGUSR1: Un raport nou a fost adaugat in sistem!\n";
    write(STDOUT_FILENO, msg, strlen(msg));
}


int main(){
    //configurez interceptarea semnalelor folosind sigaction
    struct sigaction sa_int, sa_usr1;
    //setari pentru sigint
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    sigaction(SIGINT, &sa_int, NULL);
    //setari pentru sigusr1
    sa_usr1.sa_handler = handle_sigusr1;
    sigemptyset(&sa_usr1.sa_mask);
    sa_usr1.sa_flags = 0;
    sigaction(SIGUSR1, &sa_usr1, NULL);
    //extrag pid-ul programului
    pid_t my_pid = getpid();
    //creez fisierul ascuns .monitor_pid
    int fd = open(".monitor_pid", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if(fd == -1){
        perror("Eroare la crearea fisierului .monitor_pid");
        return 1;
    }
    char pid_str[20];
    snprintf(pid_str, sizeof(pid_str), "%d\n", my_pid);
    write(fd, pid_str, strlen(pid_str));
    close(fd);
    printf("Monitor pornit. PID-ul este: %d\n", my_pid);
    printf("Astept semnale...(CTRL + C pentru OPRIRE)\n");
    //bucla infinita care asteapta semnale
    while(keep_running){
        pause();//pune procesul pe pauza pana cand primeste un semnal (economiseste CPU)
    }
    //cleanup
    const char *exit_msg = "\n[MONITOR] SIGINT receptionat. Se sterge .monitor_pid si se inchide programul...\n";
    write(STDOUT_FILENO, exit_msg, strlen(exit_msg));
    //sterg fisierul
    unlink(".monitor_pid");
    return 0;
}
