#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <sys/wait.h>
#include <signal.h>

typedef struct {
    int id_raport;
    char nume_inspector[50];
    float latitudine, longitudine;
    char categorie_problema[10];
    int nivel_severitate;
    time_t timestamp;
    char descriere[100];
} Raport;

void asigura_link_simbolic(const char* id_district){
    char cale_rapoarte[256];
    char nume_link[256];
    snprintf(cale_rapoarte, sizeof(cale_rapoarte), "%s/reports.dat", id_district);
    snprintf(nume_link, sizeof(nume_link), "active_reports-%s", id_district);

    struct stat st_link;
    if(lstat(nume_link, &st_link) == -1){
        if(symlink(cale_rapoarte, nume_link) == -1){
            perror("Eroare la crearea linkului simbolic");
        }
        else{
            printf("Link simbolic creat: %s -> %s\n", nume_link, cale_rapoarte);
        }
    }
    else{
        struct stat st_target;
        if(stat(nume_link, &st_target) == -1){
            printf("Linkul simbolic '%s' exista, dar fisierul original lipseste.\n", nume_link);
        }
    }
}

void asigura_director_district(const char* id_district){
    struct stat st = {0}; //variabila pentru stocarea informatiilor despre director
    if(stat(id_district, &st) == -1){ //verifica daca directorul exista deja
        if(mkdir(id_district, 0750) == -1){//creeaza folderul cu permisiunile cerute
            perror("Eroare la crearea directorului districtului.");
        }
    }
    char cale_cfg[256];
    snprintf(cale_cfg, sizeof(cale_cfg), "%s/district.cfg", id_district);
    struct stat st_cfg;
    if (stat(cale_cfg, &st_cfg) == -1) {
        int fd_cfg = open(cale_cfg, O_WRONLY | O_CREAT, 0640);
        if (fd_cfg != -1) {
            close(fd_cfg);
        }
    }

    asigura_link_simbolic(id_district);
}

int are_permisiune_scriere(const char* cale_fisier, const char* rol){
    struct stat st; //folosesc stat pentru a obtine informatiile despre fisier
    if(stat(cale_fisier, &st) == -1){ //daca fisierul nu exista, las programul sa il creeze
        return 1;
    }
    if(strcmp(rol, "manager") == 0){
        if(!(st.st_mode & S_IWUSR)){ //verific bitul de scriere pentru owner
            return 0; // nu are permisiune
        }
    }
    else if (strcmp(rol, "inspector") == 0){
        if(!(st.st_mode & S_IWGRP)){ // verific bitul de scriere pt grup
            return 0; // nu are permisiune
        }
    }
    return 1; //totul este ok
}

//functia care scrie in logged_district
void logare(const char* id_district, const char* rol, const char* nume_utilizator, const char* actiune){
    char cale_log[256];
    snprintf(cale_log, sizeof(cale_log),"%s/logged_district", id_district);//numele fisierului logged_district
    if(!are_permisiune_scriere(cale_log, rol)){
        printf("Eroare: Rolul '%s' nu are permisiunile necesare pentru a scrie in %s.\n", rol, cale_log);
        return;
    }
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
    memset(&raport_nou, 0, sizeof(Raport));//umplu structura cu zero-uri
    strncpy(raport_nou.nume_inspector, nume_utilizator, sizeof(raport_nou.nume_inspector) - 1);//completam numele din argumentul comenzii
    raport_nou.timestamp = time(NULL);//si timpul actual
    printf("ID Raport: ");
    scanf("%d", &raport_nou.id_raport);
    printf("X: ");
    scanf("%f", &raport_nou.latitudine);
    printf("Y: ");
    scanf("%f", &raport_nou.longitudine);
    printf("Categorie (drum/lumina/inundatie/altceva): ");
    scanf("%9s", raport_nou.categorie_problema);
    printf("Severitate (1-3): ");
    scanf("%d", &raport_nou.nivel_severitate);
    while(getchar() != '\n'); //consum tasta enter ramasa in buffer de la ultimul scanf
    printf("Descriere: ");
    fgets(raport_nou.descriere, sizeof(raport_nou.descriere), stdin);
    raport_nou.descriere[strcspn(raport_nou.descriere, "\n")] = 0; //elimin enter pe care fgets il citeste automat la final
    int fd = open(cale_rapoarte, O_WRONLY | O_APPEND | O_CREAT, 0664);//deschidem fisierul binar
    if (fd == -1){
        perror("Eroare la deschiderea fisierului reports.dat.");
        return;
    }
    write(fd, &raport_nou, sizeof(Raport));//scriem tot in fisier
    close(fd);//inchidem fisierul
    chmod(cale_rapoarte, 0664);//am setat permisiunile 664 dupa ce am creat fisierul
    //logare(id_district, rol, nume_utilizator, "add report");//salvam actiunea in log
    //aici urmeaza partea pentru phase 2, notificarea monitorului
    int monitor_fd = open(".monitor_pid", O_RDONLY);
    int notify_success = 0;
    if(monitor_fd != -1){
        char pid_buffer[20];
        memset(pid_buffer, 0, sizeof(pid_buffer));
        int bytes_read = read(monitor_fd, pid_buffer, sizeof(pid_buffer) - 1);
        close(monitor_fd);
        if(bytes_read > 0){
            pid_t monitor_pid = atoi(pid_buffer);
            //trimit semnalul sigusr1, kill returneaza 0 in caz de succes
            if(kill(monitor_pid, SIGUSR1) == 0){
                notify_success = 1;
            }
        }
    }
    //actualizez string ul pentru log in functie de rezultat
    char actiune_log[256];
    if(notify_success){
        snprintf(actiune_log, sizeof(actiune_log), "add report (Monitorul a fost notificat cu succes cu ajutorul SIGUSR1)");
    }
    else{
        snprintf(actiune_log, sizeof(actiune_log), "add report (Eroare: Monitorul NU a putut fi notificat (fisier lipsa sau kill esuat))");
    }
    //salvez actiunea adaptata in log
    logare(id_district, rol, nume_utilizator, actiune_log);
}

