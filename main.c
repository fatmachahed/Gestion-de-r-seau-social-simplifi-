/*
 * PROJET : Gestion de Reseau Social Simplifie (SNS) - ENSI
 * Langage : C
 * Auteur : [Votre Nom / Groupe]
 * * STRUCTURES UTILISEES :
 * - Arbre Binaire de Recherche (ABR) -> Gestion des Utilisateurs
 * - Listes Chainees -> Gestion des Relations (Amis)
 * - Piles (LIFO) -> Gestion des publications personnelles
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "sns.h"


// Déclaration de la racine de l'arbre des utilisateurs
UserNode* racine = NULL;


// ==========================================
// TACHE 1 : GESTION DES UTILISATEURS (ABR)
// ==========================================

// Fonction utilitaire pour creer un nouveau noeud utilisateur
UserNode* creer_noeud(int id, char* nom) {
    UserNode* nouveau = (UserNode*)malloc(sizeof(UserNode));
    if (nouveau != NULL) {
        nouveau->id = id;
        strcpy(nouveau->nom, nom);
        nouveau->liste_amis = NULL;
        nouveau->pile_messages = NULL;
        nouveau->left = NULL;
        nouveau->right = NULL;
    }
    return nouveau;
}
// Ajout utilisateur fichier
void ajouter_utilisateur_fichier(int id, char nom[]) {
    FILE* f = fopen("utilisateurs.bin", "ab+"); // crée si n'existe pas
    if (!f) {
        printf("Erreur : impossible d'ouvrir le fichier utilisateurs.bin\n");
        return;
    }

    fwrite(&id, sizeof(int), 1, f);
    fwrite(nom, sizeof(char), 50, f);

    fclose(f);
}


UserNode* inscription() {
    int id;
    char nom[50], mdp[50];
    int choix_role;

    printf("=== INSCRIPTION ===\n");
    printf("ID (CIN) : "); scanf("%d", &id);
    printf("Nom : "); scanf("%s", nom);
    printf("Mot de passe : "); scanf("%s", mdp);
    printf("Role (1=ADMIN, 2=SIMPLE) : "); scanf("%d", &choix_role);

    Role r = (choix_role == 1) ? ADMIN : SIMPLE;

    // Créer le noeud utilisateur
    UserNode* n = creer_noeud(id, nom);
    n->role = r;
    strcpy(n->motdepasse, mdp);

    // Essayer d’insérer dans l’arbre
    UserNode* resultat = inserer_utilisateur(racine, n);

    if (resultat != NULL) {
        racine = resultat;  // Mise à jour de la racine si insertion réussie
        printf("[SYSTEME] Utilisateur inscrit avec succes.\n");
        return n;
    } else {
        // L’insertion a échoué (ID existant)
        return NULL;
    }
}



UserNode* connexion() {
    int id;
    char mdp[50];

    printf("=== CONNEXION ===\n");
    printf("ID : "); scanf("%d", &id);
    printf("Mot de passe : "); scanf("%s", mdp);

    UserNode* u = rechercher_utilisateur(racine, id);
    if (u && strcmp(u->motdepasse, mdp) == 0) {
        printf("Connexion reussie. Bienvenue %s !\n", u->nom);
        return u;
    }
    printf("Erreur : ID ou mot de passe incorrect.\n");
    return NULL;
}

// Version modifiée pour inserer un UserNode existant
UserNode* inserer_utilisateur(UserNode* noeud, UserNode* n) {
    if (noeud == NULL) {
        sauvegarder_donnees();
        return n;
    }

    if (n->id < noeud->id) {
        noeud->left = inserer_utilisateur(noeud->left, n);
    } else if (n->id > noeud->id) {
        noeud->right = inserer_utilisateur(noeud->right, n);
    } else {
        printf("Erreur : ID %d déjà existant.\n", n->id);
        free(n);
        return NULL; // ⚠️ Retourne NULL si échec
    }

    return noeud;
}


// Recherche dans l'ABR (Retourne le pointeur vers le noeud ou NULL)
UserNode* rechercher_utilisateur(UserNode* noeud, int id) {
    if (noeud == NULL || noeud->id == id) {
        return noeud;
    }
    if (id < noeud->id) {
        return rechercher_utilisateur(noeud->left, id);
    }
    return rechercher_utilisateur(noeud->right, id);
}

// Affichage parcours infixe (pour lister les utilisateurs triés par ID)
void afficher_tout_utilisateurs(UserNode* noeud) {
    if (noeud != NULL) {
        afficher_tout_utilisateurs(noeud->left);
        printf("ID: %d | Nom: %s\n", noeud->id, noeud->nom);
        afficher_tout_utilisateurs(noeud->right);
    }
}

// ==========================================
// TACHE 2 : GESTION DES RELATIONS (Listes Chainees)
// ==========================================

// Ajouter un ami (Relation orientée : A suit B)
void ajouter_ami(int id_user, int id_ami) {
    UserNode* u = rechercher_utilisateur(racine, id_user);
    UserNode* ami = rechercher_utilisateur(racine, id_ami);

    if (u == NULL || ami == NULL) {
        printf("Erreur : Utilisateur ou Ami introuvable.\n");
        return;
    }

    if (id_user == id_ami) {
        printf("Erreur : On ne peut pas s'ajouter soi-meme.\n");
        return;
    }

    // Vérifier si la relation existe deja
    Relation* temp = u->liste_amis;
    while (temp != NULL) {
        if (temp->id_ami == id_ami) {
            printf("Info : Vous etes deja ami avec cet ID.\n");
            return;
        }
        temp = temp->next;
    }

    // Ajout en tete de liste
    Relation* nouv_rel = (Relation*)malloc(sizeof(Relation));
    nouv_rel->id_ami = id_ami;
    nouv_rel->next = u->liste_amis;
    u->liste_amis = nouv_rel;

    printf("Succes : %s suit maintenant %s.\n", u->nom, ami->nom);
}

// ==========================================
// TACHE 3 : PUBLICATION ET FLUX (Pile)
// ==========================================

void publier_message(int id_user, char* contenu) {
    UserNode* u = rechercher_utilisateur(racine, id_user);
    if (u == NULL) return;

    Message* nouv_msg = (Message*)malloc(sizeof(Message));
    strcpy(nouv_msg->contenu, contenu);
    nouv_msg->date = time(NULL);

    // Empilage (Push)
    nouv_msg->next = u->pile_messages;
    u->pile_messages = nouv_msg;

    printf("Message publie sur le mur de %s.\n", u->nom);
}

// Affiche le fil d'actualite : les messages des amis
void afficher_fil_actualite(int id_user) {
    UserNode* u = rechercher_utilisateur(racine, id_user);
    if (u == NULL) return;

    printf("\n=== FIL D'ACTUALITE DE %s ===\n", u->nom);

    Relation* rel = u->liste_amis;
    int found = 0;

    // Pour chaque ami
    while (rel != NULL) {
        UserNode* ami = rechercher_utilisateur(racine, rel->id_ami);
        if (ami != NULL) {
            // On regarde la pile de messages de l'ami
            Message* msg = ami->pile_messages;
            // On affiche juste le dernier message pour simplifier l'affichage console
            if (msg != NULL) {
                // Conversion date
                char buffer[26];
                struct tm* tm_info = localtime(&msg->date);
                strftime(buffer, 26, "%Y-%m-%d %H:%M", tm_info);

                printf("[%s] a ecrit le %s :\n   \"%s\"\n", ami->nom, buffer, msg->contenu);
                printf("-----------------------------\n");
                found = 1;
            }
        }
        rel = rel->next;
    }

    if (!found) {
        printf("Aucune publication recente de vos amis.\n");
    }
}

// ==========================================
// TACHE 4 : PERSISTANCE DES DONNEES (Fichiers)
// ==========================================


void sauvegarder_abr(UserNode* n, FILE* f) {
    if (n == NULL) {
        int null_marker = -1;
        fwrite(&null_marker, sizeof(int), 1, f);
        return;
    }

    fwrite(&n->id, sizeof(int), 1, f);
    fwrite(n->nom, sizeof(char), 50, f);
    fwrite(n->motdepasse, sizeof(char), 50, f); // <- Sauvegarde mot de passe

    sauvegarder_abr(n->left, f);
    sauvegarder_abr(n->right, f);
}

UserNode* charger_abr(FILE* f) {
    int id;
    if (fread(&id, sizeof(int), 1, f) != 1)
        return NULL;
    if (id == -1)
        return NULL;

    char nom[50];
    char mdp[50];
    fread(nom, sizeof(char), 50, f);
    fread(mdp, sizeof(char), 50, f); // <- Lecture mot de passe

    UserNode* n = creer_noeud(id, nom);
    strcpy(n->motdepasse, mdp); // <- Restaurer mot de passe

    n->left = charger_abr(f);
    n->right = charger_abr(f);

    return n;
}





void sauvegarder_donnees() {
    // 1. Sauvegarde Utilisateurs (.bin)
    FILE* f_users = fopen("utilisateurs.bin", "wb");
    if (f_users == NULL) {
        perror("Erreur ouverture utilisateurs.bin");
        return;
    }
    sauvegarder_abr(racine, f_users);
    fclose(f_users);

    // 2. Sauvegarde Relations (.txt)
    // Pour simplifier, on doit parcourir l'arbre pour ecrire les relations
    // Cette partie est complexe en recursif simple sans liste auxiliaire,
    // on va faire une simulation simple : On ouvre le fichier et on parcourt.
    FILE* f_rel = fopen("relations.txt", "w");
    if (f_rel != NULL) {
        // Fonction recursive interne pour ecrire les relations
        void ecrire_rel_recursive(UserNode* n, FILE* out) {
            if (n == NULL) return;
            Relation* r = n->liste_amis;
            while (r != NULL) {
                fprintf(out, "%d %d\n", n->id, r->id_ami);
                r = r->next;
            }
            ecrire_rel_recursive(n->left, out);
            ecrire_rel_recursive(n->right, out);
        }
        ecrire_rel_recursive(racine, f_rel);
        fclose(f_rel);
    }
    printf("[SYSTEME] Donnees sauvegardees.\n");
}

void charger_donnees() {
    FILE* f = fopen("utilisateurs.bin", "rb");
    if (f) {
        racine = charger_abr(f);
        fclose(f);
    }

    // Chargement des relations
    FILE* fr = fopen("relations.txt", "r");
    if (fr) {
        int u, a;
        while (fscanf(fr, "%d %d", &u, &a) != EOF) {
            ajouter_ami(u, a);
        }
        fclose(fr);
    }

    printf("[SYSTEME] Donnees chargees automatiquement.\n");
}


// ==========================================
// TACHE SUPPLEMENTAIRE : RECOMMANDATION D'AMIS
// ==========================================
/* * Remarque demandée : Améliorer le traitement.
 * Objectif : Suggérer des amis ("Les amis de mes amis sont mes amis")
 * Algorithme : Si A est ami avec B, et B est ami avec C (et A!=C), suggérer C à A.
 */
