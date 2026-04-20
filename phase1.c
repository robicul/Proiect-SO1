#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

typedef struct {
    int id_raport;
    char nume_inspector[50];
    float latitudine, longitudine;
    char categorie_problema[10];
    int nivel_severitate;
    time_t timestamp;
    char descriere[100];
} Raport;

void asigura_director_district(const char* id_district){
    struct stat st = {0}; //variabila pentru stocarea informatiilor despre director
    if(stat(id_district, &st) == -1){ //verifica daca directorul exista deja
        if(mkdir(id_district, 0750) == -1){//creeaza folderul cu permisiunile cerute
            perror("Eroare la crearea directorului districtului.");
        }
    }
}

//functia care scrie in logged_district
void logare(const char* id_district, const char* rol, const char* nume_utilizator, const char* actiune){
    char cale_log[256];
    snprintf(cale_log, sizeof(cale_log),"%s/logged_district", id_district);//numele fisierului logged_district
    int fd = open(cale_log, O_WRONLY | O_APPEND | O_CREAT, 0644); //deschidem fisierul de log
    if (fd == -1){
        perror("Eroare la fisierul de log.");
        return;
    }
    char buffer_log[512];//textul pe care il scriem in log
    time_t acum = time(NULL);//timpul curent al sistemului
    snprintf(buffer_log, sizeof(buffer_log), "[%ld] Rol: %s, Utilizator: %s, Actiune: %s\n", acum, rol, nume_utilizator, actiune);//construim fraza cu toate datele
    write(fd, buffer_log, strlen(buffer_log));//scriem textul in fisier
    close(fd);//inchidem fisierul
}

void adauga_raport(const char* id_district, const char* rol, const char* nume_utilizator){
    asigura_director_district(id_district);
    char cale_rapoarte[256];
    snprintf(cale_rapoarte, sizeof(cale_rapoarte), "%s/reports.dat", id_district);//construim calea rapoartelor
    Raport raport_nou;
    strncpy(raport_nou.nume_inspector, nume_utilizator, sizeof(raport_nou.nume_inspector) - 1);//completam numele din argumentul comenzii
    raport_nou.timestamp = time(NULL);//si timpul actual
    printf("ID Raport: ");
    scanf("%d", &raport_nou.id_raport);
    printf("Severitate (1-3): ");
    scanf("%d", &raport_nou.nivel_severitate);
    int fd = open(cale_rapoarte, O_WRONLY | O_APPEND | O_CREAT, 0664);//deschidem fisierul binar
    if (fd == -1){
        perror("Eroare la deschiderea fisierului reports.dat.");
        return;
    }
    write(fd, &raport_nou, sizeof(Raport));//scriem tot in fisier
    close(fd);//inchidem fisierul
    chmod(cale_rapoarte, 0664);//am setat permisiunile 664 dupa ce am creat fisierul
    logare(id_district, rol, nume_utilizator, "add report");//salvam actiunea in log
}