//functie pentru a transforma bitii de permisiune din stat intr un string de 9 caractere
void obtine_sir_permisiuni(mode_t mode, char *str){
    strcpy(str, "---------"); // presupunem ca nu are nicio permisiune
    //verific permisiunile pentru manager
    if(mode & S_IRUSR) str[0] = 'r';
    if(mode & S_IWUSR) str[1] = 'w';
    if(mode & S_IXUSR) str[2] = 'x';
    //verific permisiunile pentru inspector
    if(mode & S_IRGRP) str[3] = 'r';
    if(mode & S_IWGRP) str[4] = 'w';
    if(mode & S_IXGRP) str[5] = 'x';
    //verific permisiunile pentru restul
    if(mode & S_IROTH) str[6] = 'r';
    if(mode & S_IWOTH) str[7] = 'w';
    if(mode & S_IXOTH) str[8] = 'x';
}

void listeaza_rapoarte(const char* id_district, const char* rol, const char* nume_utilizator){
    char cale_rapoarte[256];
    snprintf(cale_rapoarte, sizeof(cale_rapoarte), "%s/reports.dat", id_district);
    struct stat st;
    //verific daca fisierul exista
    if(stat(cale_rapoarte, &st) == -1){
        perror("Eroare la fisierul reports.dat");
        return;
    }
    char permisiuni[10];
    obtine_sir_permisiuni(st.st_mode, permisiuni);
    printf("Metadate fisier: %s | Dimensiune: %ld bytes | Ultima modificare: %s", permisiuni, st.st_size, ctime(&st.st_mtime));
    int fd = open(cale_rapoarte, O_RDONLY);
    if(fd == -1){
        perror("Eroare la deschiderea fisierului de citire.");
        return;
    }
    printf("Lista rapoarte:\n");
    Raport r;
    int cnt = 0;
    while(read(fd, &r, sizeof(Raport)) == sizeof(Raport)){
        cnt++;
        printf("Raport %d | Severitate: %d | Categorie : %s | Descriere: %s\n", r.id_raport, r.nivel_severitate, r.categorie_problema, r.descriere);
    }
    if(cnt == 0){
        printf("Fisierul este gol, nu exista rapoarte in acest district.\n");
    }
    close(fd);
    logare(id_district, rol, nume_utilizator, "list");
}

