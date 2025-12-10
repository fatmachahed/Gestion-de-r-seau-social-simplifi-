// sns_gui.c
#define GTK_DISABLE_DEPRECATED
#include <gtk/gtk.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "sns.h"

//==========================================
// 1. DÉCLARATIONS GLOBALES
//==========================================
GtkWidget *window;

// Variables pour les pages de connexion/inscription
GtkWidget *login_id_entry = NULL;
GtkWidget *login_password_entry = NULL;
GtkWidget *signup_id_entry = NULL;
GtkWidget *signup_name_entry = NULL;
GtkWidget *signup_password_entry = NULL;
GtkWidget *signup_role_combo = NULL;

// Variables pour la page utilisateur
GtkTextBuffer *user_display_area = NULL;
GtkWidget *publier_entry = NULL;

// Variables pour la page admin
GtkTextBuffer *admin_display_area = NULL;
GtkWidget *admin_count_label = NULL;

int current_user_id = 0;

// Prototypes des vues
GtkWidget* creer_page_menu_principal();
GtkWidget* creer_page_connexion();
GtkWidget* creer_page_inscription();
GtkWidget* creer_page_utilisateur();
GtkWidget* creer_page_admin();
void changer_vue(GtkWidget* nouvelle_vue);

// Prototypes des callbacks
static void on_btn_connexion_page_clicked(GtkWidget *widget, gpointer data);
static void on_btn_inscription_page_clicked(GtkWidget *widget, gpointer data);
static void on_btn_retour_menu_clicked(GtkWidget *widget, gpointer data);
static void on_connexion_clicked(GtkWidget *widget, gpointer data);
static void on_inscription_clicked(GtkWidget *widget, gpointer data);
static void on_deconnexion_clicked(GtkWidget *widget, gpointer data);

// Callbacks utilisateur
static void on_publier_clicked(GtkWidget *widget, gpointer data);
static void on_suivre_ami_clicked(GtkWidget *widget, gpointer data);
static void on_afficher_fil_clicked(GtkWidget *widget, gpointer data);
static void on_lister_users_clicked(GtkWidget *widget, gpointer data);
static void on_mes_amis_clicked(GtkWidget *widget, gpointer data);
static void on_suggestions_clicked(GtkWidget *widget, gpointer data);

// Callbacks admin
static void on_admin_lister_clicked(GtkWidget *widget, gpointer data);
static void on_admin_creer_dialog_clicked(GtkWidget *widget, gpointer data);
static void on_admin_supprimer_dialog_clicked(GtkWidget *widget, gpointer data);

// Prototypes utilitaires
void sauvegarder_publications();
void charger_publications();

//==========================================
// 2. UTILITAIRES GTK
//==========================================
void afficher_sur_gtk(GtkTextBuffer *buffer, const char* texte) {
    if (!buffer) return;
    GtkTextIter iter;
    gtk_text_buffer_get_end_iter(buffer, &iter);
    gtk_text_buffer_insert(buffer, &iter, texte, -1);
}

void changer_vue(GtkWidget* nouvelle_vue) {
    gtk_window_set_child(GTK_WINDOW(window), nouvelle_vue);
}

// Compter le nombre d'utilisateurs
int compter_utilisateurs(UserNode* noeud) {
    if (!noeud) return 0;
    return 1 + compter_utilisateurs(noeud->left) + compter_utilisateurs(noeud->right);
}

//==========================================
// 3. GESTION DES PUBLICATIONS (FICHIER)
//==========================================
void sauvegarder_publications() {
    FILE *f = fopen("publications.txt", "w");
    if (!f) {
        g_print("Erreur : Impossible d'ouvrir publications.txt\n");
        return;
    }

    void sauvegarder_recursive(UserNode* n) {
        if (!n) return;

        sauvegarder_recursive(n->left);

        Message *msg = n->pile_messages;
        while (msg) {
            fprintf(f, "%d|%ld|%s\n", n->id, msg->date, msg->contenu);
            msg = msg->next;
        }

        sauvegarder_recursive(n->right);
    }

    sauvegarder_recursive(racine);
    fclose(f);
}

void charger_publications() {
    FILE *f = fopen("publications.txt", "r");
    if (!f) return;

    char ligne[512];
    while (fgets(ligne, sizeof(ligne), f)) {
        int user_id;
        long date_timestamp;
        char contenu[256];

        char *token = strtok(ligne, "|");
        if (!token) continue;
        user_id = atoi(token);

        token = strtok(NULL, "|");
        if (!token) continue;
        date_timestamp = atol(token);

        token = strtok(NULL, "\n");
        if (!token) continue;
        strncpy(contenu, token, sizeof(contenu)-1);
        contenu[sizeof(contenu)-1] = '\0';

        UserNode *u = rechercher_utilisateur(racine, user_id);
        if (u) {
            Message *new_msg = malloc(sizeof(Message));
            if (new_msg) {
                strncpy(new_msg->contenu, contenu, sizeof(new_msg->contenu)-1);
                new_msg->contenu[sizeof(new_msg->contenu)-1] = '\0';
                new_msg->date = date_timestamp;
                new_msg->next = u->pile_messages;
                u->pile_messages = new_msg;
            }
        }
    }

    fclose(f);
}