void suggerer_amis(int id_user) {
    UserNode* user = rechercher_utilisateur(racine, id_user);
    if (user == NULL) return;

    printf("\n=== SUGGESTIONS D'AMIS POUR %s ===\n", user->nom);
    int suggestion_trouvee = 0;

    // Parcourir les amis directs (Niveau 1)
    Relation* r1 = user->liste_amis;
    while (r1 != NULL) {
        UserNode* ami_direct = rechercher_utilisateur(racine, r1->id_ami);

        if (ami_direct != NULL) {
            // Parcourir les amis de l'ami (Niveau 2)
            Relation* r2 = ami_direct->liste_amis;
            while (r2 != NULL) {
                // Vérifier que ce n'est pas moi-même ET que je ne suis pas déjà ami
                if (r2->id_ami != user->id) {
                    // Vérif est-ce que je suis déjà ami avec lui ?
                    int deja_ami = 0;
                    Relation* verif = user->liste_amis;
                    while(verif != NULL) {
                        if(verif->id_ami == r2->id_ami) { deja_ami = 1; break; }
                        verif = verif->next;
                    }

                    if (!deja_ami) {
                        UserNode* sugg = rechercher_utilisateur(racine, r2->id_ami);
                        if (sugg != NULL) {
                            printf(" -> %s (Ami de %s)\n", sugg->nom, ami_direct->nom);
                            suggestion_trouvee = 1;
                        }
                    }
                }
                r2 = r2->next;
            }
        }
        r1 = r1->next;
    }

    if (!suggestion_trouvee) printf("Aucune suggestion disponible pour le moment.\n");
}



