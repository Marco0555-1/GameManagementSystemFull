#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_GAMES       100
#define MAX_NAME_LEN    64
#define TOTAL_MEM_GB    1024.0f
#define FILE_AVAILABLE  "available_games.csv"
#define FILE_INSTALLED  "installed_games.csv"

// TASK 4: Colors - Targeted use of ANSI codes to highlight specific elements only
#define R        "\033[0m"
#define BOLD     "\033[1m"
#define CYAN     "\033[36m"
#define YELLOW   "\033[33m"
#define GREEN    "\033[32m"
#define RED      "\033[31m"
#define MAGENTA  "\033[35m"
#define WHITE    "\033[37m"

// TASK 4: Structs - Using C structs to organize all game and list data
typedef struct {
    char  name[MAX_NAME_LEN];
    float size_gb;
} Game;

typedef struct {
    Game  games[MAX_GAMES];
    int   count;
    float used_gb;
} GameList;

GameList installed;
GameList available;

void clear_screen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void print_line(void)      { printf("==========================================================\n"); }
void print_thin_line(void) { printf("----------------------------------------------------------\n"); }
void press_enter(void)     { printf("\n  Press " WHITE "ENTER" R " to go back..."); getchar(); }
void flush_stdin(void)     { int c; while ((c = getchar()) != '\n' && c != EOF); }

void trim_newline(char *s) {
    size_t n = strlen(s);
    if (n && s[n-1] == '\n') s[--n] = '\0';
    if (n && s[n-1] == '\r') s[--n] = '\0';
}

void trim_spaces(char *s) {
    int n = (int)strlen(s);
    while (n > 0 && s[n-1] == ' ') s[--n] = '\0';
    int st = 0;
    while (s[st] == ' ') st++;
    if (st > 0) memmove(s, s + st, strlen(s + st) + 1);
}

