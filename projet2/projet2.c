#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <signal.h>

#define READ 0
#define WRITE 1
#define INITIAL_VALUE 10

void afficher_menu() {
    printf("\n==========================================\n");
    printf("   SIMULATEUR D'ANNEAU DE PROCESSUS\n");
    printf("==========================================\n");
    printf("1. Créer un anneau de n processus\n");
    printf("2. Compter le nombre de processus\n");
    printf("3. Faire circuler un message (valeur 10)\n");
    printf("4. Calculer la somme des PID\n");
    printf("5. Élire le processus avec le plus grand PID\n");
    printf("0. Quitter\n");
    printf("Choix: ");
}

// 1. Création simple de l'anneau
void creer_anneau(int n) {
    int pipes[n][2];
    pid_t pids[n];
    
    printf("\n--- Création d'un anneau avec %d processus ---\n", n);
    
    for (int i = 0; i < n; i++) pipe(pipes[i]);
    
    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        
        if (pids[i] == 0) {
            for (int j = 0; j < n; j++) {
                if (j != i) close(pipes[j][READ]);
                if (j != (i - 1 + n) % n) close(pipes[j][WRITE]);
            }
            
            printf("  Processus %d créé (PID: %d)\n", i, getpid());
            fflush(stdout);
            pause();
            exit(0);
        }
    }
    
    printf("\nAppuyez sur Entrée pour terminer...\n");
    getchar();
    
    for (int i = 0; i < n; i++) {
        kill(pids[i], SIGTERM);
        wait(NULL);
    }
}

// 2. Comptage simple des processus
void compter_processus(int n) {
    int pipes[n][2];
    pid_t pids[n];
    int compteur;
    
    printf("\n--- Comptage des %d processus ---\n", n);
    
    for (int i = 0; i < n; i++) pipe(pipes[i]);
    
    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        
        if (pids[i] == 0) {
            for (int j = 0; j < n; j++) {
                if (j != i) close(pipes[j][READ]);
                if (j != (i - 1 + n) % n) close(pipes[j][WRITE]);
            }
            
            if (i == 0) {
                write(pipes[(i - 1 + n) % n][WRITE], "1", 2);
                read(pipes[i][READ], &compteur, sizeof(int));
                printf("  Nombre total de processus: %d\n", compteur);
            } else {
                read(pipes[i][READ], &compteur, sizeof(int));
                compteur++;
                write(pipes[(i - 1 + n) % n][WRITE], &compteur, sizeof(int));
            }
            exit(0);
        }
    }
    
    for (int i = 0; i < n; i++) wait(NULL);
}

// 3. Circulation simple de message
void message_ring(int n) {
    int pipes[n][2];
    pid_t pids[n];
    int message;
    
    printf("\n--- Circulation message (valeur initiale %d) ---\n", INITIAL_VALUE);
    
    for (int i = 0; i < n; i++) pipe(pipes[i]);
    
    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        
        if (pids[i] == 0) {
            for (int j = 0; j < n; j++) {
                if (j != i) close(pipes[j][READ]);
                if (j != (i - 1 + n) % n) close(pipes[j][WRITE]);
            }
            
            if (i == 0) {
                message = INITIAL_VALUE;
                printf("  P%d initie avec %d\n", i, message);
                write(pipes[(i - 1 + n) % n][WRITE], &message, sizeof(int));
                
                while (1) {
                    read(pipes[i][READ], &message, sizeof(int));
                    printf("  P%d reçu: %d\n", i, message);
                    
                    if (message == 0) {
                        write(pipes[(i - 1 + n) % n][WRITE], &message, sizeof(int));
                        break;
                    }
                    
                    message--;
                    printf("  P%d transmet: %d\n", i, message);
                    write(pipes[(i - 1 + n) % n][WRITE], &message, sizeof(int));
                }
            } else {
                while (1) {
                    read(pipes[i][READ], &message, sizeof(int));
                    printf("  P%d reçu: %d\n", i, message);
                    write(pipes[(i - 1 + n) % n][WRITE], &message, sizeof(int));
                    if (message == 0) break;
                }
            }
            exit(0);
        }
    }
    
    for (int i = 0; i < n; i++) wait(NULL);
}