//==========================================
// 4. PAGE MENU PRINCIPAL
//==========================================
GtkWidget* creer_page_menu_principal() {
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_valign(main_box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(main_box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<span size='xx-large' weight='bold'>Réseau Social Simplifié</span>");
    gtk_box_append(GTK_BOX(main_box), title);

    GtkWidget *subtitle = gtk_label_new("Bienvenue ! Choisissez une option :");
    gtk_box_append(GTK_BOX(main_box), subtitle);

    GtkWidget *btn_connexion = gtk_button_new_with_label("Se Connecter");
    gtk_widget_set_size_request(btn_connexion, 200, 40);
    g_signal_connect(btn_connexion, "clicked", G_CALLBACK(on_btn_connexion_page_clicked), NULL);
    gtk_box_append(GTK_BOX(main_box), btn_connexion);

    GtkWidget *btn_inscription = gtk_button_new_with_label("S'inscrire");
    gtk_widget_set_size_request(btn_inscription, 200, 40);
    g_signal_connect(btn_inscription, "clicked", G_CALLBACK(on_btn_inscription_page_clicked), NULL);
    gtk_box_append(GTK_BOX(main_box), btn_inscription);

    return main_box;
}

//==========================================
// 5. PAGE CONNEXION
//==========================================
GtkWidget* creer_page_connexion() {
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_valign(main_box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(main_box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<span size='x-large' weight='bold'>Connexion</span>");
    gtk_box_append(GTK_BOX(main_box), title);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);

    GtkWidget *label_id = gtk_label_new("ID Utilisateur :");
    login_id_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(login_id_entry), "Entrez votre ID");
    gtk_grid_attach(GTK_GRID(grid), label_id, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), login_id_entry, 1, 0, 1, 1);

    GtkWidget *label_password = gtk_label_new("Mot de passe :");
    login_password_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(login_password_entry), "Entrez votre mot de passe");
    gtk_entry_set_visibility(GTK_ENTRY(login_password_entry), FALSE);
    gtk_grid_attach(GTK_GRID(grid), label_password, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), login_password_entry, 1, 1, 1, 1);

    gtk_box_append(GTK_BOX(main_box), grid);

    GtkWidget *btn_connexion = gtk_button_new_with_label("Se Connecter");
    gtk_widget_set_size_request(btn_connexion, 200, 40);
    g_signal_connect(btn_connexion, "clicked", G_CALLBACK(on_connexion_clicked), NULL);
    gtk_box_append(GTK_BOX(main_box), btn_connexion);

    GtkWidget *btn_retour = gtk_button_new_with_label("Retour");
    gtk_widget_set_size_request(btn_retour, 200, 40);
    g_signal_connect(btn_retour, "clicked", G_CALLBACK(on_btn_retour_menu_clicked), NULL);
    gtk_box_append(GTK_BOX(main_box), btn_retour);

    return main_box;
}

//==========================================
// 6. PAGE INSCRIPTION
//==========================================
GtkWidget* creer_page_inscription() {
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_valign(main_box, GTK_ALIGN_CENTER);
    gtk_widget_set_halign(main_box, GTK_ALIGN_CENTER);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<span size='x-large' weight='bold'>Inscription</span>");
    gtk_box_append(GTK_BOX(main_box), title);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);

    GtkWidget *label_id = gtk_label_new("ID Utilisateur :");
    signup_id_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(signup_id_entry), "Entrez votre ID");
    gtk_grid_attach(GTK_GRID(grid), label_id, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), signup_id_entry, 1, 0, 1, 1);

    GtkWidget *label_name = gtk_label_new("Nom :");
    signup_name_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(signup_name_entry), "Entrez votre nom");
    gtk_grid_attach(GTK_GRID(grid), label_name, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), signup_name_entry, 1, 1, 1, 1);

    GtkWidget *label_password = gtk_label_new("Mot de passe :");
    signup_password_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(signup_password_entry), "Entrez votre mot de passe");
    gtk_entry_set_visibility(GTK_ENTRY(signup_password_entry), FALSE);
    gtk_grid_attach(GTK_GRID(grid), label_password, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), signup_password_entry, 1, 2, 1, 1);

    GtkWidget *label_role = gtk_label_new("Rôle :");
    signup_role_combo = gtk_drop_down_new_from_strings((const char*[]){"Utilisateur Simple", "Administrateur", NULL});
    gtk_grid_attach(GTK_GRID(grid), label_role, 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), signup_role_combo, 1, 3, 1, 1);

    gtk_box_append(GTK_BOX(main_box), grid);

    GtkWidget *btn_inscription = gtk_button_new_with_label("S'inscrire");
    gtk_widget_set_size_request(btn_inscription, 200, 40);
    g_signal_connect(btn_inscription, "clicked", G_CALLBACK(on_inscription_clicked), NULL);
    gtk_box_append(GTK_BOX(main_box), btn_inscription);

    GtkWidget *btn_retour = gtk_button_new_with_label("Retour");
    gtk_widget_set_size_request(btn_retour, 200, 40);
    g_signal_connect(btn_retour, "clicked", G_CALLBACK(on_btn_retour_menu_clicked), NULL);
    gtk_box_append(GTK_BOX(main_box), btn_retour);

    return main_box;
}