void sterge_raport(const char *id_district, const char* rol, const char* nume_utilizator, int id_de_sters){
    if(strcmp(rol, "manager") != 0){
        printf("Eroare: Doar managerul poate sterge rapoarte.\n");
        return;
    }
    char cale_rapoarte[256];
    snprintf(cale_rapoarte, sizeof(cale_rapoarte), "%s/reports.dat", id_district);
    int fd = open(cale_rapoarte, O_RDWR);
    if(fd == -1){
        perror("Eroare la deschiderea reports.dat");
        return;
    }
    Raport r;
    int gasit = 0;
    long pozitie_de_sters = -1;
    while(read(fd, &r, sizeof(Raport)) == sizeof(Raport)){
        if(r.id_raport == id_de_sters){
            gasit = 1;
            pozitie_de_sters = lseek(fd, 0, SEEK_CUR) - sizeof(Raport);
            break;
        }
    }
    if(!gasit){
        printf("Raportul cu ID %d nu a fost gasit.\n", id_de_sters);
        close(fd);
        return;
    }

    Raport buffer;
    long pozitie_citire = pozitie_de_sters + sizeof(Raport);
    long pozitie_scriere = pozitie_de_sters;
    while(1){
        lseek(fd, pozitie_citire, SEEK_SET);
        if(read(fd, &buffer, sizeof(Raport)) != sizeof(Raport)) break;

        lseek(fd, pozitie_scriere, SEEK_SET);
        write(fd, &buffer, sizeof(Raport));

        pozitie_citire += sizeof(Raport);
        pozitie_scriere += sizeof(Raport);
    }

    struct stat st;
    fstat(fd, &st);
    ftruncate(fd, st.st_size - sizeof(Raport));

    close(fd);
    printf("Raportul %d a fost sters!\n", id_de_sters);
    logare(id_district, rol, nume_utilizator, "remove_report");
}

int parse_condition(const char *input, char *field, char *op, char *value) {
    // Cautam prima aparitie a caracterului ':'
    const char *colon1 = strchr(input, ':');
    if (colon1 == NULL) return 0; // Eroare: format invalid

    // Cautam a doua aparitie a caracterului ':', incepand de dupa primul
    const char *colon2 = strchr(colon1 + 1, ':');
    if (colon2 == NULL) return 0; // Eroare: format invalid

    // 1. Extragem campul (field)
    size_t field_len = colon1 - input;
    strncpy(field, input, field_len);
    field[field_len] = '\0'; // Adaugam terminatorul de sir

    // 2. Extragem operatorul (op)
    size_t op_len = colon2 - (colon1 + 1);
    strncpy(op, colon1 + 1, op_len);
    op[op_len] = '\0';

    // 3. Extragem valoarea (value) - copiem tot ce ramane dupa al doilea ':'
    strcpy(value, colon2 + 1);

    return 1; // Succes
}

int match_condition(Raport *r, const char *field, const char *op, const char *value) {
    // --- Verificari pentru SEVERITY (int) ---
    if (strcmp(field, "severity") == 0) {
        int val = atoi(value);
        if (strcmp(op, "==") == 0) return r->nivel_severitate == val;
        if (strcmp(op, "!=") == 0) return r->nivel_severitate != val;
        if (strcmp(op, "<") == 0)  return r->nivel_severitate < val;
        if (strcmp(op, "<=") == 0) return r->nivel_severitate <= val;
        if (strcmp(op, ">") == 0)  return r->nivel_severitate > val;
        if (strcmp(op, ">=") == 0) return r->nivel_severitate >= val;
    }
    // --- Verificari pentru TIMESTAMP (time_t) ---
    else if (strcmp(field, "timestamp") == 0) {
        time_t val = (time_t)atol(value);
        if (strcmp(op, "==") == 0) return r->timestamp == val;
        if (strcmp(op, "!=") == 0) return r->timestamp != val;
        if (strcmp(op, "<") == 0)  return r->timestamp < val;
        if (strcmp(op, "<=") == 0) return r->timestamp <= val;
        if (strcmp(op, ">") == 0)  return r->timestamp > val;
        if (strcmp(op, ">=") == 0) return r->timestamp >= val;
    }
    // --- Verificari pentru CATEGORY (string) ---
    else if (strcmp(field, "category") == 0) {
        if (strcmp(op, "==") == 0) return strcmp(r->categorie_problema, value) == 0;
        if (strcmp(op, "!=") == 0) return strcmp(r->categorie_problema, value) != 0;
    }
    // --- Verificari pentru INSPECTOR (string) ---
    else if (strcmp(field, "inspector") == 0) {
        if (strcmp(op, "==") == 0) return strcmp(r->nume_inspector, value) == 0;
        if (strcmp(op, "!=") == 0) return strcmp(r->nume_inspector, value) != 0;
    }

    // Daca ajungem aici, inseamna ca fie campul, fie operatorul este invalid pentru acel camp
    return 0;
}