// 4. Somme des PID - Version simple et correcte
void somme_pid(int n) {
    int pipes[n][2];
    pid_t pids[n];
    int somme = 0;
    int pid_recu;
    
    printf("\n--- Calcul somme des PID ---\n");
    
    for (int i = 0; i < n; i++) pipe(pipes[i]);
    
    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        
        if (pids[i] == 0) {
            for (int j = 0; j < n; j++) {
                if (j != i) close(pipes[j][READ]);
                if (j != (i - 1 + n) % n) close(pipes[j][WRITE]);
            }
            
            int my_pid = getpid();
            printf("  P%d (PID: %d)\n", i, my_pid);
            
            if (i == 0) {
                // Initiateur: envoie son PID et collecte les autres
                write(pipes[(i - 1 + n) % n][WRITE], &my_pid, sizeof(int));
                
                somme = my_pid;
                for (int j = 1; j < n; j++) {
                    read(pipes[i][READ], &pid_recu, sizeof(int));
                    printf("  P0 reçu PID: %d\n", pid_recu);
                    somme += pid_recu;
                }
                
                printf("  SOMME TOTALE: %d\n", somme);
                
                // Signal de fin
                int fin = -1;
                write(pipes[(i - 1 + n) % n][WRITE], &fin, sizeof(int));
                
            } else {
                while (1) {
                    read(pipes[i][READ], &pid_recu, sizeof(int));
                    
                    if (pid_recu == -1) {  // Signal de fin
                        write(pipes[(i - 1 + n) % n][WRITE], &pid_recu, sizeof(int));
                        break;
                    }
                    
                    // Transmet le PID reçu
                    write(pipes[(i - 1 + n) % n][WRITE], &pid_recu, sizeof(int));
                    
                    // Envoie son propre PID
                    write(pipes[(i - 1 + n) % n][WRITE], &my_pid, sizeof(int));
                }
            }
            exit(0);
        }
    }
    
    for (int i = 0; i < n; i++) wait(NULL);
}

// 5. Élection du plus grand PID - Version simple et correcte
void election(int n) {
    int pipes[n][2];
    pid_t pids[n];
    int message;
    
    printf("\n--- Élection du plus grand PID ---\n");
    
    for (int i = 0; i < n; i++) pipe(pipes[i]);
    
    for (int i = 0; i < n; i++) {
        pids[i] = fork();
        
        if (pids[i] == 0) {
            for (int j = 0; j < n; j++) {
                if (j != i) close(pipes[j][READ]);
                if (j != (i - 1 + n) % n) close(pipes[j][WRITE]);
            }
            
            int my_pid = getpid();
            printf("  P%d créé (PID: %d)\n", i, my_pid);
            
            if (i == 0) {
                // Initiateur: commence l'élection
                write(pipes[(i - 1 + n) % n][WRITE], &my_pid, sizeof(int));
            }
            
            while (1) {
                read(pipes[i][READ], &message, sizeof(int));
                
                if (message == -1) {  // Signal de fin
                    write(pipes[(i - 1 + n) % n][WRITE], &message, sizeof(int));
                    break;
                }
                
                if (message == my_pid) {
                    printf("\n>>> P%d (PID: %d) est ÉLU ! <<<\n\n", i, my_pid);
                    int fin = -1;
                    write(pipes[(i - 1 + n) % n][WRITE], &fin, sizeof(int));
                    break;
                }
                else if (message > my_pid) {
                    printf("  P%d transmet PID plus grand: %d\n", i, message);
                    write(pipes[(i - 1 + n) % n][WRITE], &message, sizeof(int));
                }
                else {  // message < my_pid
                    printf("  P%d transmet son PID: %d (plus grand)\n", i, my_pid);
                    write(pipes[(i - 1 + n) % n][WRITE], &my_pid, sizeof(int));
                }
            }
            exit(0);
        }
    }
    
    for (int i = 0; i < n; i++) wait(NULL);
}

int main() {
    int choix, n;
    
    while (1) {
        afficher_menu();
        scanf("%d", &choix);
        getchar();
        
        if (choix == 0) {
            printf("Au revoir!\n");
            break;
        }
        
        if (choix >= 1 && choix <= 5) {
            printf("Nombre de processus: ");
            scanf("%d", &n);
            getchar();
            
            if (n < 2) {
                printf("Erreur: minimum 2 processus\n");
                continue;
            }
            
            switch(choix) {
                case 1: creer_anneau(n); break;
                case 2: compter_processus(n); break;
                case 3: message_ring(n); break;
                case 4: somme_pid(n); break;
                case 5: election(n); break;
            }
        } else {
            printf("Choix invalide!\n");
        }
    }
    
    return 0;
}