//==========================================
// 7. PAGE UTILISATEUR SIMPLE
//==========================================
void afficher_fil_actualite_gtk() {
    if (!user_display_area) return;

    gtk_text_buffer_set_text(user_display_area, "", -1);
    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n");
    afficher_sur_gtk(user_display_area, "            FIL D'ACTUALITÉ\n");
    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n\n");

    UserNode *u = rechercher_utilisateur(racine, current_user_id);
    if (!u) {
        afficher_sur_gtk(user_display_area, "Erreur: Utilisateur introuvable.\n");
        return;
    }

    // Afficher mes publications
    afficher_sur_gtk(user_display_area, "───────────────────────────────────────────────────────\n");
    char header[150];
    snprintf(header, sizeof(header), "👤 Mes Publications (%s)\n", u->nom);
    afficher_sur_gtk(user_display_area, header);
    afficher_sur_gtk(user_display_area, "───────────────────────────────────────────────────────\n");

    Message *msg = u->pile_messages;
    if (!msg) {
        afficher_sur_gtk(user_display_area, "  Aucune publication pour le moment.\n\n");
    } else {
        while (msg) {
            struct tm *tm_info = localtime(&msg->date);
            char date_str[100];
            strftime(date_str, sizeof(date_str), "%d/%m/%Y à %H:%M", tm_info);

            char buf[400];
            snprintf(buf, sizeof(buf), "  %s\n  🕒 %s\n\n", msg->contenu, date_str);
            afficher_sur_gtk(user_display_area, buf);
            msg = msg->next;
        }
    }

    // Afficher les publications des amis
    afficher_sur_gtk(user_display_area, "───────────────────────────────────────────────────────\n");
    afficher_sur_gtk(user_display_area, "👥 Publications de mes Amis\n");
    afficher_sur_gtk(user_display_area, "───────────────────────────────────────────────────────\n");

    Relation *rel = u->liste_amis;
    int found_friend_posts = 0;

    while (rel) {
        UserNode *ami = rechercher_utilisateur(racine, rel->id_ami);
        if (ami && ami->pile_messages) {
            Message *ami_msg = ami->pile_messages;
            while (ami_msg) {
                struct tm *tm_info = localtime(&ami_msg->date);
                char date_str[100];
                strftime(date_str, sizeof(date_str), "%d/%m/%Y à %H:%M", tm_info);

                char buf[400];
                snprintf(buf, sizeof(buf), "  👤 %s\n  %s\n  🕒 %s\n\n",
                         ami->nom, ami_msg->contenu, date_str);
                afficher_sur_gtk(user_display_area, buf);
                found_friend_posts = 1;
                ami_msg = ami_msg->next;
            }
        }
        rel = rel->next;
    }

    if (!found_friend_posts) {
        afficher_sur_gtk(user_display_area, "  Aucune publication de vos amis.\n\n");
    }

    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n");
}