int icmp(const char *a, const char *b) {
    while (*a && *b) {
        int d = tolower((unsigned char)*a) - tolower((unsigned char)*b);
        if (d) return d;
        a++; b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

// TASK 4: Functions - Core logic is extracted into separate, reusable functions
int gamelist_find(const GameList *L, const char *name) {
    for (int i = 0; i < L->count; i++)
        if (icmp(L->games[i].name, name) == 0)
            return i;
    return -1;
}

int gamelist_add(GameList *L, Game g) {
    if (L->count >= MAX_GAMES) return 0;
    L->games[L->count++] = g;
    L->used_gb += g.size_gb;
    return 1;
}

int gamelist_remove(GameList *L, int idx) {
    if (idx < 0 || idx >= L->count) return 0;
    L->used_gb -= L->games[idx].size_gb;
    for (int i = idx; i < L->count - 1; i++)
        L->games[i] = L->games[i + 1];
    L->count--;
    return 1;
}

int cmp_name(const void *a, const void *b) {
    return icmp(((Game *)a)->name, ((Game *)b)->name);
}

int cmp_size(const void *a, const void *b) {
    float d = ((Game *)a)->size_gb - ((Game *)b)->size_gb;
    return (d > 0) - (d < 0);
}

GameList gamelist_sort(const GameList *L, int mode) {
    GameList tmp = *L;
    if      (mode == 1) qsort(tmp.games, tmp.count, sizeof(Game), cmp_name);
    else if (mode == 2) qsort(tmp.games, tmp.count, sizeof(Game), cmp_size);
    return tmp;
}

int game_can_install(const Game *g) {
    if (gamelist_find(&installed, g->name) != -1) return -1;
    if (g->size_gb > TOTAL_MEM_GB - installed.used_gb)  return -2;
    if (installed.count >= MAX_GAMES)                    return -3;
    return 0;
}

int load_csv(const char *filename, GameList *L) {
    FILE *fp = fopen(filename, "r");
    if (!fp) return -1;

    L->count   = 0;
    L->used_gb = 0.0f;

    char line[128];
    while (fgets(line, sizeof(line), fp)) {
        trim_newline(line);
        if (!line[0] || line[0] == '#') continue;

        char *last_comma = strrchr(line, ',');
        if (!last_comma) continue;

        *last_comma = '\0';
        Game g;
        strncpy(g.name, line, MAX_NAME_LEN - 1);
        g.name[MAX_NAME_LEN - 1] = '\0';
        g.size_gb = (float)atof(last_comma + 1);
        gamelist_add(L, g);
    }
    fclose(fp);
    return L->count;
}

// TASK 3: Write to File(s) - This function ensures data persistence by saving to disk
int save_csv(const char *filename, const GameList *L) {
    FILE *fp = fopen(filename, "w");
    if (!fp) return 0;
    fprintf(fp, "# Console Game Management System - %s\n# Format: name,size_gb\n", filename);
    for (int i = 0; i < L->count; i++)
        fprintf(fp, "%s,%.2f\n", L->games[i].name, L->games[i].size_gb);
    fclose(fp);
    return 1;
}

void write_default_available(void) {
    FILE *fp = fopen(FILE_AVAILABLE, "w");
    if (!fp) { fprintf(stderr, "ERROR: Cannot create %s\n", FILE_AVAILABLE); return; }
    fprintf(fp,
        "# Console Game Management System - available_games.csv\n"
        "# Format: name,size_gb\n"
        "Cyberpunk 2077,70.00\nThe Witcher 3,50.00\n"
        "Red Dead Redemption 2,150.00\nGod of War,45.00\n"
        "Elden Ring,60.00\nFIFA 25,55.00\nCall of Duty MW3,125.00\n"
        "Minecraft,3.50\nGTA V,95.00\nHogwarts Legacy,76.00\n"
        "Spider-Man 2,75.00\nStarfield,130.00\nBaldurs Gate 3,122.00\n"
        "Forza Horizon 5,103.00\nHades II,15.00\n");
    fclose(fp);
    printf("  " GREEN "[FILE]" R " Created catalogue: " MAGENTA "%s" R "\n", FILE_AVAILABLE);
}

void write_default_installed(void) {
    FILE *fp = fopen(FILE_INSTALLED, "w");
    if (!fp) { fprintf(stderr, "ERROR: Cannot create %s\n", FILE_INSTALLED); return; }
    fprintf(fp,
        "# Console Game Management System - installed_games.csv\n"
        "# Format: name,size_gb\n"
        "Minecraft,3.50\nGod of War,45.00\n");
    fclose(fp);
    printf("  " GREEN "[FILE]" R " Created installed list: " MAGENTA "%s" R "\n", FILE_INSTALLED);
}

void init_data(void) {
    if (load_csv(FILE_AVAILABLE, &available) < 0) {
        write_default_available();
        if (load_csv(FILE_AVAILABLE, &available) < 0)
            { fprintf(stderr, "FATAL: cannot read %s\n", FILE_AVAILABLE); exit(1); }
    }
    if (load_csv(FILE_INSTALLED, &installed) < 0) {
        write_default_installed();
        if (load_csv(FILE_INSTALLED, &installed) < 0)
            { fprintf(stderr, "FATAL: cannot read %s\n", FILE_INSTALLED); exit(1); }
    }
}

// TASK 4: Validations - Prompts use explicit format instructions and input loops
int read_menu_choice(int max) {
    int v;
    while (1) {
        if (scanf("%d", &v) == 1 && v >= 0 && v <= max) {
            flush_stdin();
            return v;
        }
        flush_stdin();
        printf("  " RED "!" R " " WHITE "Invalid." R
               " Enter a number " YELLOW "[0-%d]" R ": ", max);
    }
}

void read_game_name(char *buf, int bufsize) {
    while (1) {
        fgets(buf, bufsize, stdin);
        trim_newline(buf);
        trim_spaces(buf);
        if (strlen(buf) > 0) return;
        printf("  " RED "!" R " " WHITE "Name cannot be empty." R
               " Game name " YELLOW "(text, max %d characters)" R ": ",
               bufsize - 1);
    }
}

float read_game_size(void) {
    float v;
    while (1) {
        if (scanf("%f", &v) == 1 && v > 0.0f && v <= TOTAL_MEM_GB) {
            flush_stdin();
            return v;
        }
        flush_stdin();
        printf("  " RED "!" R " " WHITE "Invalid size." R
               " Size in GB " YELLOW "(e.g. 45.50, range 0.01-%.0f)" R ": ",
               TOTAL_MEM_GB);
    }
}

void print_banner(void) {
    print_line();
    printf(BOLD "        CONSOLE GAME MANAGEMENT SYSTEM" R "\n");
    print_line();
    printf("  Storage : " YELLOW "%.0f GB" R " total"
           "  |  " RED    "%.2f GB" R " used"
           "  |  " GREEN  "%.2f GB" R " free\n",
           TOTAL_MEM_GB, installed.used_gb, TOTAL_MEM_GB - installed.used_gb);
    print_line();
}

void submenu_header(const char *title) {
    clear_screen();
    print_banner();
    printf("\n  " BOLD "[ %s ]" R "\n", title);
    print_thin_line();
}

void print_game_table(const GameList *L, const GameList *mark) {
    if (L->count == 0) {
        printf("  (empty list)\n");
    } else {
        printf("  %-3s  " BOLD "%-38s  %9s" R "\n", "#", "Game Name", "Size (GB)");
        print_thin_line();
        for (int i = 0; i < L->count; i++) {
            int inst = mark && gamelist_find(mark, L->games[i].name) != -1;
            // Only important elements are colored to maintain readability
            printf("  %-3d  " CYAN  "%-38s" R
                         "  " YELLOW "%9.2f" R
                         "  %s\n",
                   i + 1,
                   L->games[i].name,
                   L->games[i].size_gb,
                   inst ? GREEN "[installed]" R : "");
        }
    }
    print_thin_line();
}

// TASK 4: Functions - Submenus are separated into dedicated UI functions
void submenu_installed(void) {
    do {
        submenu_header("INSTALLED GAMES");
        printf("  Data source: " MAGENTA "%s" R "\n\n", FILE_INSTALLED);
        printf("  Sort installed games by:\n");
        printf("  [" YELLOW "1" R "]  " CYAN "Name" R "  (A to Z)\n");
        printf("  [" YELLOW "2" R "]  " YELLOW "Size" R "  (smallest first)\n");
        printf("  [" YELLOW "3" R "]  No sorting  (file order)\n");
        printf("  [" RED    "0" R "]  Back to Main Menu\n");
        print_thin_line();
        printf("  " WHITE "Choice" R " " YELLOW "[0-3]" R ": ");

        int ch = read_menu_choice(3);
        if (ch == 0) break;

        GameList sorted = gamelist_sort(&installed, ch);
        submenu_header("INSTALLED GAMES");
        printf("  Total installed: " YELLOW "%d" R " game(s)"
               "   Used: " RED "%.2f GB" R "\n\n",
               sorted.count, installed.used_gb);
        print_game_table(&sorted, NULL);
        press_enter();
    } while (1);
}

void submenu_available(void) {
    submenu_header("ALL AVAILABLE GAMES");
    printf("  Data source: " MAGENTA "%s" R "\n", FILE_AVAILABLE);
    printf("  " GREEN "[installed]" R " = already on this console\n\n");
    print_game_table(&available, &installed);
    press_enter();
}

void submenu_install(void) {
    do {
        submenu_header("INSTALL A GAME");
        printf("  Games available to install:\n\n");
        int any = 0;
        printf("  %-3s  " BOLD "%-38s  %9s" R "\n", "#", "Game Name", "Size (GB)");
        print_thin_line();
        for (int i = 0; i < available.count; i++) {
            if (gamelist_find(&installed, available.games[i].name) == -1) {
                printf("  %-3d  " CYAN   "%-38s" R
                             "  " YELLOW "%9.2f" R "\n",
                       i + 1, available.games[i].name,
                       available.games[i].size_gb);
                any = 1;
            }
        }
        if (!any)
            printf("  " GREEN "(all available games are already installed)" R "\n");
        print_thin_line();
        printf("  Free space: " GREEN "%.2f GB" R "\n",
               TOTAL_MEM_GB - installed.used_gb);
        print_thin_line();

        printf("\n  " WHITE "Game number to install" R
               " " YELLOW "[1-%d]" R
               " or " YELLOW "[0]" R " to go back: ",
               available.count);
        int ch = read_menu_choice(available.count);
        if (ch == 0) break;

        Game *g = &available.games[ch - 1];
        int   rc = game_can_install(g);

        if (rc == -1) {
            submenu_header("INSTALL A GAME");
            printf("  " RED "!" R " " CYAN "%s" R " is already installed.\n", g->name);
            press_enter(); continue;
        }
        if (rc == -2) {
            submenu_header("INSTALL A GAME");
            printf("  " RED "!" R " Not enough free space.\n"
                   "      Need  : " YELLOW "%.2f GB" R "\n"
                   "      Free  : " RED    "%.2f GB" R "\n",
                   g->size_gb, TOTAL_MEM_GB - installed.used_gb);
            press_enter(); continue;
        }
        if (rc == -3) {
            submenu_header("INSTALL A GAME");
            printf("  " RED "!" R " Installed list is full (%d games max).\n", MAX_GAMES);
            press_enter(); continue;
        }

        gamelist_add(&installed, *g);
        // TASK 3: This update satisfies the testing procedure by saving data immediately
        save_csv(FILE_INSTALLED, &installed);

        submenu_header("INSTALL A GAME");
        printf("  " GREEN "OK" R "  " CYAN "%s" R " installed successfully!\n", g->name);
        printf("       Size used : " YELLOW "%.2f GB" R "\n", g->size_gb);
        printf("       Free now  : " GREEN  "%.2f GB" R "\n",
               TOTAL_MEM_GB - installed.used_gb);
        press_enter();
    } while (1);
}

void submenu_uninstall(void) {
    do {
        submenu_header("UNINSTALL A GAME");
        if (installed.count == 0) {
            printf("  " RED "(no games are currently installed)" R "\n");
            print_thin_line(); press_enter(); break;
        }
        printf("  Currently installed games:\n\n");
        print_game_table(&installed, NULL);
        printf("  Used space: " RED "%.2f GB" R "\n", installed.used_gb);
        print_thin_line();

        printf("\n  " WHITE "Game number to uninstall" R
               " " YELLOW "[1-%d]" R
               " or " YELLOW "[0]" R " to go back: ",
               installed.count);
        int ch = read_menu_choice(installed.count);
        if (ch == 0) break;

        char rname[MAX_NAME_LEN];
        float rec = installed.games[ch - 1].size_gb;
        strncpy(rname, installed.games[ch - 1].name, MAX_NAME_LEN - 1);
        rname[MAX_NAME_LEN - 1] = '\0';

        gamelist_remove(&installed, ch - 1);
        // TASK 3: Saving after an action that modifies data
        save_csv(FILE_INSTALLED, &installed);

        submenu_header("UNINSTALL A GAME");
        printf("  " GREEN "OK" R "  " CYAN "%s" R " uninstalled.\n", rname);
        printf("       Recovered : " GREEN "%.2f GB" R "\n", rec);
        printf("       Free now  : " GREEN "%.2f GB" R "\n",
               TOTAL_MEM_GB - installed.used_gb);
        press_enter();
    } while (1);
}

void submenu_add_game(void) {
    do {
        submenu_header("ADD GAME TO CATALOGUE");
        printf("  Add a custom game to " MAGENTA "%s" R "\n", FILE_AVAILABLE);
        printf("  The new game will appear in the install list.\n\n");
        printf("  [" YELLOW "1" R "]  Add a new game\n");
        printf("  [" RED    "0" R "]  Back to Main Menu\n");
        print_thin_line();
        printf("  " WHITE "Choice" R " " YELLOW "[0-1]" R ": ");

        int ch = read_menu_choice(1);
        if (ch == 0) break;

        submenu_header("ADD GAME TO CATALOGUE  (Step 1 of 2: Name)");
        printf("  " WHITE "Game name" R " " YELLOW "(text, max %d characters)" R ": ", MAX_NAME_LEN - 1);

        char name[MAX_NAME_LEN];
        read_game_name(name, sizeof(name));

        if (gamelist_find(&available, name) != -1) {
            submenu_header("ADD GAME TO CATALOGUE");
            printf("  " RED "!" R " " CYAN "%s" R " already exists in the catalogue.\n", name);
            press_enter(); continue;
        }
        if (available.count >= MAX_GAMES) {
            submenu_header("ADD GAME TO CATALOGUE");
            printf("  " RED "!" R " Catalogue is full (%d games max).\n", MAX_GAMES);
            press_enter(); continue;
        }

        submenu_header("ADD GAME TO CATALOGUE  (Step 2 of 2: Size)");
        printf("  Game name : " CYAN "%s" R "\n\n", name);
        printf("  " WHITE "Size in GB" R " " YELLOW "(e.g. 45.50, range 0.01-%.0f)" R ": ", TOTAL_MEM_GB);

        float size = read_game_size();

        submenu_header("ADD GAME TO CATALOGUE  (Confirm)");
        printf("  Review before saving:\n\n");
        printf("    " BOLD "Name" R " : " CYAN  "%s"    R "\n", name);
        printf("    " BOLD "Size" R " : " YELLOW "%.2f GB" R "\n\n", size);
        printf("  " WHITE "Confirm?" R " [" GREEN "1" R "] Yes   [" RED "0" R "] No: ");

        int confirm = read_menu_choice(1);
        if (confirm != 1) {
            submenu_header("ADD GAME TO CATALOGUE");
            printf("  " RED "Cancelled." R " Game was NOT added.\n");
            press_enter(); continue;
        }

        Game new_game;
        strncpy(new_game.name, name, MAX_NAME_LEN - 1);
        new_game.name[MAX_NAME_LEN - 1] = '\0';
        new_game.size_gb = size;

        gamelist_add(&available, new_game);
        // TASK 3: Updating catalogue file to maintain persistence
        save_csv(FILE_AVAILABLE, &available);

        submenu_header("ADD GAME TO CATALOGUE");
        printf("  " GREEN "OK" R "  " CYAN "%s" R " (" YELLOW "%.2f GB" R ") added to catalogue!\n", name, size);
        printf("       Saved to   : " MAGENTA "%s" R "\n", FILE_AVAILABLE);
        printf("       Catalogue  : " YELLOW "%d" R " game(s) total\n", available.count);
        press_enter();
    } while (1);
}

void main_menu(void) {
    int choice;
    do {
        clear_screen();
        print_banner();
        printf("\n  " BOLD "MAIN MENU" R "\n\n");
        printf("  [" YELLOW "1" R "]  View Installed Games\n");
        printf("  [" YELLOW "2" R "]  View All Available Games\n");
        printf("  [" YELLOW "3" R "]  Install a Game\n");
        printf("  [" YELLOW "4" R "]  Uninstall a Game\n");
        printf("  [" YELLOW "5" R "]  Add Game to Catalogue\n");
        printf("  [" RED    "0" R "]  Exit\n");
        print_thin_line();
        printf("  " WHITE "Choice" R " " YELLOW "[0-5]" R ": ");

        choice = read_menu_choice(5);

        switch (choice) {
            case 1: submenu_installed(); break;
            case 2: submenu_available(); break;
            case 3: submenu_install();   break;
            case 4: submenu_uninstall(); break;
            case 5: submenu_add_game();  break;
            case 0:
                clear_screen();
                print_line();
                printf("  " GREEN "Goodbye!" R "  Data saved to " MAGENTA "%s" R "\n", FILE_INSTALLED);
                print_line();
                break;
            default: break;
        }
    } while (choice != 0);
}

int main(void) {
    memset(&installed, 0, sizeof(installed));
    memset(&available, 0, sizeof(available));
    init_data();
    printf("  " GREEN "[FILE]" R " Loaded " YELLOW "%d" R " available game(s) from " MAGENTA "%s" R "\n", available.count, FILE_AVAILABLE);
    printf("  " GREEN "[FILE]" R " Loaded " YELLOW "%d" R " installed game(s) from " MAGENTA "%s" R "\n", installed.count, FILE_INSTALLED);
    printf("\n  Press " WHITE "ENTER" R " to continue...");
    getchar();
    main_menu();
    return 0;
}