// ==========================================
// LIBERERE DE L'ESPACE
// ==========================================

void liberer_relations(Relation* liste) {
    Relation* tmp;
    while (liste != NULL) {
        tmp = liste;
        liste = liste->next;
        free(tmp);
    }
}

void liberer_messages(Message* pile) {
    Message* tmp;
    while (pile != NULL) {
        tmp = pile;
        pile = pile->next;
        free(tmp);
    }
}

// Trouver le minimum du sous-arbre droit
UserNode* trouver_min(UserNode* noeud) {
    while (noeud != NULL && noeud->left != NULL) {
        noeud = noeud->left;
    }
    return noeud;
}

// ==========================================
// SUPPRESSION D’UN UTILISATEUR DANS L’ABR
// ==========================================

UserNode* supprimer_utilisateur(UserNode* noeud, int id) {
    if (noeud == NULL) {
        printf("Utilisateur %d introuvable.\n", id);
        return NULL;
    }

    if (id < noeud->id) {
        noeud->left = supprimer_utilisateur(noeud->left, id);
    }
    else if (id > noeud->id) {
        noeud->right = supprimer_utilisateur(noeud->right, id);
    }
    else {
        // === Utilisateur trouvé ===

        // Cas 1 : feuille
        if (noeud->left == NULL && noeud->right == NULL) {
            liberer_relations(noeud->liste_amis);
            liberer_messages(noeud->pile_messages);
            printf("Utilisateur %d supprime avec succes.\n", noeud->id);
            free(noeud);
            return NULL;
        }

        // Cas 2 : un seul enfant
        else if (noeud->left == NULL || noeud->right == NULL) {
            UserNode* enfant = (noeud->left != NULL) ? noeud->left : noeud->right;

            liberer_relations(noeud->liste_amis);
            liberer_messages(noeud->pile_messages);
            printf("Utilisateur %d supprime avec succes.\n", noeud->id);
            free(noeud);

            return enfant;
        }

        // Cas 3 : deux enfants → remplacer par le successeur
        else {
            UserNode* succ = trouver_min(noeud->right);

            // Copier ID + nom du successeur
            noeud->id = succ->id;
            strcpy(noeud->nom, succ->nom);

            // Supprimer le successeur
            noeud->right = supprimer_utilisateur(noeud->right, succ->id);
        }
    }

    return noeud;
}