GtkWidget* creer_page_utilisateur() {
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(main_box, 10);
    gtk_widget_set_margin_bottom(main_box, 10);
    gtk_widget_set_margin_start(main_box, 10);
    gtk_widget_set_margin_end(main_box, 10);

    // Titre
    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<span size='large' weight='bold'>Tableau de Bord Utilisateur</span>");
    gtk_box_append(GTK_BOX(main_box), title);

    // Barre de boutons
    GtkWidget *button_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);

    GtkWidget *btn_lister = gtk_button_new_with_label("Lister Utilisateurs");
    g_signal_connect(btn_lister, "clicked", G_CALLBACK(on_lister_users_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_lister);

    GtkWidget *btn_mes_amis = gtk_button_new_with_label("Mes Amis");
    g_signal_connect(btn_mes_amis, "clicked", G_CALLBACK(on_mes_amis_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_mes_amis);

    GtkWidget *btn_suivre = gtk_button_new_with_label("Suivre un Utilisateur");
    g_signal_connect(btn_suivre, "clicked", G_CALLBACK(on_suivre_ami_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_suivre);

    GtkWidget *btn_suggestions = gtk_button_new_with_label("Suggestions d'Amis");
    g_signal_connect(btn_suggestions, "clicked", G_CALLBACK(on_suggestions_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_suggestions);

    GtkWidget *btn_fil = gtk_button_new_with_label("Mon Fil");
    g_signal_connect(btn_fil, "clicked", G_CALLBACK(on_afficher_fil_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_fil);

    GtkWidget *btn_deconnexion = gtk_button_new_with_label("Déconnexion");
    g_signal_connect(btn_deconnexion, "clicked", G_CALLBACK(on_deconnexion_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_deconnexion);

    gtk_box_append(GTK_BOX(main_box), button_bar);

    // Zone de publication
    GtkWidget *publier_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    publier_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(publier_entry), "Écrire une publication...");
    gtk_widget_set_hexpand(publier_entry, TRUE);
    GtkWidget *btn_publier = gtk_button_new_with_label("Publier");
    g_signal_connect(btn_publier, "clicked", G_CALLBACK(on_publier_clicked), NULL);
    gtk_box_append(GTK_BOX(publier_box), publier_entry);
    gtk_box_append(GTK_BOX(publier_box), btn_publier);
    gtk_box_append(GTK_BOX(main_box), publier_box);

    // Zone d'affichage
    GtkWidget *scrolled_window = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled_window, TRUE);
    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(text_view), FALSE);
    user_display_area = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled_window), text_view);
    gtk_box_append(GTK_BOX(main_box), scrolled_window);

    return main_box;
}

//==========================================
// 8. PAGE ADMINISTRATEUR
//==========================================
void afficher_utilisateurs_admin() {
    if (!admin_display_area) return;

    gtk_text_buffer_set_text(admin_display_area, "", -1);
    afficher_sur_gtk(admin_display_area, "═══════════════════════════════════════════════════════\n");
    afficher_sur_gtk(admin_display_area, "            👥 LISTE DES UTILISATEURS\n");
    afficher_sur_gtk(admin_display_area, "═══════════════════════════════════════════════════════\n\n");

    void afficher_recursive(UserNode* n) {
        if (n) {
            afficher_recursive(n->left);
            char buffer[200];
            snprintf(buffer, sizeof(buffer), "  👤 ID: %d\n   Nom: %s\n  Rôle: %s\n\n",
                     n->id, n->nom, (n->role == ADMIN) ? "ADMINISTRATEUR" : "UTILISATEUR SIMPLE");
            afficher_sur_gtk(admin_display_area, buffer);
            afficher_recursive(n->right);
        }
    }

    if (!racine) {
        afficher_sur_gtk(admin_display_area, " Aucun utilisateur inscrit.\n\n");
    } else {
        afficher_recursive(racine);
    }

    afficher_sur_gtk(admin_display_area, "═══════════════════════════════════════════════════════\n");

    // Mettre à jour le compteur
    if (admin_count_label) {
        int count = compter_utilisateurs(racine);
        char count_text[100];
        snprintf(count_text, sizeof(count_text), "Nombre total d'utilisateurs : %d", count);
        gtk_label_set_text(GTK_LABEL(admin_count_label), count_text);
    }
}

GtkWidget* creer_page_admin() {
    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(main_box, 10);
    gtk_widget_set_margin_bottom(main_box, 10);
    gtk_widget_set_margin_start(main_box, 10);
    gtk_widget_set_margin_end(main_box, 10);

    // Titre
    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<span size='large' weight='bold'>🔧 Tableau de Bord Administrateur</span>");
    gtk_box_append(GTK_BOX(main_box), title);

    // Compteur d'utilisateurs
    admin_count_label = gtk_label_new("");
    gtk_label_set_markup(GTK_LABEL(admin_count_label), "<span size='medium' weight='bold'>Nombre total d'utilisateurs : 0</span>");
    gtk_box_append(GTK_BOX(main_box), admin_count_label);

    // Boutons principaux
    GtkWidget *button_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);

    GtkWidget *btn_lister = gtk_button_new_with_label("Lister les Utilisateurs");
    g_signal_connect(btn_lister, "clicked", G_CALLBACK(on_admin_lister_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_lister);

    GtkWidget *btn_creer = gtk_button_new_with_label("➕ Créer un Utilisateur");
    g_signal_connect(btn_creer, "clicked", G_CALLBACK(on_admin_creer_dialog_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_creer);

    GtkWidget *btn_supprimer = gtk_button_new_with_label("➖ Supprimer un Utilisateur");
    g_signal_connect(btn_supprimer, "clicked", G_CALLBACK(on_admin_supprimer_dialog_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_supprimer);

    GtkWidget *btn_deconnexion = gtk_button_new_with_label("Déconnexion");
    g_signal_connect(btn_deconnexion, "clicked", G_CALLBACK(on_deconnexion_clicked), NULL);
    gtk_box_append(GTK_BOX(button_bar), btn_deconnexion);

    gtk_box_append(GTK_BOX(main_box), button_bar);

    // Zone d'affichage
    GtkWidget *scrolled_window = gtk_scrolled_window_new();
    gtk_widget_set_vexpand(scrolled_window, TRUE);
    GtkWidget *text_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_cursor_visible(GTK_TEXT_VIEW(text_view), FALSE);
    admin_display_area = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled_window), text_view);
    gtk_box_append(GTK_BOX(main_box), scrolled_window);

    return main_box;
}

