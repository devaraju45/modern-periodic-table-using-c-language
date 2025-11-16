#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE 1024
#define MAX_ELEM 200   

typedef struct {
    int atomic_no;
    char name[128];
    char symbol[16];
    char electronic_config[128];
    char discoverer[256];
    char group[128];
    char typical_charge[64];
} Element;

Element elements[MAX_ELEM];
int elem_count = 0;

/* trim in-place */
static void trim(char *s) {
    char *p = s;
    while (*p && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    /* trim end */
    int len = strlen(s);
    while (len > 0 && (s[len-1] == ' ' || s[len-1] == '\t' || s[len-1] == '\r' || s[len-1] == '\n')) {
        s[len-1] = '\0';
        len--;
    }
}
static int ci_equal(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++; b++;
    }
    return (*a == '\0' && *b == '\0');
}
static void parse_csv_line(char *line, char **fields, int max_fields) {
    int i = 0;
    char *p = line;
    while (*p && i < max_fields) {
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '"') {
            p++;
            fields[i++] = p;
            /* find closing quote */
            char *q = p;
            while (*q) {
                if (*q == '"' && (*(q+1) == ',' || *(q+1) == '\0' || *(q+1) == '\r' || *(q+1) == '\n')) {
                    *q = '\0';
                    p = q + 1;
                    if (*p == ',') p++;
                    break;
                } else if (*q == '"' && *(q+1) == '"') {
                    /* double quote inside field: collapse to one quote */
                    memmove(q, q+1, strlen(q+1)+1);
                    q++;
                } else {
                    q++;
                }
            }
        } else {
            fields[i++] = p;
            /* find next comma */
            char *q = p;
            while (*q && *q != ',') q++;
            if (*q == ',') {
                *q = '\0';
                p = q + 1;
            } else {
                p = q;
            }
        }
    }
    /* trim leftover fields */
    for (int j = 0; j < i; ++j) trim(fields[j]);
}

/* Load CSV file (simple parser). Returns 0 on success */
int load_csv(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) {
        perror("fopen");
        return -1;
    }
    char line[MAX_LINE];
    /* read header line */
    if (!fgets(line, sizeof(line), f)) {
        fclose(f);
        return -1;
    }
    /* iterate lines */
    elem_count = 0;
    while (fgets(line, sizeof(line), f)) {
        if (elem_count >= MAX_ELEM) break;
        /* skip empty lines */
        char *tmp = line;
        while (*tmp == ' ' || *tmp == '\t' || *tmp == '\r' || *tmp == '\n') tmp++;
        if (*tmp == '\0') continue;

        char *fields[16];
        for (int k=0;k<16;k++) fields[k] = NULL;
        parse_csv_line(line, fields, 7); /* we only need first 7 fields */

        /* expected fields: atomic_no,name,symbol,electronic_config,discoverer,group,typical_charge */
        if (!fields[0] || !fields[1]) continue; /* skip malformed lines */

        Element e;
        memset(&e, 0, sizeof(e));
        e.atomic_no = atoi(fields[0]);
        strncpy(e.name, fields[1], sizeof(e.name)-1);
        if (fields[2]) strncpy(e.symbol, fields[2], sizeof(e.symbol)-1);
        if (fields[3]) strncpy(e.electronic_config, fields[3], sizeof(e.electronic_config)-1);
        if (fields[4]) strncpy(e.discoverer, fields[4], sizeof(e.discoverer)-1);
        if (fields[5]) strncpy(e.group, fields[5], sizeof(e.group)-1);
        if (fields[6]) strncpy(e.typical_charge, fields[6], sizeof(e.typical_charge)-1);

        trim(e.name); trim(e.symbol); trim(e.electronic_config); trim(e.discoverer); trim(e.group); trim(e.typical_charge);

        elements[elem_count++] = e;
    }
    fclose(f);
    return 0;
}

Element *find_by_atomic(int atomic_no) {
    for (int i = 0; i < elem_count; ++i) {
        if (elements[i].atomic_no == atomic_no) return &elements[i];
    }
    return NULL;
}
Element *find_by_name(const char *name) {
    for (int i = 0; i < elem_count; ++i) {
        if (ci_equal(elements[i].name, name)) return &elements[i];
    }
    return NULL;
}
Element *find_by_symbol(const char *sym) {
    for (int i = 0; i < elem_count; ++i) {
        if (ci_equal(elements[i].symbol, sym)) return &elements[i];
    }
    return NULL;
}

void print_element(const Element *e) {
    if (!e) return;
    printf("\n--- Element details ---\n");
    printf("Atomic number : %d\n", e->atomic_no);
    printf("Name          : %s\n", e->name);
    printf("Symbol        : %s\n", e->symbol);
    printf("Electronic config : %s\n", e->electronic_config);
    printf("Discoverer / discovery info : %s\n", e->discoverer);
    printf("Group / family : %s\n", e->group);
    printf("Typical ionic charge(s) : %s\n", e->typical_charge);
    printf("Charge of electron (constant) : -1.602176634e-19 C\n");
    printf("------------------------\n\n");
}

int main(void) {
    printf("Loading elements from elements.csv ...\n");
    if (load_csv("elements.csv") != 0) {
        fprintf(stderr, "Error: failed to load elements.csv. Make sure file exists and is readable.\n");
        return 1;
    }
    printf("Loaded %d elements.\n", elem_count);

    while (1) {
        printf("Lookup by: (1) atomic number  (2) name  (3) symbol  (0) exit\n");
        printf("Enter choice: ");
        int ch;
        if (scanf("%d", &ch) != 1) {
            while (getchar() != '\n');
            printf("Invalid input\n");
            continue;
        }
        if (ch == 0) break;
        if (ch == 1) {
            int z;
            printf("Enter atomic number: ");
            if (scanf("%d", &z) != 1) { while (getchar() != '\n'); continue; }
            Element *e = find_by_atomic(z);
            if (e) print_element(e);
            else printf("Not found\n");
        } else if (ch == 2) {
            char name[128];
            printf("Enter element name: ");
            scanf("%127s", name);
            Element *e = find_by_name(name);
            if (e) print_element(e);
            else printf("Not found (case-insensitive exact name match required)\n");
        } else if (ch == 3) {
            char sym[16];
            printf("Enter symbol: ");
            scanf("%15s", sym);
            Element *e = find_by_symbol(sym);
            if (e) print_element(e);
            else printf("Not found\n");
        } else {
            printf("Unknown choice\n");
        }
    }
    printf("Goodbye\n");
    return 0;
}
