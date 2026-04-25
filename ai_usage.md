# Utilizare AI - Faza 1

AI folosit: Gemini
Data: 25.04.2026

# Promptul folosit:
salut! am nevoie de ajutor pentru un proiect in C la facultate. am urmatoarea structura pentru un raport:
typedef struct {
    int id_raport;
    char nume_inspector[50];
    float latitudine, longitudine;
    char categorie_problema[10];
    int nivel_severitate;
    time_t timestamp;
    char descriere[100];
} Raport;

te rog sa imi generezi doua functii in C, exact cu semnaturile astea:

int parse_condition(const char *input, char *field, char *op, char *value);
functia asta trebuie sa primeasca un sir de caractere input de forma "field:operator:value" (ex: "severity:>=:2") si sa il imparta in cele trei componente (field, op, value). returneaza 1 daca a mers si 0 in caz de eroare.

int match_condition(Raport *r, const char *field, const char *op, const char *value);
functia asta primeste o structura Raport si cele trei chestii extrase mai sus. trebuie sa verifice daca raportul respecta conditia. operatorii pe care trebuie sa ii suporte sunt: ==, !=, <, <=, >, >=.

campurile pe care trebuie sa le compare sunt:

"severity" (int)
"category" (string)
"inspector" (string)
"timestamp" (time_t / long int)

ai grija, pentru string-uri, o sa suporte doar operatorii == si != folosind strcmp. returneaza 1 daca conditia e indeplinita si 0 altfel. vezi sa transformi valoarea din value in tipul corect inainte sa faci comparatia.


# Codul generat de AI:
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

# Ce am invatat:
Am inteles cum sa ma folosesc de strchr pentru a gasi separatori (de ex. :) intr-un sir si cum pot sa extrag subsiruri folosind operatii cu pointeri. De asemenea, am vazut clar de ce trebuie neaparat sa convertesc stringurile extrase inapoi in tipurile lor de date specifice din C (de ex. atoi pentru int si atol pentru time_t) inainte de a le compara cu ce am in structura Raport. Codul pe care l-a generat a fost ok, nu a necesitat sa modific mare lucru la el si s-a integrat perfect in logica pe care o aveam deja facuta in program.