//==========================================
// 9. CALLBACKS NAVIGATION
//==========================================
static void on_btn_connexion_page_clicked(GtkWidget *widget, gpointer data) {
    changer_vue(creer_page_connexion());
}

static void on_btn_inscription_page_clicked(GtkWidget *widget, gpointer data) {
    changer_vue(creer_page_inscription());
}

static void on_btn_retour_menu_clicked(GtkWidget *widget, gpointer data) {
    changer_vue(creer_page_menu_principal());
}

static void on_connexion_clicked(GtkWidget *widget, gpointer data) {
    const char *id_text = gtk_editable_get_text(GTK_EDITABLE(login_id_entry));
    const char *mdp_text = gtk_editable_get_text(GTK_EDITABLE(login_password_entry));

    if (!id_text || !mdp_text || strlen(id_text) == 0 || strlen(mdp_text) == 0) {
        g_print("Erreur : Veuillez remplir tous les champs.\n");
        return;
    }

    int id_saisi = atoi(id_text);
    if (id_saisi <= 0) {
        g_print("Erreur : ID invalide.\n");
        return;
    }

    UserNode* u = rechercher_utilisateur(racine, id_saisi);
    if (!u) {
        g_print("Erreur : Utilisateur introuvable.\n");
        return;
    }

    if (strcmp(u->motdepasse, mdp_text) == 0) {
        current_user_id = id_saisi;
        g_print("CONNEXION REUSSIE : Bienvenue, %s (ID: %d, Rôle: %s)!\n",
                u->nom, current_user_id, (u->role == ADMIN) ? "ADMIN" : "SIMPLE");

        // Réinitialiser les pointeurs
        login_id_entry = NULL;
        login_password_entry = NULL;

        // Rediriger selon le rôle
        if (u->role == ADMIN) {
            changer_vue(creer_page_admin());
            afficher_utilisateurs_admin();
        } else {
            changer_vue(creer_page_utilisateur());
            afficher_fil_actualite_gtk();
        }
    } else {
        g_print("Erreur : Mot de passe incorrect.\n");
    }
}

static void on_inscription_clicked(GtkWidget *widget, gpointer data) {
    const char *id_text = gtk_editable_get_text(GTK_EDITABLE(signup_id_entry));
    const char *nom_text = gtk_editable_get_text(GTK_EDITABLE(signup_name_entry));
    const char *mdp_text = gtk_editable_get_text(GTK_EDITABLE(signup_password_entry));
    guint role_index = gtk_drop_down_get_selected(GTK_DROP_DOWN(signup_role_combo));

    int id_saisi = atoi(id_text);
    if (id_saisi <= 0 || strlen(nom_text) < 3 || !mdp_text || strlen(mdp_text) < 3) {
        g_print("Erreur : Données invalides (ID > 0, Nom >= 3 caractères, Mot de passe >= 3 caractères).\n");
        return;
    }

    UserNode* existant = rechercher_utilisateur(racine, id_saisi);
    if (existant) {
        g_print("Erreur : ID déjà existant.\n");
        return;
    }

    UserNode* new_user = malloc(sizeof(UserNode));
    if (!new_user) {
        g_print("Erreur allocation mémoire.\n");
        return;
    }

    new_user->id = id_saisi;
    strncpy(new_user->nom, nom_text, sizeof(new_user->nom)-1);
    new_user->nom[sizeof(new_user->nom)-1] = '\0';
    strncpy(new_user->motdepasse, mdp_text, sizeof(new_user->motdepasse)-1);
    new_user->motdepasse[sizeof(new_user->motdepasse)-1] = '\0';
    new_user->role = (role_index == 1) ? ADMIN : SIMPLE;
    new_user->left = new_user->right = NULL;
    new_user->pile_messages = NULL;
    new_user->liste_amis = NULL;

    racine = inserer_utilisateur(racine, new_user);
    current_user_id = id_saisi;

    g_print("INSCRIPTION REUSSIE : Compte créé pour %s (ID: %d, Rôle: %s).\n",
            nom_text, current_user_id, (new_user->role == ADMIN) ? "ADMIN" : "SIMPLE");

    // Réinitialiser les pointeurs
    signup_id_entry = NULL;
    signup_name_entry = NULL;
    signup_password_entry = NULL;
    signup_role_combo = NULL;

    // Rediriger selon le rôle
    if (new_user->role == ADMIN) {
        changer_vue(creer_page_admin());
        afficher_utilisateurs_admin();
    } else {
        changer_vue(creer_page_utilisateur());
        afficher_fil_actualite_gtk();
    }
}