void filtreaza_rapoarte(const char* id_district, const char* rol, const char* nume_utilizator, const char* conditie){
    char field[50], op[5], value[50];
    if(!parse_condition(conditie, field, op, value)){
        printf("Eroare: Conditia '%s' are un format invalid. Formatul este field:operator:value\n", conditie);
        return;
    }
    char cale_rapoarte[256];
    snprintf(cale_rapoarte, sizeof(cale_rapoarte), "%s/reports.dat", id_district);
    int fd = open(cale_rapoarte, O_RDONLY);
    if(fd == -1){
        perror("Eroare la deschiderea fisierului reports.dat pentru filtrare!");
        return;
    }
    printf("Rezultate filtrare pentru conditia [%s %s %s] \n", field, op, value);
    Raport r;
    int gasite = 0;
    while(read(fd, &r, sizeof(Raport)) == sizeof(Raport)){
        if(match_condition(&r, field, op, value)){
            gasite++;
            printf("Raport %d | Severitate: %d | Categorie : %s | Descriere: %s\n", r.id_raport, r.nivel_severitate, r.categorie_problema, r.descriere);
        }
    }
    if(gasite == 0){
        printf("Niciun raport nu a respectat conditia.\n");
    }
    close(fd);
    logare(id_district, rol, nume_utilizator, "filter");
}

void vizualizeaza_raport(const char* id_district, const char* rol, const char* nume_utilizator, int id_cautat){
    char cale_rapoarte[256];
    snprintf(cale_rapoarte, sizeof(cale_rapoarte), "%s/reports.dat", id_district);
    int fd = open(cale_rapoarte, O_RDONLY);
    if (fd == -1) {
        perror("Eroare la deschiderea fisierului reports.dat pentru view");
        return;
    }

    Raport r;
    int gasit = 0;
    while (read(fd, &r, sizeof(Raport)) == sizeof(Raport)) {
        if (r.id_raport == id_cautat) {
            gasit = 1;
            printf("\nDetalii Raport ID: %d\n", r.id_raport);
            printf("Inspector: %s\n", r.nume_inspector);
            printf("Coordonate: %.6f, %.6f\n", r.latitudine, r.longitudine);
            printf("Categorie: %s\n", r.categorie_problema);
            printf("Severitate: %d\n", r.nivel_severitate);
            printf("Data si ora: %s", ctime(&r.timestamp));
            printf("Descriere: %s\n", r.descriere);
            printf("==============================\n\n");
            break; // am gasit raportul, nu mai are sens sa cautam
        }
    }

    if (!gasit) {
        printf("Raportul cu ID-ul %d nu a fost gasit.\n", id_cautat);
    }

    close(fd);
    logare(id_district, rol, nume_utilizator, "view");
}

void actualizeaza_threshold(const char* id_district, const char* rol, const char* nume_utilizator, const char* valoare) {
    //doar managerul are voie sa dea aceasta comanda
    if (strcmp(rol, "manager") != 0) {
        printf("Eroare: Doar managerul poate actualiza threshold-ul.\n");
        return;
    }
    asigura_director_district(id_district);
    char cale_cfg[256];
    snprintf(cale_cfg, sizeof(cale_cfg), "%s/district.cfg", id_district);

    struct stat st;
    //daca fisierul nu exista il creez cu permisiunile 640
    if(stat(cale_cfg, &st) == -1){
        int fd_nou = open(cale_cfg, O_WRONLY | O_CREAT, 0640);
        if(fd_nou != -1){
            close(fd_nou);
            stat(cale_cfg, &st);
        }
        else{
            perror("Eroare la crearea district.cfg");
            return;
        }
    }
    mode_t permisiuni_asteptate = S_IRUSR | S_IWUSR | S_IRGRP;
    if((st.st_mode & 0777) != permisiuni_asteptate){
        printf("Eroare: Permisiunile fisierului district.cfg au fost compromise! (nu sunt 640)\n");
        printf("Operatiune refuzata!\n");
        return;
    }
    int fd = open(cale_cfg, O_WRONLY | O_TRUNC);
    if(fd == -1){
        perror("Eroare la deschiderea district.cfg pentru scriere!");
        return;
    }
    char buffer[100];
    snprintf(buffer, sizeof(buffer), "THRESHOLD=%s\n", valoare);
    write(fd, buffer, strlen(buffer));

    close(fd);
    printf("Threshold actualizat cu succes la valoarea: %s\n", valoare);

    logare(id_district, rol, nume_utilizator, "update_threshold");
}