// ==========================================
// MENUS
// ==========================================
void menu_admin(UserNode* user) {
    int choix;
    do {
        printf("\n=== TABLEAU DE BORD ADMINISTRATEUR (%s) ===\n", user->nom);
        printf("1. Lister les utilisateurs\n");
        printf("2. Supprimer un utilisateur\n");
        printf("3. Creer un utilisateur\n");
        printf("4. Sauvegarder et Quitter\n");
        printf("5. Se deconnecter\n");
        printf("Votre choix : ");
        scanf("%d", &choix);

        switch(choix) {
            case 1: afficher_tout_utilisateurs(racine); break;
            case 2:
                {
                    int id_suppr;
                    printf("ID a supprimer : "); scanf("%d", &id_suppr);
                    racine = supprimer_utilisateur(racine, id_suppr);
                } break;
            case 3: inscription(); break;
            case 4: sauvegarder_donnees(); exit(0); break;
            case 5:    system("cls"); break; // Se déconnecter
            default: printf("Choix invalide.\n"); break;
        }
    } while(choix != 5);
}



void menu_simple(UserNode* user) {
    int choix;
    do {
        printf("\n=== TABLEAU DE BORD UTILISATEUR (%s) ===\n", user->nom);
        printf("1. Voir mes amis\n");
        printf("2. Suivre un utilisateur\n");
        printf("3. Publier un message\n");
        printf("4. Voir mon fil d'actualite\n");
        printf("5. Suggestions d'amis\n");
        printf("6. Sauvegarder et Quitter\n");
        printf("7. Se deconnecter\n");
        printf("Votre choix : ");
        scanf("%d", &choix);

        switch(choix) {
            case 1:
                {
                    Relation* r = user->liste_amis;
                    printf("--- Mes Amis ---\n");
                    while(r) {
                        UserNode* ami = rechercher_utilisateur(racine, r->id_ami);
                        if(ami) printf("%s (ID:%d)\n", ami->nom, ami->id);
                        r = r->next;
                    }
                } break;
            case 2:
                {
                    int id_suivre;
                    printf("ID a suivre : "); scanf("%d", &id_suivre);
                    ajouter_ami(user->id, id_suivre);
                } break;
            case 3:
                {
                    char msg[256];
                    printf("Message : "); scanf("%s", msg);
                    publier_message(user->id, msg);
                } break;
            case 4: afficher_fil_actualite(user->id); break;
            case 5: suggerer_amis(user->id); break;
            case 6: sauvegarder_donnees(); exit(0); break;
            case 7:    system("cls"); break; // Se déconnecter
            default: printf("Choix invalide.\n"); break;
        }
    } while(choix != 7);
}

/*
int main() {
    int choix_principal;
    UserNode* current = NULL;

    charger_donnees();

    do {
        printf("\n=== RESEAU SOCIAL SIMPLIFIE (ENSI) ===\n");
        printf("1. Se connecter\n");
        printf("2. S'inscrire\n");
        printf("3. Sauvegarder et Quitter\n");
        printf("Votre choix : ");
        scanf("%d", &choix_principal);

        switch(choix_principal) {
            case 1:
                system("cls");
                current = connexion();
                if(current) {
                    system("cls");
                    if(current->role == ADMIN)
                        menu_admin(current);
                    else
                        menu_simple(current);
                }
                break;
            case 2:
                current = inscription();
                break;
            case 3:
                sauvegarder_donnees();
                printf("Donnees sauvegardees. Au revoir !\n");
                exit(0);
            default:
                printf("Choix invalide.\n");
        }
    } while(1);

    return 0;
}
*/