static void on_deconnexion_clicked(GtkWidget *widget, gpointer data) {
    current_user_id = 0;
    g_print("DECONNEXION REUSSIE.\n");

    // Sauvegarder les publications avant de se déconnecter
    sauvegarder_publications();

    // Réinitialiser tous les pointeurs
    login_id_entry = NULL;
    login_password_entry = NULL;
    signup_id_entry = NULL;
    signup_name_entry = NULL;
    signup_password_entry = NULL;
    signup_role_combo = NULL;
    user_display_area = NULL;
    admin_display_area = NULL;
    admin_count_label = NULL;

    changer_vue(creer_page_menu_principal());
}

//==========================================
// 10. CALLBACKS UTILISATEUR
//==========================================
static void on_publier_clicked(GtkWidget *widget, gpointer data) {
    const char *contenu = gtk_editable_get_text(GTK_EDITABLE(publier_entry));
    if (current_user_id == 0) {
        g_print("Erreur : Connectez-vous pour publier.\n");
        return;
    }
    if (strlen(contenu) < 5) {
        g_print("Erreur : Message trop court (minimum 5 caractères).\n");
        return;
    }

    publier_message(current_user_id, (char*)contenu);
    gtk_editable_set_text(GTK_EDITABLE(publier_entry), "");
    g_print("Publication enregistrée : %s\n", contenu);

    // Sauvegarder immédiatement
    sauvegarder_publications();

    afficher_fil_actualite_gtk();
}

// Callback pour le bouton "Suivre" dans le dialog
static void on_suivre_dialog_confirmer(GtkWidget *widget, gpointer data) {
    GtkWidget *entry = GTK_WIDGET(data);
    const char *id_text = gtk_editable_get_text(GTK_EDITABLE(entry));
    int id_ami = atoi(id_text);

    if (id_ami > 0 && id_ami != current_user_id) {
        ajouter_ami(current_user_id, id_ami);
        g_print("SUIVI : Vous suivez maintenant l'utilisateur ID %d.\n", id_ami);
    } else {
        g_print("Erreur : ID invalide.\n");
    }
}

static void on_suivre_ami_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(dialog), "Suivre un Utilisateur");
    gtk_window_set_default_size(GTK_WINDOW(dialog), 300, 150);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_window_set_child(GTK_WINDOW(dialog), box);
    gtk_widget_set_margin_top(box, 10);
    gtk_widget_set_margin_bottom(box, 10);
    gtk_widget_set_margin_start(box, 10);
    gtk_widget_set_margin_end(box, 10);

    gtk_box_append(GTK_BOX(box), gtk_label_new("ID de l'utilisateur à suivre :"));
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Entrez l'ID");
    gtk_box_append(GTK_BOX(box), entry);

    GtkWidget *btn_suivre = gtk_button_new_with_label("Suivre");
    gtk_box_append(GTK_BOX(box), btn_suivre);

    g_signal_connect(btn_suivre, "clicked", G_CALLBACK(on_suivre_dialog_confirmer), entry);
    g_signal_connect_swapped(btn_suivre, "clicked", G_CALLBACK(gtk_window_close), dialog);

    gtk_window_present(GTK_WINDOW(dialog));
}

static void on_afficher_fil_clicked(GtkWidget *widget, gpointer data) {
    afficher_fil_actualite_gtk();
}

static void on_lister_users_clicked(GtkWidget *widget, gpointer data) {
    if (!user_display_area) return;

    gtk_text_buffer_set_text(user_display_area, "", -1);
    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n");
    afficher_sur_gtk(user_display_area, "            👥 LISTE DES UTILISATEURS\n");
    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n\n");

    void afficher_recursive(UserNode* n) {
        if (n) {
            afficher_recursive(n->left);
            char buffer[100];
            snprintf(buffer, sizeof(buffer), "  👤ID: %d |  Nom: %s\n", n->id, n->nom);
            afficher_sur_gtk(user_display_area, buffer);
            afficher_recursive(n->right);
        }
    }

    if (!racine) {
        afficher_sur_gtk(user_display_area, " Aucun utilisateur inscrit.\n\n");
    } else {
        afficher_recursive(racine);
    }

    afficher_sur_gtk(user_display_area, "\n═══════════════════════════════════════════════════════\n");
}