void sterge_district(const char* id_district, const char* rol, const char* nume_utilizator){
    if(strcmp(rol, "manager") != 0){ //verific rolul deoarece doar managerul are voie
        printf("Eroare: Doar managerul poate folosi comanda remove_district.\n");
        return;
    }
    //masura extra de securitate pentru a nu sterge / sau .. root
    if(strcmp(id_district, "/") == 0 || strcmp(id_district,"..") == 0 || strcmp(id_district, ".") == 0){
        printf("Eroare: Nu poti sterge acest director din motive de securitate!\n");
        return;
    }
    //logam operatiunea inainte de a sterge directorul deoarece altfel s ar sterge si fisierul de log
    logare(id_district, rol, nume_utilizator, "remove_district");
    //sterg linkul simbolic
    char nume_link[256];
    snprintf(nume_link, sizeof(nume_link), "active_reports-%s", id_district);
    if(unlink(nume_link) == 0){
        printf("Linkul simbolic '%s' a fost sters.\n", nume_link);
    }
    else{
        perror("Atentie! Avertisment la stergerea linkului simbolic, poate nu exista!");
    }
    //creez un proces copil pentru a sterge directorul
    pid_t pid = fork();
    if(pid < 0){ //daca fork returneaza sub 0 inseamna ca a esuat
        perror("Eroare la crearea procesului copil!");
        return;
    }
    else if (pid == 0){ //daca pid este 0 inseamna ca suntem in procesul copil
        execlp("rm", "rm", "-rf", id_district, NULL); //comanda aceasta cauta "rm" si o executa, ultimul argument trebuie sa fie NULL
        //daca executia ajunge aici inseamna ca execlp a dat eroare, pentru ca execlp inlocuieste complet codul procesului curent daca reuseste
        perror("Eroare la executia comenzii rm -rf");
        exit(1);
    }
    else{
        //suntem in procesul parinte
        int status;
        //parintele asteapta ca procesul copil sa termine treaba, adica sa se stearga folderul
        waitpid(pid, &status, 0);
        //verific daca copilul a terminat cu bine, fara erori
        if(WIFEXITED(status) && WEXITSTATUS(status) == 0){
            printf("Districtul '%s' a fost sters cu succes, cu tot continutul sau.\n", id_district);
        }
        else{
            printf("Eroare la stergerea districtului '%s'.\n", id_district);
        }
    }

}

int main(int argc, char* argv[]){
    char *rol = NULL;
    char *utilizator = NULL;
    char *comanda = NULL;
    char *district = NULL;

    for(int i = 1; i < argc; i++){
        if(strcmp(argv[i], "--role") == 0 && i + 1 < argc){
            rol = argv[++i];
        }
        else if (strcmp(argv[i], "--user") == 0 && i + 1 < argc){
            utilizator = argv[++i];
        }
        else {
            if(comanda == NULL){
                comanda = argv[i];
            }
            else if (district == NULL){
                district = argv[i];
            }
        }
    }
    if(rol == NULL || utilizator == NULL || comanda == NULL || district == NULL){
        printf("Utilizare: %s --role <inspector/manager> --user <nume> <comanda> <district>\n", argv[0]);
        return 1;
    }
    if(strcmp(comanda, "add") == 0){
        adauga_raport(district, rol, utilizator);
    }
    else if(strcmp(comanda, "list") == 0){
        listeaza_rapoarte(district, rol, utilizator);
    }
    else if(strcmp(comanda, "remove_report") == 0){
        //verific daca mai am un argument pentru id-ul raportului
        if(argc < 6){
            printf("Eroare la argumente.\n");
        }
        else{
            int id_raport = atoi(argv[argc-1]);
            sterge_raport(district, rol, utilizator, id_raport);
        }
    }
    else if(strcmp(comanda, "filter") == 0){
        if(argc < 6){
            printf("Eroare la argumente pentru filter.\n");
        }
        else{
            const char* conditie = argv[argc-1];
            filtreaza_rapoarte(district, rol, utilizator, conditie);
        }
    }
    else if(strcmp(comanda, "view") == 0){
        if(argc < 6){
            printf("Eroare la argumente pentru view.\n");
        }
        else{
            int id_raport = atoi(argv[argc-1]);
            vizualizeaza_raport(district, rol, utilizator, id_raport);
        }
    }
    else if(strcmp(comanda, "update_threshold") == 0){
        if(argc < 6){
            printf("Eroare la argumente pentru update_threshold.\n");
        }
        else{
            const char* valoare = argv[argc-1];
            actualizeaza_threshold(district, rol, utilizator, valoare);
        }
    }
    else if(strcmp(comanda, "remove_district") == 0){
        sterge_district(district, rol, utilizator);
    }
    else{
        printf("Comanda necunoscuta: %s\n", comanda);
    }
    return 0;
}
