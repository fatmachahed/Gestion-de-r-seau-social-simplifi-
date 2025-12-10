// sns.h
#ifndef SNS_H
#define SNS_H

typedef enum { ADMIN, SIMPLE } Role;

typedef struct Relation {
    int id_ami;
    struct Relation* next;
} Relation;

typedef struct Message {
    char contenu[256];
    time_t date;
    struct Message* next;
} Message;

typedef struct UserNode {
    int id;
    char nom[50];
    char motdepasse[50];
    Role role;
    Relation* liste_amis;
    Message* pile_messages;
    struct UserNode *left;
    struct UserNode *right;
} UserNode;

// Racine de l'arbre global
extern UserNode* racine;

// Prototypes des fonctions
UserNode* inserer_utilisateur(UserNode* noeud, UserNode* n);
UserNode* creer_noeud(int id, char* nom);
UserNode* rechercher_utilisateur(UserNode* noeud, int id);

void sauvegarder_donnees();
void charger_donnees();

void ajouter_ami(int id_user, int id_ami);
void publier_message(int id_user, char* contenu);
void afficher_fil_actualite(int id_user);
void suggerer_amis(int id_user);

void liberer_relations(Relation* liste);
void liberer_messages(Message* pile);

UserNode* supprimer_utilisateur(UserNode* noeud, int id);
UserNode* trouver_min(UserNode* noeud);

#endif