static void on_mes_amis_clicked(GtkWidget *widget, gpointer data) {
    if (!user_display_area) return;

    gtk_text_buffer_set_text(user_display_area, "", -1);
    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n");
    afficher_sur_gtk(user_display_area, "            👥 MES AMIS\n");
    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n\n");

    UserNode *u = rechercher_utilisateur(racine, current_user_id);
    if (!u) return;

    Relation *r = u->liste_amis;
    if (!r) {
        afficher_sur_gtk(user_display_area, " Vous ne suivez personne pour le moment.\n\n");
    } else {
        while (r) {
            UserNode *ami = rechercher_utilisateur(racine, r->id_ami);
            if (ami) {
                char buf[150];
                snprintf(buf, sizeof(buf), "  👤 %s (ID: %d)\n", ami->nom, ami->id);
                afficher_sur_gtk(user_display_area, buf);
            }
            r = r->next;
        }
    }

    afficher_sur_gtk(user_display_area, "\n═══════════════════════════════════════════════════════\n");
}

static void on_suggestions_clicked(GtkWidget *widget, gpointer data) {
    if (!user_display_area) return;

    gtk_text_buffer_set_text(user_display_area, "", -1);
    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n");
    afficher_sur_gtk(user_display_area, "            💡 SUGGESTIONS D'AMIS\n");
    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n\n");

    UserNode *user = rechercher_utilisateur(racine, current_user_id);
    if (!user) return;

    int suggestion_trouvee = 0;
    Relation *r1 = user->liste_amis;

    while (r1) {
        UserNode *ami_direct = rechercher_utilisateur(racine, r1->id_ami);
        if (ami_direct) {
            Relation *r2 = ami_direct->liste_amis;
            while (r2) {
                if (r2->id_ami != user->id) {
                    int deja_ami = 0;
                    Relation *verif = user->liste_amis;
                    while (verif) {
                        if (verif->id_ami == r2->id_ami) {
                            deja_ami = 1;
                            break;
                        }
                        verif = verif->next;
                    }
                    if (!deja_ami) {
                        UserNode *sugg = rechercher_utilisateur(racine, r2->id_ami);
                        if (sugg) {
                            char buf[200];
                            snprintf(buf, sizeof(buf), "  👤 %s (ID: %d)\n  ↳ Ami de %s\n\n",
                                     sugg->nom, sugg->id, ami_direct->nom);
                            afficher_sur_gtk(user_display_area, buf);
                            suggestion_trouvee = 1;
                        }
                    }
                }
                r2 = r2->next;
            }
        }
        r1 = r1->next;
    }

    if (!suggestion_trouvee) {
        afficher_sur_gtk(user_display_area, " Aucune suggestion disponible pour le moment.\n\n");
    }

    afficher_sur_gtk(user_display_area, "═══════════════════════════════════════════════════════\n");
}

//==========================================
// 11. CALLBACKS ADMIN
//==========================================
static void on_admin_lister_clicked(GtkWidget *widget, gpointer data) {
    afficher_utilisateurs_admin();
}

// Structures pour passer les données aux dialogs
typedef struct {
    GtkWidget *id_entry;
    GtkWidget *name_entry;
    GtkWidget *password_entry;
    GtkWidget *role_combo;
    GtkWidget *dialog;
} AdminCreateData;

static void on_admin_creer_confirmer(GtkWidget *widget, gpointer data) {
    AdminCreateData *create_data = (AdminCreateData*)data;

    const char *id_text = gtk_editable_get_text(GTK_EDITABLE(create_data->id_entry));
    const char *nom_text = gtk_editable_get_text(GTK_EDITABLE(create_data->name_entry));
    const char *mdp_text = gtk_editable_get_text(GTK_EDITABLE(create_data->password_entry));
    guint role_index = gtk_drop_down_get_selected(GTK_DROP_DOWN(create_data->role_combo));

    int id_saisi = atoi(id_text);
    if (id_saisi <= 0 || strlen(nom_text) < 3 || strlen(mdp_text) < 3) {
        g_print("Erreur : Données invalides.\n");
        return;
    }

    UserNode* existant = rechercher_utilisateur(racine, id_saisi);
    if (existant) {
        g_print("Erreur : ID %d déjà existant.\n", id_saisi);
        return;
    }

    UserNode* new_user = malloc(sizeof(UserNode));
    if (!new_user) return;

    new_user->id = id_saisi;
    strncpy(new_user->nom, nom_text, sizeof(new_user->nom)-1);
    new_user->nom[sizeof(new_user->nom)-1] = '\0';
    strncpy(new_user->motdepasse, mdp_text, sizeof(new_user->motdepasse)-1);
    new_user->motdepasse[sizeof(new_user->motdepasse)-1] = '\0';
    new_user->role = (role_index == 1) ? ADMIN : SIMPLE;
    new_user->left = new_user->right = NULL;
    new_user->pile_messages = NULL;
    new_user->liste_amis = NULL;

    racine = inserer_utilisateur(racine, new_user);

    g_print("ADMIN : Utilisateur %s créé avec succès (ID: %d).\n", nom_text, id_saisi);
    afficher_utilisateurs_admin();

    gtk_window_close(GTK_WINDOW(create_data->dialog));
    free(create_data);
}

static void on_admin_creer_dialog_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(dialog), "Créer un Utilisateur");
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 300);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_window_set_child(GTK_WINDOW(dialog), box);
    gtk_widget_set_margin_top(box, 15);
    gtk_widget_set_margin_bottom(box, 15);
    gtk_widget_set_margin_start(box, 15);
    gtk_widget_set_margin_end(box, 15);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);

    GtkWidget *id_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(id_entry), "ID");
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("ID:"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), id_entry, 1, 0, 1, 1);

    GtkWidget *name_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(name_entry), "Nom");
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Nom:"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), name_entry, 1, 1, 1, 1);

    GtkWidget *password_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(password_entry), "Mot de passe");
    gtk_entry_set_visibility(GTK_ENTRY(password_entry), FALSE);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Mot de passe:"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), password_entry, 1, 2, 1, 1);

    GtkWidget *role_combo = gtk_drop_down_new_from_strings((const char*[]){"Utilisateur Simple", "Administrateur", NULL});
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Rôle:"), 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), role_combo, 1, 3, 1, 1);

    gtk_box_append(GTK_BOX(box), grid);

    GtkWidget *btn_creer = gtk_button_new_with_label("Créer");
    gtk_box_append(GTK_BOX(box), btn_creer);

    AdminCreateData *create_data = malloc(sizeof(AdminCreateData));
    create_data->id_entry = id_entry;
    create_data->name_entry = name_entry;
    create_data->password_entry = password_entry;
    create_data->role_combo = role_combo;
    create_data->dialog = dialog;

    g_signal_connect(btn_creer, "clicked", G_CALLBACK(on_admin_creer_confirmer), create_data);

    gtk_window_present(GTK_WINDOW(dialog));
}

typedef struct {
    GtkWidget *id_entry;
    GtkWidget *dialog;
} AdminDeleteData;

static void on_admin_supprimer_confirmer(GtkWidget *widget, gpointer data) {
    AdminDeleteData *delete_data = (AdminDeleteData*)data;

    const char *id_text = gtk_editable_get_text(GTK_EDITABLE(delete_data->id_entry));
    int id_suppr = atoi(id_text);

    if (id_suppr <= 0) {
        g_print("Erreur : ID invalide.\n");
        return;
    }

    if (id_suppr == current_user_id) {
        g_print("Erreur : Vous ne pouvez pas supprimer votre propre compte.\n");
        return;
    }

    racine = supprimer_utilisateur(racine, id_suppr);
    g_print("ADMIN : Utilisateur ID %d supprimé.\n", id_suppr);
    afficher_utilisateurs_admin();

    gtk_window_close(GTK_WINDOW(delete_data->dialog));
    free(delete_data);
}

static void on_admin_supprimer_dialog_clicked(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_window_new();
    gtk_window_set_title(GTK_WINDOW(dialog), "Supprimer un Utilisateur");
    gtk_window_set_default_size(GTK_WINDOW(dialog), 300, 150);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_window_set_child(GTK_WINDOW(dialog), box);
    gtk_widget_set_margin_top(box, 15);
    gtk_widget_set_margin_bottom(box, 15);
    gtk_widget_set_margin_start(box, 15);
    gtk_widget_set_margin_end(box, 15);

    gtk_box_append(GTK_BOX(box), gtk_label_new("ID de l'utilisateur à supprimer :"));

    GtkWidget *id_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(id_entry), "Entrez l'ID");
    gtk_box_append(GTK_BOX(box), id_entry);

    GtkWidget *btn_supprimer = gtk_button_new_with_label("Supprimer");
    gtk_box_append(GTK_BOX(box), btn_supprimer);

    AdminDeleteData *delete_data = malloc(sizeof(AdminDeleteData));
    delete_data->id_entry = id_entry;
    delete_data->dialog = dialog;

    g_signal_connect(btn_supprimer, "clicked", G_CALLBACK(on_admin_supprimer_confirmer), delete_data);

    gtk_window_present(GTK_WINDOW(dialog));
}

//==========================================
// 12. GTK ACTIVATE ET MAIN
//==========================================
static void activate(GtkApplication *app, gpointer user_data) {
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Réseau Social Simplifié");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);

    changer_vue(creer_page_menu_principal());
    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char **argv) {
    GtkApplication *app;
    int status;

    charger_donnees();
    charger_publications();  // Charger les publications au démarrage

    app = gtk_application_new("org.ensi.reseausocial", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);

    sauvegarder_donnees();
    sauvegarder_publications();  // Sauvegarder les publications à la fermeture

    return status;
}
