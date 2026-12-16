// FALLING LIGHT - interface : HUD, minimap, menus (mode / classe / options), armes en vue subjective.
#include "partie.hpp"
#include "touches.hpp"
#include "rlgl.h"


// ------------------------------------------------------------------ état du HUD
static float hurt_a = 0, hitm = 0, ban_t = 0, acc_t = 0, hit_t = 0, hit_max = .25f, dmg_acc = 0, dmg_t = 0; static int hit_type = 0; /* hit marker : 0 touche, 1 tête, 2 élimination */ static std::string ban_txt; static bool hud_est_nuit = false;
static std::vector<std::pair<std::string, float>> feed;
void hud_msg(const std::string& t, float ttl) { feed.push_back({t, ttl}); if (feed.size() > 6) feed.erase(feed.begin()); }
void hud_degats() { hurt_a = .45f; }
void hud_touche(bool tete, bool mort, float degats) {
    hitm = tete ? .25f : .12f; hit_type = mort ? 2 : (tete ? 1 : 0); hit_max = hit_t = mort ? .5f : (tete ? .32f : .22f);
    if (dmg_t <= 0) dmg_acc = 0; dmg_acc += degats; dmg_t = 1.1f;     // dégâts cumulés affichés près du viseur
}
void hud_banniere(const std::string& t, float d) { ban_txt = t; ban_t = d; }
void hud_nuit(bool n) { hud_est_nuit = n; }

// ------------------------------------------------------------------ pages / curseur
enum Page { PG_ACCUEIL, PG_MODE, PG_CLASSE, PG_JEU, PG_PERSO, PG_TITAN };
Page page = PG_ACCUEIL; static std::string sel_mode = "classique"; static bool sel_nuit = false; bool options_ouvert = false; bool curseur_libre = true; int ignorer_souris = 0;
void ui_menu_revenir() { page = PG_MODE; }
void ui_menu_fermer() { page = PG_JEU; }
void ui_curseur(bool libre) { if (libre && !curseur_libre) EnableCursor(); if (!libre && curseur_libre) { DisableCursor(); ignorer_souris = 2; } curseur_libre = libre; }

static int SW() { return GetScreenWidth(); } static int SH() { return GetScreenHeight(); }
static float UX(float x) { return SW() / 2.0f + x * SH(); } static float UY(float y) { return SH() / 2.0f - y * SH(); }
static void txt(const std::string& s, float x, float y, float sc, Color c, int anc = 0) {
    int fs = std::max(8, (int)(sc * SH() / 36.0f)); int lines = 1; for (char ch : s) if (ch == '\n') lines++;
    float py = UY(y); std::string cur; std::vector<std::string> ls; for (char ch : s) { if (ch == '\n') { ls.push_back(cur); cur.clear(); } else cur += ch; } ls.push_back(cur);
    if (anc == 1) py -= lines * fs / 2.0f;
    for (size_t i = 0; i < ls.size(); i++) { int w = MeasureText(ls[i].c_str(), fs); float px = UX(x); if (anc == 1) px -= w / 2.0f; else if (anc == 2) px -= w; DrawText(ls[i].c_str(), (int)px, (int)(py + i * fs * 1.15f), fs, c); }
}
static bool bouton(float cx, float cy, float w, float h, const std::string& t, Color base, bool sel = false) {
    Rectangle r = {UX(cx - w / 2), UY(cy + h / 2), w * SH(), h * SH()}; Vector2 m = GetMousePosition(); bool sur = CheckCollisionPointRec(m, r);
    Color c = sel ? Color{30, 144, 255, 255} : base; if (sur) { c.r = std::min(255, c.r + 35); c.g = std::min(255, c.g + 35); c.b = std::min(255, c.b + 35); }
    DrawRectangleRec(r, c); DrawRectangleLinesEx(r, 1, {255, 255, 255, 60});
    int fs = std::max(10, (int)(h * SH() * .38f)); int nl = 0; for (char ch : t) if (ch == '\n') nl++;
    { size_t d = 0; int large = 0; while (d <= t.size()) { size_t f = t.find('\n', d); if (f == std::string::npos) f = t.size(); large = std::max(large, MeasureText(t.substr(d, f - d).c_str(), fs)); d = f + 1; }
      if (large > w * SH() * .92f) fs = std::max(8, (int)(fs * (w * SH() * .92f) / large)); }       // le texte ne déborde jamais du bouton
    int tw = MeasureText(t.c_str(), fs);
    if (nl == 0) DrawText(t.c_str(), (int)(r.x + r.width / 2 - tw / 2), (int)(r.y + r.height / 2 - fs / 2), fs, WHITE);
    else { std::string a = t.substr(0, t.find('\n')), b = t.substr(t.find('\n') + 1); DrawText(a.c_str(), (int)(r.x + r.width / 2 - MeasureText(a.c_str(), fs) / 2), (int)(r.y + r.height / 2 - fs * 1.1f), fs, WHITE); DrawText(b.c_str(), (int)(r.x + r.width / 2 - MeasureText(b.c_str(), fs) / 2), (int)(r.y + r.height / 2 + fs * .1f), fs, WHITE); }
    return sur && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
static void fond_menu() { DrawRectangleGradientV(0, 0, SW(), SH(), {10, 14, 30, 255}, {40, 55, 85, 255}); }
static const Color GRISB = {80, 80, 80, 255}, ORANGEC = {255, 150, 30, 255}, VERTC = {40, 170, 70, 255}, CYANC = {30, 190, 220, 255};
void sauver_config(); void quitter_jeu();
static void lancer(const Classe* c) {
    Partie* old = G::partie; G::partie = creer_partie(sel_mode, sel_nuit); delete old; G::partie->demarrer(c);
}
static int perso_tab = 0, tsel = 0; static bool perso_lancer = false, nom_edit = false; static Page perso_retour = PG_ACCUEIL, titan_retour = PG_PERSO;
static void page_accueil() {
    fond_menu(); txt("FALLING LIGHT", 0, .3f, 3.2f, ORANGEC, 1);
    if (bouton(0, .12f, .5f, .1f, "SOLO", VERTC)) page = PG_MODE; txt("Affrontez les IA et les zombies", 0, .12f - .062f, .9f, LIGHTGRAY, 1);
    if (bouton(0, -.04f, .5f, .07f, "MES CLASSES PILOTE", ORANGEC)) { perso_tab = 5; perso_lancer = false; perso_retour = PG_ACCUEIL; nom_edit = false; page = PG_PERSO; }
    if (bouton(0, -.13f, .5f, .07f, "MES CLASSES DE TITAN", ORANGEC)) { titan_retour = PG_ACCUEIL; nom_edit = false; page = PG_TITAN; }
    if (bouton(0, -.24f, .5f, .07f, "OPTIONS", GRISB)) options_ouvert = true;
    if (bouton(0, -.33f, .5f, .07f, "QUITTER", GRISB)) quitter_jeu();
    txt("Version C++ / raylib  -  Echap : options et touches", 0, -.47f, .8f, GRAY, 1);
}
static void page_mode() {
    fond_menu(); txt("FALLING LIGHT", 0, .43f, 3.2f, ORANGEC, 1); txt("Choisis un mode de jeu (clic ou touches 1-6)", 0, .34f, 1.3f, WHITE, 1);
    struct M { const char* c; const char* n; const char* d; };
    static const M MODES[6] = {{"classique", "CLASSIQUE", "Survis 10 min\nJour et nuit\nalternent\nTitans et pilotes"}, {"controle", "POINT DE\nCONTROLE", "Reste 30 s sur\nle point : +10 pts\nZombie tue : +1 pt"},
        {"parcours", "PARCOURS", "Couteau et pistolet\nPasse tous les\npoints a temps"}, {"mortequipe", "MATCH A MORT\nPAR EQUIPE", "2 equipes de 10\nBleu contre orange\nPremier a 650 pts"},
        {"melee", "MELEE\nGENERALE", "10 pilotes, chacun\npour soi, sans loot\nPremier a 150 pts"}, {"survie", "SURVIE", "AUCUNE ARME\nKits de soin et\nd'armure, 10 min"}};
    for (int i = 0; i < 6; i++) { float x = -.75f + i * .30f; if (bouton(x, .2f, .285f, .14f, MODES[i].n, GRISB, sel_mode == MODES[i].c)) sel_mode = MODES[i].c; txt(MODES[i].d, x - .135f, .1f, .66f, LIGHTGRAY); }
    txt("Moment de la partie (J / N)  -  en mode classique : moment de depart, le cycle continue ensuite", 0, -.08f, 1.1f, WHITE, 1);
    if (bouton(-.34f, -.17f, .4f, .09f, "JOUR", GRISB, !sel_nuit)) sel_nuit = false;
    if (bouton(.34f, -.17f, .4f, .09f, "NUIT", GRISB, sel_nuit)) sel_nuit = true;
    txt("Zombies lents et plutôt faibles\nLes tirs attirent les spéciaux\n40 zombies en groupes de 3-4", -.64f, -.23f, .8f, LIGHTGRAY);
    txt("Zombies forts et rapides, 5 géants\nLes tirs attirent les rapaces\n30 rapaces en groupes de 2-3", .04f, -.23f, .8f, LIGHTGRAY);
    bool go = bouton(0, -.4f, .5f, .08f, "CONTINUER  (Entrée)", VERTC);
    if (bouton(.62f, -.4f, .35f, .06f, "OPTIONS", GRISB)) options_ouvert = true;
    if (bouton(-.62f, -.4f, .35f, .06f, "< ACCUEIL", GRISB)) page = PG_ACCUEIL;
    static const char* IDS[6] = {"classique", "controle", "parcours", "mortequipe", "melee", "survie"};
    for (int i = 0; i < 6; i++) if (IsKeyPressed(KEY_ONE + i)) sel_mode = IDS[i];
    if (IsKeyPressed(KEY_J)) sel_nuit = false; if (IsKeyPressed(KEY_N)) sel_nuit = true;
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) go = true;
    if (go) { if (sel_mode == "parcours" || sel_mode == "survie") { perso_tab = 4; perso_lancer = true; page = PG_PERSO; } else page = PG_CLASSE; }
}
static void page_classe() {
    perso_sync(); fond_menu(); txt("FALLING LIGHT", 0, .43f, 3.2f, ORANGEC, 1); txt("Choisis ta classe (clic ou touches 1-9)", 0, .35f, 1.3f, WHITE, 1);
    for (int i = 0; i < 4; i++) { float x = -.66f + i * .44f; std::string n = std::to_string(i + 1) + "\n" + CLASSES[i].nom; if (bouton(x, .2f, .4f, .17f, n, GRISB)) lancer(&CLASSES[i]); txt(CLASSES[i].desc, x - .18f, .1f, .85f, LIGHTGRAY); }
    txt("Mes classes personnalisées", 0, -.02f, 1.0f, ORANGEC, 1);
    for (int i = 0; i < NB_PERSO; i++) {
        float x = -.72f + i * .36f; std::string n = std::to_string(5 + i) + "\n" + CLASSES_PERSO[i].nom; if (bouton(x, -.1f, .34f, .1f, n, GRISB)) lancer(&CLASSES_PERSO_C[i]);
        txt(std::string(PRIMAIRE_NOMS[CLASSES_PERSO[i].primaire]) + " - " + PROFIL_NOMS[CLASSES_PERSO[i].profil], x - .16f, -.165f, .62f, LIGHTGRAY);
    }
    for (int i = 0; i < 4; i++) if (IsKeyPressed(KEY_ONE + i)) lancer(&CLASSES[i]);
    for (int i = 0; i < NB_PERSO; i++) if (IsKeyPressed(KEY_FIVE + i)) lancer(&CLASSES_PERSO_C[i]);
    txt((sel_mode == "mortequipe" || sel_mode == "melee") ? "Départ avec ton arme de classe, ton pistolet et ton couteau" : "Départ avec couteau et pistolet (arme de classe à débloquer)", 0, -.27f, 1, YELLOW, 1);
    if (bouton(-.62f, -.4f, .38f, .06f, "< CHANGER DE MODE", GRISB)) page = PG_MODE;
    if (bouton(0, -.4f, .3f, .06f, "OPTIONS", GRISB)) options_ouvert = true;
    if (bouton(.62f, -.4f, .4f, .06f, "PERSONNALISER", ORANGEC)) { perso_tab = 0; perso_lancer = false; perso_retour = PG_CLASSE; nom_edit = false; page = PG_PERSO; }
}
static int cyc(int v, int d, int n) { return ((v + d) % n + n) % n; }
static const char* TAB_NOMS[5] = {"ASSAUT", "TACTIC", "SNIPER", "BRECHE", "LIBRE"};
static std::string titan_resume(const TitanClasse& c) {
    char b[200]; int mo = c.module; float hp = chassis_hp(c.chassis) * (mo == 1 ? 1.25f : 1), v = chassis_vit(c.chassis) * (mo == 2 ? 1.2f : 1);
    snprintf(b, sizeof b, "%d PV  vitesse x%.2f  arme %s  module %s", (int)hp, v, ARME_TITAN_NOMS[std::clamp(c.arme, 0, NB_ARMES_TITAN - 1)], MODULE_NOMS[std::clamp(mo, 0, NB_MODULES - 1)]); return b;
}
static int perso_sub = 1;
static std::string stats_arme(const Arme& a) {
    char b[260]; snprintf(b, sizeof b, "%s :  degats %d x%d   cadence %.1f tirs/s   chargeur %d   portee %d m   recul %d   zoom %s", a.nom.c_str(), (int)std::lround(a.degats), a.plombs, 1 / a.cadence, a.chargeur, (int)a.portee, (int)std::lround(a.recul * 100), a.zoom > 0 && a.zoom < 70 ? "oui" : "non");
    return b;
}
static void page_perso() {
    perso_sync(); fond_menu(); txt("MES CLASSES PILOTE", 0, .45f, 2.4f, ORANGEC, 1);
    for (int i = 0; i < 5; i++) if (bouton(-.64f + i * .32f, .365f, .30f, .05f, TAB_NOMS[i], GRISB, perso_tab == i)) { perso_tab = i; nom_edit = false; }
    for (int i = 0; i < NB_PERSO; i++) if (bouton(-.64f + i * .32f, .305f, .30f, .05f, CLASSES_PERSO[i].nom, Color{150, 90, 20, 255}, perso_tab == 5 + i)) { perso_tab = 5 + i; nom_edit = false; }
    perso_tab = std::clamp(perso_tab, 0, NB_LOADOUTS - 1);
    bool custom = perso_tab >= 5, libre = perso_tab == 4; Loadout& L = LOADOUTS[perso_tab];
    static const char* SUB[4] = {"CLASSE", "ARME PRINCIPALE", "PISTOLET", "CAPACITES"};
    auto permis = [&](int s) { return s == 0 ? custom : (s == 1 ? !libre : true); };
    if (!permis(perso_sub)) perso_sub = custom ? 0 : (libre ? 2 : 1);
    for (int i = 0; i < 4; i++) if (permis(i) && bouton(-.57f + i * .38f, .235f, .36f, .05f, SUB[i], Color{60, 60, 100, 255}, perso_sub == i)) { perso_sub = i; nom_edit = false; }
    float y = .15f;
    auto ligne = [&](const std::string& nom, const std::string& val, const std::string& info, int n, int& v) {
        txt(nom, -.86f, y + .01f, .95f, LIGHTGRAY); if (bouton(-.28f, y, .06f, .042f, "<", GRISB)) v = cyc(v, -1, n);
        txt(val, -.10f, y + .01f, .95f, WHITE, 1); if (bouton(.08f, y, .06f, .042f, ">", GRISB)) v = cyc(v, 1, n); txt(info, .14f, y + .012f, .7f, GRAY); y -= .052f; };
    const Classe* cl = perso_tab < 4 ? &CLASSES[perso_tab] : &CLASSES_PERSO_C[std::clamp(perso_tab - 5, 0, NB_PERSO - 1)];
    std::string stats;
    if (perso_sub == 0 && custom) {
        ClassePerso& P = CLASSES_PERSO[perso_tab - 5];
        txt("Nom de la classe", -.86f, y + .01f, .95f, LIGHTGRAY);
        if (bouton(-.10f, y, .36f, .042f, nom_edit ? P.nom + "_" : P.nom, nom_edit ? ORANGEC : GRISB)) nom_edit = !nom_edit;
        txt("clique, tape le nom, Entrée pour valider", .14f, y + .012f, .7f, GRAY); y -= .052f;
        if (nom_edit) {
            int ch; while ((ch = GetCharPressed()) > 0) if (ch >= 32 && ch < 127 && P.nom.size() < 12) P.nom += (char)std::toupper(ch);
            if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !P.nom.empty()) P.nom.pop_back();
            if (IsKeyPressed(KEY_ENTER)) nom_edit = false;
        }
        ligne("Arme principale", PRIMAIRE_NOMS[P.primaire], "Débloquée en jouant (classique) ou dès le départ (match à mort)", 4, P.primaire);
        ligne("Profil", PROFIL_NOMS[P.profil], PROFIL_DESC[P.profil], 3, P.profil);
    } else if (perso_sub == 1) {
        Accessoires& A = L.acc; int lz = A.laser ? 1 : 0; bool sn = cl->primaire == 2;
        ligne("Optique", sn ? "LUNETTE D'ORIGINE" : OPTIQUE_NOMS[A.optique], sn ? "Le DRS-50 garde sa lunette : les optiques ne s'appliquent pas" : OPTIQUE_DESC[A.optique], NB_OPTIQUE, A.optique);
        ligne("Bouche du canon", CANON_NOMS[A.canon], CANON_DESC[A.canon], NB_CANON, A.canon);
        ligne("Poignée", cl->primaire == 3 ? "-" : POIGNEE_NOMS[A.poignee], cl->primaire == 3 ? "Pas de poignée sur la pompe" : POIGNEE_DESC[A.poignee], NB_POIGNEE, A.poignee);
        ligne("Crosse", CROSSE_NOMS[A.crosse], CROSSE_DESC[A.crosse], NB_CROSSE, A.crosse);
        ligne("Chargeur", cl->primaire == 3 ? "-" : CHARGEUR_NOMS[A.chargeur], cl->primaire == 3 ? "La pompe se charge cartouche par cartouche" : CHARGEUR_DESC[A.chargeur], NB_CHARGEUR, A.chargeur);
        ligne("Munitions", MUNITIONS_NOMS[A.munitions], MUNITIONS_DESC[A.munitions], NB_MUNITIONS, A.munitions);
        ligne("Pointeur laser", lz ? "OUI" : "NON", "Dispersion -15 %", 2, lz); A.laser = lz != 0;
        ArmeP w = arme_classe(cl); appliquer_accessoires(*w, A); stats = stats_arme(*w);
    } else if (perso_sub == 2) {
        Accessoires& A = L.pist; int lz = A.laser ? 1 : 0; A.optique = std::clamp(A.optique, 0, 2); A.canon = std::clamp(A.canon, 0, 3); A.chargeur = std::clamp(A.chargeur, 0, 2); A.poignee = A.crosse = 0;
        txt("Le pistolet (touche " + T::nom(T::ARME3) + ") est disponible dans toutes les classes et tous les modes", -.86f, y + .012f, .8f, YELLOW); y -= .045f;
        ligne("Optique", OPTIQUE_NOMS[A.optique], OPTIQUE_DESC[A.optique], 3, A.optique);
        ligne("Bouche du canon", CANON_NOMS[A.canon], CANON_DESC[A.canon], 4, A.canon);
        ligne("Chargeur", CHARGEUR_NOMS[A.chargeur], CHARGEUR_DESC[A.chargeur], 3, A.chargeur);
        ligne("Munitions", MUNITIONS_NOMS[A.munitions], MUNITIONS_DESC[A.munitions], NB_MUNITIONS, A.munitions);
        ligne("Pointeur laser", lz ? "OUI" : "NON", "Dispersion -15 %", 2, lz); A.laser = lz != 0;
        ArmeP w = Armes::pistolet(); appliquer_accessoires(*w, A); stats = stats_arme(*w);
    } else {
        ligne("Capacité tactique", CAP_NOMS[std::clamp(L.capacite, 0, CAP_NB - 1)], CAP_DESC[std::clamp(L.capacite, 0, CAP_NB - 1)], CAP_NB, L.capacite);
        if (!libre) { int t = L.tactique < 0 ? 2 : L.tactique; static const char* TN[3] = {"GRENADE", "FUMIGENE", "PAR DEFAUT"}; ligne("Tactique lancée", TN[t], "Touche grenade", 3, t); L.tactique = t == 2 ? -1 : t; }
        int nt = std::max(1, (int)TITAN_CLASSES.size()); L.titan = std::clamp(L.titan, 0, nt - 1);
        ligne("Classe de Titan", TITAN_CLASSES.empty() ? "-" : TITAN_CLASSES[L.titan].nom, TITAN_CLASSES.empty() ? "" : titan_resume(TITAN_CLASSES[L.titan]), nt, L.titan);
    }
    if (!stats.empty()) txt(stats, 0, -.30f, .9f, YELLOW, 1);
    txt(perso_lancer ? "Cette configuration sera utilisée pour la partie" : "Les classes personnalisées sont disponibles dans tous les modes", 0, -.43f, .75f, GRAY, 1);
    if (bouton(-.55f, -.47f, .42f, .06f, perso_lancer ? "< CHANGER DE MODE" : "< RETOUR", GRISB)) { nom_edit = false; page = perso_lancer ? PG_MODE : perso_retour; }
    if (bouton(0, -.47f, .42f, .06f, "CLASSES DE TITAN", ORANGEC)) { page = PG_TITAN; titan_retour = PG_PERSO; nom_edit = false; }
    if (perso_lancer && bouton(.55f, -.47f, .42f, .06f, "LANCER LA PARTIE", VERTC)) { LOADOUT_LIBRE = perso_tab; lancer(nullptr); }
}
static void page_titan() {
    fond_menu(); txt("CLASSES DE TITAN", 0, .45f, 2.6f, ORANGEC, 1);
    if (TITAN_CLASSES.empty()) titan_classes_defauts(); tsel = std::clamp(tsel, 0, (int)TITAN_CLASSES.size() - 1);
    for (int i = 0; i < (int)TITAN_CLASSES.size(); i++) if (bouton(-.66f, .32f - i * .07f, .4f, .06f, TITAN_CLASSES[i].nom, GRISB, i == tsel)) { tsel = i; nom_edit = false; }
    if ((int)TITAN_CLASSES.size() < MAX_TITAN_CLASSES && bouton(-.66f, .32f - TITAN_CLASSES.size() * .07f, .4f, .06f, "+ NOUVELLE CLASSE", VERTC)) {
        TitanClasse n = TITAN_CLASSES[tsel]; n.nom = "CLASSE " + std::to_string(TITAN_CLASSES.size() + 1); TITAN_CLASSES.push_back(n); tsel = (int)TITAN_CLASSES.size() - 1; nom_edit = true;
    }
    TitanClasse& c = TITAN_CLASSES[tsel]; float y = .32f;
    txt("Nom", -.38f, y + .012f, 1.0f, LIGHTGRAY);
    if (bouton(.16f, y, .5f, .05f, nom_edit ? c.nom + "_" : c.nom, nom_edit ? ORANGEC : GRISB)) nom_edit = !nom_edit;
    if (nom_edit) {
        int ch; while ((ch = GetCharPressed()) > 0) if (ch >= 32 && ch < 127 && c.nom.size() < 14) c.nom += (char)std::toupper(ch);
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !c.nom.empty()) c.nom.pop_back();
        if (IsKeyPressed(KEY_ENTER)) nom_edit = false;
    }
    y -= .07f;
    auto ligne = [&](const std::string& nom, const std::string& val, int n, int& v) {
        txt(nom, -.38f, y + .012f, 1.0f, LIGHTGRAY); if (bouton(-.02f, y, .06f, .05f, "<", GRISB)) v = cyc(v, -1, n);
        txt(val, .16f, y + .012f, 1.0f, WHITE, 1); if (bouton(.34f, y, .06f, .05f, ">", GRISB)) v = cyc(v, 1, n); y -= .07f; };
    c.chassis = std::clamp(c.chassis, 0, NB_CHASSIS - 1); c.arme = std::clamp(c.arme, 0, NB_ARMES_TITAN - 1); c.module = std::clamp(c.module, 0, NB_MODULES - 1);
    ligne("Châssis", CHASSIS_NOMS[c.chassis], NB_CHASSIS, c.chassis);
    ligne("Arme", ARME_TITAN_NOMS[c.arme], NB_ARMES_TITAN, c.arme);
    ligne("Module", MODULE_NOMS[c.module], NB_MODULES, c.module);
    { int t = c.teinte / 20; ligne("Couleur", std::to_string(c.teinte) + " deg", 18, t); c.teinte = t * 20; DrawRectangle((int)UX(.44f), (int)UY(y + .07f + .02f), (int)(.05f * SH()), (int)(.05f * SH()), toC(hsv((float)c.teinte, .5f, 1))); }
    txt(titan_resume(c), -.38f, y + .01f, .95f, YELLOW); y -= .05f;
    txt(std::string("Châssis : LEGER 300 PV rapide  -  STANDARD 400 PV  -  LOURD 600 PV lent\nModule : ") + MODULE_DESC[c.module], -.38f, y, .8f, GRAY);
    if (bouton(-.55f, -.44f, .38f, .07f, "< RETOUR", GRISB)) { page = titan_retour; nom_edit = false; }
    if (TITAN_CLASSES.size() > 1 && bouton(-.1f, -.44f, .3f, .07f, "SUPPRIMER", GRISB)) { TITAN_CLASSES.erase(TITAN_CLASSES.begin() + tsel); nom_edit = false; }
    if (bouton(.3f, -.44f, .36f, .07f, "PAR DEFAUT", GRISB)) { titan_classes_defauts(); tsel = 0; nom_edit = false; }
    txt("Le Titan (50 pts) apparaît avec le châssis, l'arme et le module de la classe de Titan choisie pour ta classe pilote.", 0, -.35f, .8f, GRAY, 1);
}
static bool touches_ouvert = false; static int capt_a = -1, capt_s = 0, capt_delai = 0;
static void page_touches() {
    DrawRectangle(0, 0, SW(), SH(), {0, 0, 0, 215}); txt("TOUCHES", 0, .46f, 2.4f, WHITE, 1);
    txt("Clique sur une case, puis appuie sur la touche ou le bouton voulu.   Echap : annuler   Suppr : effacer la case", 0, .40f, .9f, LIGHTGRAY, 1);
    txt("Les noms suivent la disposition QWERTY du clavier : sur AZERTY, la touche Z s'affiche W, Q s'affiche A, A s'affiche Q.", 0, .365f, .8f, GRAY, 1);
    if (capt_a >= 0) {
        if (capt_delai > 0) capt_delai--;
        else { int c = T::capter(); if (c >= 0) { T::affecter((T::Action)capt_a, capt_s, c == KEY_DELETE ? 0 : c); capt_a = -1; } else if (c == -2) capt_a = -1; }
    }
    const int PAR_COL = 13;
    for (int i = 0; i < T::NB; i++) {
        int col = i / PAR_COL, row = i % PAR_COL; float x0 = col == 0 ? -.86f : .06f, y = .30f - row * .056f;
        txt(T::libelle((T::Action)i), x0, y + .015f, .95f, LIGHTGRAY);
        for (int s = 0; s < 2; s++) {
            bool cap = capt_a == i && capt_s == s; std::string t = cap ? "..." : T::nom_code(T::code((T::Action)i, s));
            if (bouton(x0 + .50f + s * .18f, y, .17f, .05f, t, cap ? Color{200, 120, 20, 255} : GRISB) && capt_a < 0) { capt_a = i; capt_s = s; capt_delai = 2; }
        }
    }
    if (bouton(-.25f, -.47f, .35f, .06f, "REINITIALISER", GRISB)) { T::defauts(); capt_a = -1; }
    if (bouton(.25f, -.47f, .35f, .06f, "RETOUR", VERTC)) { touches_ouvert = false; capt_a = -1; sauver_config(); }
}
void ui_echap() {
    if (nom_edit) { nom_edit = false; return; }
    if (capt_a >= 0) { capt_a = -1; return; }
    if (touches_ouvert) { touches_ouvert = false; sauver_config(); return; }
    options_ouvert = !options_ouvert; if (!options_ouvert) sauver_config();
}
static void options_menu() {
    DrawRectangle(0, 0, SW(), SH(), {0, 0, 0, 170}); txt("OPTIONS", 0, .42f, 2.4f, WHITE, 1);
    float y = .32f;
    auto ligne = [&](const std::string& nom, std::string val, std::function<void(int)> chg) { txt(nom, -.38f, y + .012f, 1.1f, LIGHTGRAY); if (bouton(.12f, y, .06f, .05f, "-", GRISB)) chg(-1); txt(val, .27f, y + .012f, 1.1f, WHITE, 1); if (bouton(.42f, y, .06f, .05f, "+", GRISB)) chg(1); y -= .06f; };
    ligne("Sensibilité souris", std::to_string((int)REG.sensibilite), [](int d) { REG.sensibilite = clampf(REG.sensibilite + d * 5, 10, 120); });
    ligne("Champ de vision", std::to_string((int)REG.fov), [](int d) { REG.fov = clampf(REG.fov + d * 5, 80, 120); });
    ligne("Vitesse FOV", std::to_string((int)(REG.fov_vitesse * 10) / 10.0f).substr(0, 3), [](int d) { REG.fov_vitesse = clampf(REG.fov_vitesse + d * .2f, 0, 1.6f); });
    ligne("Souris Y inversée", REG.inverser_y ? "OUI" : "NON", [](int) { REG.inverser_y = !REG.inverser_y; });
    ligne("Carte (touche " + T::nom(T::CARTE) + ")", REG.carte == 0 ? "MASQUEE" : (REG.carte == 1 ? "PETITE" : "GRANDE"), [](int d) { REG.carte = ((REG.carte + d) % 3 + 3) % 3; });
    ligne("Graphismes (préréglage)", R.qualite, [](int d) { static const char* Q[3] = {"bas", "moyen", "haut"}; int i = R.qualite == "bas" ? 0 : (R.qualite == "moyen" ? 1 : 2); i = std::clamp(i + d, 0, 2); R.preset(Q[i]); });
    ligne("Ombres du soleil", R.ombres == 0 ? "NON" : (R.ombres == 1 ? "MOYENNES" : "HAUTES"), [](int d) { R.ombres = std::clamp(R.ombres + d, 0, 2); });
    ligne("Lueur, anti-crénelage", R.post ? "OUI" : "NON", [](int) { R.post = !R.post; });
    ligne("Plein écran", IsWindowFullscreen() ? "OUI" : "NON", [](int) { ToggleFullscreen(); });
    txt("Les graphismes 'bas' conviennent aux petites configurations ; 'haut' demande une carte graphique récente.", 0, y + .035f, .8f, GRAY, 1);
    if (bouton(0, -.27f, .4f, .06f, "CHANGER LES TOUCHES", ORANGEC)) touches_ouvert = true;
    if (bouton(0, -.35f, .4f, .06f, "REPRENDRE", VERTC)) { options_ouvert = false; sauver_config(); }
    if (page == PG_JEU && G::partie && G::partie->en_cours) { if (bouton(-.3f, -.44f, .4f, .06f, "MENU PRINCIPAL", GRISB)) { options_ouvert = false; G::partie->ouvrir_menu(); } }
    if (bouton(.3f, -.44f, .4f, .06f, "QUITTER", GRISB)) quitter_jeu();
}

// ------------------------------------------------------------------ minimap + HUD
struct RectMM { float x0, x1, z0, z1; }; static std::vector<RectMM> bats;
void hud_init_carte() { bats.clear(); for (auto& b : E::boxes) if ((b.x1 - b.x0) > 14 && (b.z1 - b.z0) > 14 && b.y1 > 5 && b.x1 - b.x0 < 60 && b.y0 == 0) bats.push_back({b.x0, b.x1, b.z0, b.z1}); }
static float mmT() { return REG.carte == 2 ? .62f : .36f; } static float mmX() { return REG.carte == 2 ? 0.0f : -.70f; } static float mmY() { return REG.carte == 2 ? 0.0f : -.14f; }
static Vector2 mmpos(float x, float z) { float k = mmT() / (2 * DEMI_MAP); return {UX(mmX() - x * k), UY(mmY() + z * k)}; }   // x inversé : repère raylib
static void tri(Vector2 c, float ang_deg, float s, Color col) {
    float a = rad(ang_deg); Vector2 d = {std::sin(a), -std::cos(a)}, p = {-d.y, d.x};
    Vector2 A = {c.x + d.x * s, c.y + d.y * s}, B = {c.x - d.x * s * .8f + p.x * s * .7f, c.y - d.y * s * .8f + p.y * s * .7f}, C = {c.x - d.x * s * .8f - p.x * s * .7f, c.y - d.y * s * .8f - p.y * s * .7f};
    DrawTriangle(A, C, B, col); DrawTriangle(A, B, C, col);
}
static void minimap(Player* p, bool aobj, V3 obj) {
    bool radar = p->capacite == CAP_RADAR && p->cap_t > 0; float rp = radar ? 170.0f : 80.0f, rz = radar ? 170.0f : 60.0f;
    float S = mmT() * SH(); Vector2 c = {UX(mmX()), UY(mmY())}; DrawRectangle((int)(c.x - S / 2), (int)(c.y - S / 2), (int)S, (int)S, {0, 0, 0, 140});
    float k = mmT() / (2 * DEMI_MAP) * SH();
    for (auto& b : bats) DrawRectangle((int)(c.x - b.x1 * k), (int)(c.y - b.z1 * k), std::max(1, (int)((b.x1 - b.x0) * k)), std::max(1, (int)((b.z1 - b.z0) * k)), {153, 166, 179, 150});
    if (aobj) { Vector2 q = mmpos(obj.x, obj.z); DrawCircleV(q, SH() * .009f, SKYBLUE); }
    for (auto o : G::pilotes) if (o != p && o->vivant && !o->elimine && hyp(o->pos.x - p->pos.x, o->pos.z - p->pos.z) < rp) DrawRectangleV(mmpos(o->pos.x, o->pos.z), {SH() * (radar ? .016f : .011f), SH() * (radar ? .016f : .011f)}, toC(o->couleur));
    int n = 0; for (auto z : G::zombies) { if (n >= (radar ? 140 : 40)) break; if ((z->pos.x - p->pos.x) * (z->pos.x - p->pos.x) + (z->pos.z - p->pos.z) * (z->pos.z - p->pos.z) < rz * rz) { Vector2 q = mmpos(z->pos.x, z->pos.z); DrawRectangleV(q, {SH() * (radar ? .010f : .007f), SH() * (radar ? .010f : .007f)}, z->geant ? RED : LIME); n++; } }
    if (p->titan && p->titan->vivant && p->titan->state == 1) DrawRectangleV(mmpos(p->titan->pos.x, p->titan->pos.z), {SH() * .012f, SH() * .012f}, ORANGE);
    if (radar) { for (auto t : G::titans) if (t->vivant && t != p->titan && t->state == 1) DrawRectangleV(mmpos(t->pos.x, t->pos.z), {SH() * .016f, SH() * .016f}, RED);
        DrawCircleLines((int)c.x, (int)c.y, S * .5f * (.2f + std::fmod((float)GetTime(), 1.5f) / 1.5f * .8f), SKYBLUE); }
    tri(mmpos(p->pos.x, p->pos.z), -p->yaw + 180 + 180, SH() * .014f, WHITE);
}
static std::string fmt2(int v) { char b[8]; snprintf(b, sizeof b, "%02d", v); return b; }
void hud_update(float dt) {
    hurt_a = std::max(0.0f, hurt_a - dt * .8f); hitm -= dt; hit_t -= dt; dmg_t -= dt;
    if (page == PG_JEU && G::partie && G::partie->en_cours && !options_ouvert && T::presse(T::CARTE)) REG.carte = (REG.carte + 1) % 3;   // petite -> grande -> masquée
    if (ban_t > 0) { ban_t -= dt; if (ban_t <= 0) ban_txt.clear(); }
    for (auto& m : feed) m.second -= dt; feed.erase(std::remove_if(feed.begin(), feed.end(), [](auto& m) { return m.second <= 0; }), feed.end());
}
static void hud_choix_classe(Partie* P) {
    DrawRectangle(0, 0, SW(), SH(), {0, 0, 0, 160});
    txt("TU ES MORT - CHOISIS TA CLASSE", 0, .38f, 2.2f, ORANGEC, 1);
    txt("Réapparition dans " + std::to_string((int)std::ceil(P->reste_choix_classe())) + " s   -   clique une classe ou touche 1-9   -   Entrée : garder la même", 0, .31f, 1.0f, WHITE, 1);
    const Classe* act = G::joueur->classe; const Classe* liste[9];
    for (int i = 0; i < 4; i++) liste[i] = &CLASSES[i]; for (int i = 0; i < NB_PERSO; i++) liste[4 + i] = &CLASSES_PERSO_C[i];
    for (int i = 0; i < 4; i++) { float x = -.66f + i * .44f; if (bouton(x, .17f, .4f, .17f, std::to_string(i + 1) + "\n" + liste[i]->nom, GRISB, liste[i] == act)) P->choisir_classe(liste[i]); txt(liste[i]->desc, x - .18f, .07f, .85f, LIGHTGRAY); }
    txt("Mes classes personnalisées", 0, -.04f, 1.0f, ORANGEC, 1);
    for (int i = 0; i < NB_PERSO; i++) { float x = -.72f + i * .36f; const Classe* c = liste[4 + i];
        if (bouton(x, -.12f, .34f, .1f, std::to_string(5 + i) + "\n" + c->nom, GRISB, c == act)) P->choisir_classe(c);
        txt(std::string(PRIMAIRE_NOMS[CLASSES_PERSO[i].primaire]) + " - " + PROFIL_NOMS[CLASSES_PERSO[i].profil], x - .16f, -.185f, .62f, LIGHTGRAY); }
    for (int i = 0; i < 9; i++) if (IsKeyPressed(KEY_ONE + i)) P->choisir_classe(liste[i]);
    if (bouton(0, -.34f, .6f, .07f, std::string("GARDER MA CLASSE : ") + (act ? act->nom : "-"), VERTC) || IsKeyPressed(KEY_ENTER)) P->choisir_classe(nullptr);
}
void hud_dessiner() {
    Partie* P = G::partie; Player* p = G::joueur; if (!P || !p) return; int W_ = SW(), H_ = SH();
    if (hud_est_nuit) DrawRectangle(0, 0, W_, H_, {0, 0, 15, 30});
    bool bas = p->vivant && p->hp < p->hp_max * .3f && p->mode == 0; float pulse = bas ? .18f + .12f * std::fabs(std::sin((float)GetTime() * 5)) : 0;
    float ha = std::max(hurt_a, pulse); if (ha > 0) DrawRectangle(0, 0, W_, H_, {255, 0, 0, (unsigned char)(ha * 255)});
    bool visee = p->zoom, lunette = visee && p->lunette; Color cc = hitm > 0 ? RED : WHITE;
    if (lunette) {
        float R_ = H_ * .45f; Vector2 c = {W_ / 2.0f, H_ / 2.0f};
        DrawRing(c, R_, std::sqrt((float)W_ * W_ + (float)H_ * H_), 0, 360, 80, BLACK);
        DrawLine((int)(c.x - R_), (int)c.y, (int)(c.x + R_), (int)c.y, BLACK); DrawLine((int)c.x, (int)(c.y - R_), (int)c.x, (int)(c.y + R_), BLACK);
    } else if (!visee) {
        int cx = W_ / 2, cy = H_ / 2, g = (int)(H_ * .012f), l = (int)(H_ * .012f);
        DrawLine(cx - g - l, cy, cx - g, cy, cc); DrawLine(cx + g, cy, cx + g + l, cy, cc); DrawLine(cx, cy - g - l, cx, cy - g, cc); DrawLine(cx, cy + g, cx, cy + g + l, cc); DrawPixel(cx, cy, cc);
    }
    if (hit_t > 0) {                                                // hit marker : croix en X autour du viseur (blanc touche, orange tête, rouge élimination)
        float al = clampf(hit_t / hit_max, 0, 1); int cx = W_ / 2, cy = H_ / 2; bool k = hit_type == 2;
        float r0 = H_ * (k ? .022f : .016f) * (1 + (1 - al) * .5f), r1 = r0 + H_ * (k ? .028f : (hit_type == 1 ? .022f : .016f)), th = H_ * (k ? .0045f : .003f), q = .70710678f;
        Color hc = k ? Color{255, 40, 40, 255} : (hit_type == 1 ? Color{255, 190, 40, 255} : Color{255, 255, 255, 255}); hc.a = (unsigned char)(255 * al);
        for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) DrawLineEx({cx + sx * r0 * q, cy + sy * r0 * q}, {cx + sx * r1 * q, cy + sy * r1 * q}, th, hc);
    }
    if (dmg_t > 0 && dmg_acc > 0) {
        float al = clampf(dmg_t / .5f, 0, 1); Color dc = hit_type == 2 ? RED : (hit_type == 1 ? ORANGE : WHITE); dc.a = (unsigned char)(255 * al);
        DrawText(TextFormat("%d", (int)std::lround(dmg_acc)), W_ / 2 + (int)(H_ * .04f), H_ / 2 + (int)(H_ * .012f), (int)(H_ * (hit_type == 2 ? .034f : .026f)), dc);
    }
    if (ban_t > 0 && !ban_txt.empty()) txt(ban_txt, 0, .27f, 2.6f, ORANGEC, 1);
    std::string fe; for (auto& m : feed) fe += m.first + "\n"; if (!fe.empty()) txt(fe, .88f, .16f, 1.0f, YELLOW, 2);
    if (!P->en_cours) return;
    float reste = P->temps_restant(); txt(fmt2((int)(reste / 60)) + ":" + fmt2((int)reste % 60), 0, .46f, 2, WHITE, 1); txt(P->phase_texte(), 0, .41f, 1.1f, WHITE, 1);
    txt(P->lignes_score(p), -.88f, .47f, 1.1f, WHITE); txt(P->info_mode(), 0, .315f, 1.1f, CYANC, 1);
    std::string etat;
    if (P->pause) etat = "PAUSE"; else if (p->elimine && !P->fini) etat = "ELIMINE - spectateur\n[" + T::nom(T::REJOUER) + "] relancer une partie"; else if (P->fini) etat = P->resultat + "\n[" + T::nom(T::REJOUER) + "] rejouer";
    else if (!p->vivant) etat = P->respawn_payant() ? "MORT - réapparition... (-" + std::to_string(COUT_RESPAWN) + " pts)" : std::string("MORT - réapparition dans quelques secondes...");
    if (!etat.empty()) txt(etat, 0, .12f, 2, WHITE, 1);
    V3 obj; bool aobj = P->objectif(obj) && !P->fini; float fr; Col cb;
    if (aobj) { float ang = deg(std::atan2(obj.x - p->pos.x, obj.z - p->pos.z)) - p->yaw; tri({UX(0), UY(.225f)}, -ang, SH() * .03f, SKYBLUE); }
    if (P->barre(fr, cb) && !P->fini) { DrawRectangle((int)UX(-.16f), (int)UY(.285f), (int)(.32f * H_), (int)(.02f * H_), {0, 0, 0, 140}); DrawRectangle((int)UX(-.16f), (int)UY(.282f), (int)(.32f * H_ * clampf(fr, 0, 1)), (int)(.014f * H_), toC(cb)); }
    ArmeP a = p->arme_active(); std::string tt; Color tc = ORANGE;
    if (p->mode == 1) { tt = "[" + T::nom(T::INTERAGIR) + "] EJECTION   [" + T::nom(T::MELEE) + "] EPEE"; txt("TITAN " + std::to_string((int)p->titan_hp), -.86f, -.405f, 1, WHITE);
        DrawRectangle((int)UX(-.86f), (int)UY(-.44f + .013f), (int)(.32f * H_), (int)(.026f * H_), {0, 0, 0, 140}); DrawRectangle((int)UX(-.86f), (int)UY(-.44f + .009f), (int)(.32f * H_ * clampf(p->titan_hp / std::max(1.0f, p->titan ? p->titan->hp_max : 400.0f), 0, 1)), (int)(.018f * H_), ORANGE); }
    else {
        Titan* t = p->titan;
        if (!t || !t->vivant) { if (p->titan_cd > 0) tt = "TITAN PRET DANS " + std::to_string((int)p->titan_cd + 1) + "s"; else if (p->score >= COUT_TITAN) tt = "[" + T::nom(T::TITAN) + "] APPELER LE TITAN (-" + std::to_string(COUT_TITAN) + " pts)"; else tt = "TITAN : " + std::to_string(COUT_TITAN) + " pts requis"; }
        else if (t->state == 0) tt = "TITANFALL EN COURS...";
        else { static std::map<std::string, std::string> O = {{"suivre", "SUIVRE"}, {"garder", "GARDER"}, {"aller", "ALLER AU POINT"}, {"attaquer", "ATTAQUER"}};
            if (dist(p->pos, t->pos) < 8) tt = "[" + T::nom(T::INTERAGIR) + "] EMBARQUER   -   ordre : " + O[t->ordre]; else tt = "TITAN : " + O[t->ordre] + "   [" + T::nom(T::ORDRE_SUIVRE) + "] suivre  [" + T::nom(T::ORDRE_GARDER) + "] garder  [" + T::nom(T::ORDRE_ALLER) + "] aller  [" + T::nom(T::ORDRE_ATTAQUER) + "] attaquer"; }
        float f = clampf(p->hp / std::max(1.0f, p->hp_max), 0, 1);
        txt("PV " + std::to_string(std::max(0, (int)p->hp)) + "   ARMURE " + std::to_string((int)p->armure), -.86f, -.405f, 1, WHITE);
        DrawRectangle((int)UX(-.86f), (int)UY(-.44f + .013f), (int)(.32f * H_), (int)(.026f * H_), {0, 0, 0, 140});
        DrawRectangle((int)UX(-.86f), (int)UY(-.44f + .009f), (int)(.32f * H_ * f), (int)(.018f * H_), toC({1 - f, .4f + .6f * f, .1f, 1}));
        DrawRectangle((int)UX(-.86f), (int)UY(-.468f + .006f), (int)(.32f * H_ * std::min(1.0f, p->armure / 50)), (int)(.012f * H_), {0, 150, 255, 255});
    }
    if (P->titan_autorise()) txt(tt, 0, .35f, 1.2f, tc, 1);
    if (p->desarme) txt("AUCUNE ARME", .88f, -.455f, 1.0f, ORANGE, 2);
    else if (a) {
        txt((p->mode == 0 ? "[" + T::nom(p->idx == 0 ? T::ARME1 : (p->idx == 1 ? T::ARME2 : T::ARME3)) + "] " : std::string()) + a->nom, .88f, -.455f, 1.0f, LIGHTGRAY, 2);
        if (!a->melee) txt(a->rech > 0 ? "RECHARGE" : (std::to_string(a->munitions) + " / " + (a->reserve < 0 ? "INF" : std::to_string(a->reserve))), .88f, -.40f, 2.2f, WHITE, 2);
    }
    if (p->mode == 0 && p->nb_tactique) txt(std::to_string(p->nb_tactique) + "x " + p->tactique, .88f, -.345f, 1.0f, LIGHTGRAY, 2);
    if (p->mode == 0) {
        float cd = p->capacite == CAP_GRAPPIN ? p->grappin_cd : p->cap_cd; bool actif = p->capacite != CAP_GRAPPIN && p->cap_t > 0;
        std::string st = actif ? "ACTIF " + std::to_string((int)std::ceil(p->cap_t)) + "s" : (cd > 0 ? std::to_string((int)std::ceil(cd)) + "s" : "PRET");
        txt("[" + T::nom(T::CAPACITE) + "] " + CAP_NOMS[p->capacite] + " : " + st, .88f, -.29f, 1.0f, actif ? SKYBLUE : (cd > 0 ? GRAY : CYANC), 2);
        txt("[" + T::nom(T::SOIN) + "] soin x" + std::to_string(p->craft.kits_soin) + "   [" + T::nom(T::ARMURE) + "] armure x" + std::to_string(p->craft.kits_armure), .88f, -.235f, 1.0f, LIGHTGRAY, 2);
        if (!p->desarme) txt(T::nom(T::ARME1) + " couteau  " + T::nom(T::ARME2) + " principale  " + T::nom(T::ARME3) + " pistolet", .88f, -.49f, .65f, GRAY, 2);
    }
    if (REG.carte > 0) minimap(p, aobj, obj);
    txt("Echap : options et touches", 0, -.485f, .7f, GRAY, 1);
    if (P->attend_choix_classe() && !P->pause && !P->fini) hud_choix_classe(P);
}

// ------------------------------------------------------------------ armes en vue subjective
static Col c3(float h, float s, float v) { return hsv(h, s, v); }
static const Col NOIR = gris(.08f), GANT = gris(.06f), CYANW{.2f, .95f, 1, 1}, ROUGEW{1, .08f, .08f, 1}, ORANGEW{1, .5f, .08f, 1};
static Col OR_ = hsv(45, .85f, .85f), LAITON = hsv(45, .75f, .6f), CHROME = gris(.85f), NOYER = hsv(25, .7f, .3f), ACIER = hsv(210, .08f, .92f), ACIER_S = hsv(210, .15f, .45f);
static std::vector<Cube> modele_cubes(const std::string& n) {
    auto K = [](float a, float b, float c, float x, float y, float z, Col col) { return Cube{{a, b, c}, {x, y, z}, col}; };
    if (n == "AR-15") return {K(.085f, .11f, .44f, 0, 0, .04f, c3(85, .38f, .27f)), K(.05f, .025f, .4f, 0, .07f, .05f, NOIR), K(.07f, .07f, .3f, 0, -.005f, .4f, c3(38, .42f, .52f)), K(.03f, .03f, .25f, 0, .01f, .7f, NOIR), K(.045f, .045f, .06f, 0, .01f, .84f, gris(.04f)), K(.075f, .11f, .26f, 0, -.01f, -.3f, c3(38, .42f, .5f)), K(.08f, .12f, .03f, 0, -.01f, -.44f, NOIR), K(.05f, .17f, .09f, 0, -.13f, .06f, c3(38, .42f, .45f)), K(.05f, .12f, .06f, 0, -.11f, -.1f, NOIR), K(.012f, .06f, .03f, -.03f, .1f, .1f, NOIR), K(.012f, .06f, .03f, .03f, .1f, .1f, NOIR), K(.07f, .012f, .03f, 0, .135f, .1f, NOIR), K(.011f, .011f, .01f, 0, .105f, .125f, ROUGEW)};
    if (n == "Kriss Vector") return {K(.1f, .1f, .34f, 0, 0, .04f, gris(.09f)), K(.07f, .04f, .3f, 0, .07f, .05f, gris(.15f)), K(.102f, .02f, .2f, 0, .02f, .05f, CYANW), K(.07f, .07f, .18f, 0, 0, .3f, gris(.12f)), K(.025f, .025f, .12f, 0, 0, .43f, gris(.04f)), K(.045f, .28f, .07f, 0, -.19f, .08f, gris(.09f)), K(.047f, .2f, .02f, 0, -.19f, .115f, CYANW), K(.06f, .05f, .2f, 0, .02f, -.25f, gris(.12f)), K(.045f, .09f, .05f, 0, -.09f, -.07f, NOIR), K(.04f, .08f, .04f, 0, -.07f, .28f, NOIR), K(.012f, .06f, .04f, -.03f, .1f, .1f, gris(.07f)), K(.012f, .06f, .04f, .03f, .1f, .1f, gris(.07f)), K(.07f, .012f, .04f, 0, .135f, .1f, gris(.07f)), K(.01f, .01f, .008f, 0, .1f, .125f, CYANW)};
    if (n == "DRS-50") return {K(.085f, .1f, .5f, 0, 0, .05f, c3(200, .05f, .92f)), K(.087f, .03f, .5f, 0, -.02f, .05f, c3(205, .35f, .45f)), K(.035f, .035f, .9f, 0, .01f, .8f, c3(210, .25f, .22f)), K(.06f, .06f, .12f, 0, .01f, 1.27f, NOIR), K(.055f, .055f, .32f, 0, .095f, .08f, gris(.1f)), K(.075f, .075f, .07f, 0, .095f, .27f, gris(.12f)), K(.075f, .075f, .07f, 0, .095f, -.1f, gris(.12f)), K(.05f, .05f, .01f, 0, .095f, .31f, {.3f, .6f, 1, 1}), K(.08f, .13f, .34f, 0, -.02f, -.38f, c3(200, .05f, .88f)), K(.07f, .04f, .2f, 0, .06f, -.35f, c3(205, .35f, .45f)), K(.05f, .1f, .07f, 0, -.09f, 0, NOIR), K(.05f, .1f, .06f, 0, -.1f, -.14f, NOIR), K(.012f, .13f, .012f, -.035f, -.09f, .55f, c3(210, .25f, .22f)), K(.012f, .13f, .012f, .035f, -.09f, .55f, c3(210, .25f, .22f))};
    if (n == "Pompe") return {K(.075f, .1f, .3f, 0, 0, 0, c3(210, .15f, .25f)), K(.077f, .05f, .12f, 0, 0, .02f, LAITON), K(.045f, .045f, .75f, 0, .025f, .5f, c3(210, .15f, .2f)), K(.035f, .035f, .55f, 0, -.03f, .42f, c3(210, .1f, .3f)), K(.075f, .065f, .22f, 0, -.03f, .3f, NOYER), K(.075f, .13f, .34f, 0, -.02f, -.32f, NOYER), K(.078f, .13f, .03f, 0, -.02f, -.5f, c3(25, .7f, .15f)), K(.014f, .03f, .014f, 0, .06f, .85f, OR_), K(.03f, .03f, .07f, .052f, 0, -.05f, ROUGEW), K(.03f, .03f, .07f, .052f, 0, .04f, ROUGEW), K(.03f, .03f, .07f, .052f, 0, .13f, ROUGEW)};
    if (n == "Couteau") return {K(.022f, .05f, .3f, 0, 0, .3f, ACIER), K(.02f, .03f, .18f, 0, -.02f, .36f, ACIER_S), K(.05f, .06f, .13f, 0, -.01f, .08f, gris(.12f)), K(.09f, .02f, .025f, 0, 0, .15f, gris(.2f)), K(.012f, .012f, .02f, 0, .02f, .02f, ORANGEW)};
    if (n == "Lance-roquettes") return {K(.12f, .12f, .8f, 0, .02f, .35f, gris(.2f)), K(.15f, .15f, .1f, 0, .02f, .8f, ORANGEW), K(.1f, .1f, .15f, 0, .02f, -.08f, gris(.12f)), K(.05f, .14f, .07f, 0, -.1f, .05f, NOIR), K(.04f, .05f, .1f, 0, .1f, .3f, ROUGEW)};
    if (n == "Épée") return {K(.06f, .024f, 1.35f, 0, 0, .98f, ACIER), K(.02f, .03f, 1.2f, 0, .013f, .98f, {.3f, .85f, 1, 1}), K(.03f, .02f, .1f, 0, 0, 1.68f, ACIER), K(.32f, .045f, .07f, 0, 0, .3f, ORANGEW), K(.05f, .055f, .3f, 0, 0, .12f, gris(.12f)), K(.075f, .075f, .06f, 0, 0, -.06f, c3(20, .9f, .6f))};
    return {K(.05f, .065f, .27f, 0, .01f, .05f, CHROME), K(.048f, .04f, .2f, 0, -.03f, .03f, gris(.55f)), K(.045f, .13f, .07f, 0, -.09f, -.06f, gris(.2f)), K(.047f, .1f, .04f, 0, -.09f, -.06f, OR_), K(.02f, .02f, .04f, 0, .01f, .2f, OR_), K(.014f, .024f, .014f, 0, .05f, -.07f, NOIR), K(.014f, .024f, .014f, 0, .05f, .17f, NOIR)};
}
V3 vm_ads(const std::string& n, bool titan) {
    V3 a = n == "AR-15" ? V3{0, -.105f, .8f} : n == "Kriss Vector" ? V3{0, -.1f, .62f} : n == "DRS-50" ? V3{0, -.095f, .85f} : n == "Pompe" ? V3{0, -.065f, .85f} : (n == "Couteau" || n == "Épée") ? V3{0, -.05f, .5f} : n == "Lance-roquettes" ? V3{0, -.09f, .7f} : V3{0, -.05f, .42f};
    return titan ? a * 2.6f : a;
}
struct Att { float rail_top, opt_z, bouche_y, bouche_z, bw, grip_y, grip_z, mag_cy, mag_w, mag_h, mag_d, mag_z, stock_top, stock_z, stock_len, stock_rear, laser_x, laser_y, laser_z; };   // points d'attache des accessoires, par arme
static Att att_de(const std::string& n) {
    Att a{.0425f, 0, .01f, .22f, .036f, -99, 0, -.09f, .045f, .13f, .07f, -.06f, -99, 0, 0, 0, 0, -.062f, .12f};   // pistolet
    if (n == "AR-15") a = {.0825f, .1f, .01f, .87f, .05f, -.05f, .5f, -.13f, .05f, .17f, .09f, .06f, .045f, -.3f, .24f, -.455f, .045f, 0, .55f};
    else if (n == "Kriss Vector") a = {.09f, .1f, 0, .49f, .04f, -.04f, .3f, -.19f, .045f, .28f, .07f, .08f, .045f, -.25f, .18f, -.35f, .045f, 0, .33f};
    else if (n == "DRS-50") a = {.05f, .05f, .01f, 1.33f, .06f, -.03f, .95f, -.09f, .05f, .1f, .07f, 0, .045f, -.38f, .3f, -.55f, .03f, .01f, .95f};
    else if (n == "Pompe") a = {.05f, .02f, .025f, .875f, .055f, -99, 0, 0, 0, 0, 0, 0, .045f, -.32f, .3f, -.5f, .04f, -.03f, .55f};
    return a;
}
static std::vector<int> viseurs_de(const std::string& n) {       // cubes des organes de visée d'origine, retirés quand une optique est montée
    if (n == "AR-15") return {9, 10, 11, 12}; if (n == "Kriss Vector") return {10, 11, 12, 13}; if (n == "Pompe") return {7}; if (n == "DRS-50" || n == "Couteau" || n == "Épée" || n == "Lance-roquettes") return {};
    return {5, 6};                                                    // pistolet
}
static float optique_hauteur(int o) { return o == 1 ? .035f : (o == 2 ? .043f : .05f); }   // hauteur du centre de la fenêtre au-dessus du rail
static Piece& vm_piece(const Arme& ar, bool titan) {
    static std::map<std::string, Piece> C; const std::string& n = ar.modele; bool melee = n == "Couteau" || n == "Épée";
    std::string k = n + (titan ? "T" : "") + "|" + std::to_string(ar.acc_o) + std::to_string(ar.acc_c) + std::to_string(ar.acc_p) + std::to_string(ar.acc_ch) + std::to_string(ar.acc_cr) + std::to_string(ar.acc_mu) + (ar.acc_l ? "L" : "");
    auto it = C.find(k); if (it != C.end()) return it->second;
    auto cubes = modele_cubes(n); bool perso = !melee && !titan && n != "Lance-roquettes";
    if (perso && n != "DRS-50" && ar.acc_o > 0) { auto idx = viseurs_de(n); std::sort(idx.rbegin(), idx.rend()); for (int i : idx) if (i < (int)cubes.size()) cubes.erase(cubes.begin() + i); }   // l'optique remplace le viseur d'origine
    cubes.push_back({{.07f, .07f, .14f}, {0, -.03f, .32f}, GANT}); cubes.push_back({{.07f, .09f, .1f}, {0, -.1f, -.1f}, GANT});
    if (perso) {
        Att at = att_de(n); auto K = [&](float a, float b, float c, float x, float y, float z, Col col) { cubes.push_back(Cube{{a, b, c}, {x, y, z}, col}); };
        float rt = at.rail_top, oz = at.opt_z; Col sombre = gris(.1f);
        if (n != "DRS-50") switch (ar.acc_o) {
            case 1: { float c = rt + .035f;                                                         // point rouge : cadre ouvert
                K(.04f, .012f, .08f, 0, rt + .006f, oz, sombre); K(.006f, .05f, .05f, -.019f, c, oz, sombre); K(.006f, .05f, .05f, .019f, c, oz, sombre); K(.044f, .008f, .05f, 0, c + .027f, oz, sombre);
                K(.007f, .007f, .004f, 0, c, oz - .02f, ROUGEW); break; }
            case 2: { float c = rt + .043f;                                                         // holographique : capot large, réticule en croix
                K(.05f, .014f, .1f, 0, rt + .007f, oz, gris(.12f)); K(.008f, .07f, .09f, -.026f, c, oz, gris(.12f)); K(.008f, .07f, .09f, .026f, c, oz, gris(.12f)); K(.06f, .01f, .09f, 0, c + .04f, oz, gris(.12f));
                K(.006f, .006f, .004f, 0, c, oz - .03f, CYANW); K(.003f, .016f, .004f, 0, c + .014f, oz - .03f, CYANW); K(.003f, .016f, .004f, 0, c - .014f, oz - .03f, CYANW);
                K(.016f, .003f, .004f, .014f, c, oz - .03f, CYANW); K(.016f, .003f, .004f, -.014f, c, oz - .03f, CYANW); break; }
            case 3: { float c = rt + .05f;                                                          // lunette 4x
                K(.04f, .03f, .02f, 0, rt + .015f, oz - .05f, sombre); K(.04f, .03f, .02f, 0, rt + .015f, oz + .1f, sombre);
                K(.05f, .05f, .3f, 0, c, oz + .02f, gris(.09f)); K(.065f, .065f, .05f, 0, c, oz + .19f, gris(.12f)); K(.056f, .056f, .03f, 0, c, oz - .15f, gris(.12f));
                K(.058f, .058f, .004f, 0, c, oz + .217f, {.3f, .6f, 1, 1}); K(.02f, .02f, .03f, 0, c + .04f, oz + .02f, gris(.2f)); break; }
            case 4: { float c = rt + .05f, L = .16f;                                                // ACOG : tube creux (on voit au travers), fibre optique ambre
                K(.05f, .012f, .1f, 0, rt + .006f, oz, sombre);
                K(.062f, .008f, L, 0, c + .027f, oz, gris(.12f)); K(.062f, .008f, L, 0, c - .027f, oz, gris(.12f)); K(.008f, .054f, L, -.027f, c, oz, gris(.12f)); K(.008f, .054f, L, .027f, c, oz, gris(.12f));
                K(.014f, .008f, L * .8f, 0, c + .037f, oz, ORANGEW); K(.07f, .01f, .04f, 0, c + .033f, oz + .1f, gris(.16f)); K(.07f, .01f, .04f, 0, c - .033f, oz + .1f, gris(.16f));
                K(.004f, .012f, .004f, 0, c + .004f, oz - .06f, ORANGEW); K(.014f, .004f, .004f, 0, c - .004f, oz - .06f, ORANGEW); break; }
            case 5: { float c = rt + .055f;                                                         // lunette 8x : longue, grosse cloche
                K(.04f, .035f, .02f, 0, rt + .015f, oz - .07f, sombre); K(.04f, .035f, .02f, 0, rt + .015f, oz + .12f, sombre);
                K(.055f, .055f, .42f, 0, c, oz + .03f, gris(.08f)); K(.08f, .08f, .08f, 0, c, oz + .26f, gris(.12f)); K(.06f, .06f, .04f, 0, c, oz - .2f, gris(.12f));
                K(.078f, .078f, .004f, 0, c, oz + .302f, {.35f, .55f, 1, 1}); K(.022f, .022f, .03f, 0, c + .045f, oz + .03f, gris(.22f)); K(.022f, .03f, .022f, .045f, c, oz + .03f, gris(.22f)); break; }
        }
        float s = at.bw, by = at.bouche_y, bz = at.bouche_z;
        switch (ar.acc_c) {
            case 1: K(s + .012f, s + .012f, .22f, 0, by, bz + .11f, gris(.1f)); K(s + .02f, s + .02f, .012f, 0, by, bz + .03f, gris(.2f)); K(s + .02f, s + .02f, .012f, 0, by, bz + .2f, gris(.2f)); K(s * .5f, s * .5f, .01f, 0, by, bz + .225f, NOIR); break;   // silencieux
            case 2: K(s + .012f, s + .012f, .06f, 0, by, bz + .03f, gris(.18f)); K(.014f, .014f, .03f, 0, by + (s + .012f) / 2, bz + .03f, NOIR); K(.014f, .014f, .03f, (s + .012f) / 2, by, bz + .03f, NOIR); K(.014f, .014f, .03f, -(s + .012f) / 2, by, bz + .03f, NOIR); break;   // compensateur
            case 3: K(s * .8f, s * .8f, .08f, 0, by, bz + .045f, gris(.12f)); for (int i = 0; i < 3; i++) K(s + .022f, s + .022f, .012f, 0, by, bz + .012f + i * .026f, gris(.24f)); break;   // frein de bouche : ailettes
            case 4: K(s * .75f, s * .75f, .2f, 0, by, bz + .1f, gris(.06f)); K(s + .014f, s + .014f, .1f, 0, by, bz + .04f, gris(.15f)); K(s, s, .015f, 0, by, bz + .205f, gris(.3f)); break;   // canon long
        }
        if (at.grip_y > -50) {
            float gy = at.grip_y, gz = at.grip_z;
            if (ar.acc_p == 1) { K(.05f, .018f, .07f, 0, gy - .01f, gz, gris(.12f)); K(.034f, .09f, .038f, 0, gy - .06f, gz, gris(.08f)); }                                         // verticale
            else if (ar.acc_p == 2) { K(.05f, .018f, .08f, 0, gy - .01f, gz + .01f, gris(.12f)); K(.034f, .045f, .045f, 0, gy - .045f, gz, gris(.08f)); K(.034f, .045f, .045f, 0, gy - .07f, gz + .03f, gris(.08f)); K(.034f, .045f, .045f, 0, gy - .095f, gz + .06f, gris(.08f)); }   // angulaire : inclinée
            else if (ar.acc_p == 3) { K(.056f, .075f, .07f, 0, gy - .04f, gz, gris(.1f)); for (int i = 0; i < 3; i++) K(.06f, .01f, .075f, 0, gy - .065f - i * .013f, gz, gris(.22f)); }            // stabilisatrice : bloc strié
        }
        if (at.stock_top > -50) {
            if (ar.acc_cr == 1) K(.06f, .035f, at.stock_len * .9f, 0, at.stock_top + .0175f, at.stock_z, c3(25, .5f, .22f));                                                          // appui-joue en cuir
            else if (ar.acc_cr == 2) { K(.09f, .17f, .045f, 0, -.012f, at.stock_rear - .02f, gris(.05f)); K(.05f, .03f, at.stock_len * .8f, 0, -.095f, at.stock_z, gris(.1f)); }       // plaque de couche + contrepoids
        }
        if (at.mag_h > 0) {
            float w = at.mag_w, h = at.mag_h, d = at.mag_d, mz = at.mag_z, bot = at.mag_cy - h / 2;
            if (ar.acc_ch == 1) { K(w + .002f, h * .65f, d + .004f, 0, bot - h * .325f, mz, gris(.07f)); K(w + .006f, .012f, d + .008f, 0, bot - h * .65f, mz, gris(.2f)); }                  // étendu
            else if (ar.acc_ch == 2) { K(w, h, d, w + .006f, at.mag_cy, mz, gris(.1f)); K(w * 2 + .007f, .02f, d + .004f, (w + .006f) / 2, at.mag_cy + h * .12f, mz, ORANGEW); }           // deux chargeurs accolés
            else if (ar.acc_ch == 3) { K(.085f, .1f, .13f, 0, bot - .035f, mz, gris(.08f)); K(.09f, .02f, .135f, 0, bot - .035f, mz, gris(.25f)); K(.092f, .06f, .03f, 0, bot - .035f, mz, gris(.14f)); }   // tambour
            if (ar.acc_mu == 1) K(w + .004f, .018f, d + .004f, 0, at.mag_cy + h * .25f, mz, {1, .5f, .1f, 1});                                                                         // bande orange : perforantes
            else if (ar.acc_mu == 2) K(w + .004f, .018f, d + .004f, 0, at.mag_cy + h * .25f, mz, {1, .9f, .2f, 1});                                                                   // bande jaune : haute cadence
        }
        if (ar.acc_l) { K(.02f, .03f, .06f, at.laser_x, at.laser_y, at.laser_z, gris(.1f)); K(.01f, .01f, .008f, at.laser_x, at.laser_y, at.laser_z + .034f, ROUGEW); }
    }
    if (titan && !melee) { cubes.push_back({{.14f, .05f, .5f}, {0, .1f, .1f}, c3(20, .9f, .75f)}); cubes.push_back({{.09f, .014f, .4f}, {0, .045f, .05f}, ORANGEW}); cubes.push_back({{.12f, .12f, .05f}, {0, 0, .62f}, c3(20, .9f, .55f)}); }
    return C.emplace(k, baker(cubes)).first->second;
}
V3 vm_ads(const Arme& a, bool titan) {                              // l'optique montée décide de la ligne de visée
    V3 v = vm_ads(a.modele, titan);
    if (!titan && a.modele != "DRS-50" && (a.acc_o == 1 || a.acc_o == 2 || a.acc_o == 4)) v.y = -(att_de(a.modele).rail_top + optique_hauteur(a.acc_o));
    return v;
}
static Matrix basis(V3 R_, V3 U, V3 F, V3 p) { return Matrix{R_.x, U.x, F.x, p.x, R_.y, U.y, F.y, p.y, R_.z, U.z, F.z, p.z, 0, 0, 0, 1}; }
void viewmodel_dessiner(Player* p) {
    if (!p->vivant || p->elimine || p->lunette || p->grimpe || p->desarme) return; auto a = p->arme_active(); if (!a) return;
    bool titan = a->titan; V3 R_ = p->right3(), F = p->fwd3(), U = cross3(R_, F), o = p->oeil();
    float k = titan ? 2.6f : 1.0f; V3 pos = o + R_ * p->gun.x + U * p->gun.y + F * p->gun.z;
    Matrix base = basis(R_, U, F, pos); Matrix sc = MatrixScale(k, k, k);
    if (p->run_k > .01f) base = MatrixMultiply(MatrixMultiply(MatrixRotateX(rad(20 * p->run_k)), MatrixRotateY(rad(-14 * p->run_k))), base);   // arme abaissée en sprint
    if (p->melee_t > 0) { float pr = 1 - p->melee_t / .3f, s = std::sin(pr * 3.14159f); base = MatrixMultiply(MatrixMultiply(MatrixRotateX(rad(-55 * s)), MatrixRotateY(rad(30 * s))), base); }
    ::dessiner(vm_piece(*a, titan), MatrixMultiply(sc, base), 2, 0);
    if (p->flash_t > 0 && !a->melee) {
        struct F_ { V3 m; float t; Col c; }; V3 mz = a->modele == "AR-15" ? V3{0, .01f, .88f} : a->modele == "Kriss Vector" ? V3{0, 0, .5f} : a->modele == "DRS-50" ? V3{0, .01f, 1.35f} : a->modele == "Pompe" ? V3{0, .02f, .9f} : a->modele == "Lance-roquettes" ? V3{0, .02f, .85f} : V3{0, .01f, .23f};
        float t = a->modele == "AR-15" ? .24f : a->modele == "Kriss Vector" ? .2f : a->modele == "DRS-50" ? .45f : a->modele == "Pompe" ? .5f : a->modele == "Lance-roquettes" ? .5f : .16f;
        Col c = a->modele == "Kriss Vector" ? Col{.4f, .95f, 1, .95f} : a->modele == "DRS-50" ? Col{.85f, .92f, 1, .95f} : a->modele == "Pompe" ? Col{1, .5f, .1f, .95f} : Col{1, .8f, .3f, .95f};
        if (a->acc_c == 1) t *= .25f;                                 // silencieux : flash réduit
        V3 w = Vector3Transform(mz * k, base); DrawSphereEx(w, t * k * .5f, 6, 6, toC(c));
    }
}
void sauver_config() {
    FILE* f = fopen("falling_light.cfg", "w"); if (!f) return;
    fprintf(f, "sensibilite %f\nfov %f\nfov_vitesse %f\ninverser_y %d\nqualite %s\nombres %d\npost %d\n", REG.sensibilite, REG.fov, REG.fov_vitesse, REG.inverser_y ? 1 : 0, R.qualite.c_str(), R.ombres, R.post ? 1 : 0);
    for (int i = 0; i < NB_LOADOUTS; i++) { const Loadout& L = LOADOUTS[i]; fprintf(f, "loadout %d %d %d %d %d %d %d %d %d\n", i, L.acc.optique, L.acc.canon, L.acc.poignee, L.acc.chargeur, L.acc.laser ? 1 : 0, L.capacite, L.tactique, L.titan); }
    fprintf(f, "carte %d\n", REG.carte);
    for (int i = 0; i < NB_LOADOUTS; i++) { const Loadout& L = LOADOUTS[i]; fprintf(f, "accplus %d %d %d %d %d %d %d %d\n", i, L.acc.crosse, L.acc.munitions, L.pist.optique, L.pist.canon, L.pist.chargeur, L.pist.laser ? 1 : 0, L.pist.munitions); }
    for (int i = 0; i < NB_PERSO; i++) { std::string n = CLASSES_PERSO[i].nom.empty() ? "PERSO" : CLASSES_PERSO[i].nom; for (char& ch : n) if (ch == ' ') ch = '_'; fprintf(f, "classe_perso %d %d %d %s\n", i, CLASSES_PERSO[i].primaire, CLASSES_PERSO[i].profil, n.c_str()); }
    for (auto& c : TITAN_CLASSES) { std::string n = c.nom.empty() ? "CLASSE" : c.nom; for (char& ch : n) if (ch == ' ') ch = '_'; fprintf(f, "titan_classe %s %d %d %d %d\n", n.c_str(), c.chassis, c.arme, c.module, c.teinte); }
    T::ecrire(f); fclose(f);
}
void charger_config() {
    FILE* f = fopen("falling_light.cfg", "r"); if (!f) return; char l[160], nm[40]; int li[9]; bool titan_lu = false;
    while (fgets(l, sizeof l, f)) {
        float v; char q[16]; int i;
        if (sscanf(l, "sensibilite %f", &v) == 1) REG.sensibilite = clampf(v, 5, 200); else if (sscanf(l, "fov_vitesse %f", &v) == 1) REG.fov_vitesse = clampf(v, 0, 3);
        else if (sscanf(l, "fov %f", &v) == 1) REG.fov = clampf(v, 60, 130); else if (sscanf(l, "inverser_y %d", &i) == 1) REG.inverser_y = i != 0;
        else if (sscanf(l, "qualite %15s", q) == 1) R.preset(q); else if (sscanf(l, "ombres %d", &i) == 1) R.ombres = std::clamp(i, 0, 2); else if (sscanf(l, "post %d", &i) == 1) R.post = i != 0;
        else if (sscanf(l, "carte %d", &i) == 1) REG.carte = std::clamp(i, 0, 2);
        else if (sscanf(l, "loadout %d %d %d %d %d %d %d %d %d", &li[0], &li[1], &li[2], &li[3], &li[4], &li[5], &li[6], &li[7], &li[8]) == 9) {
            if (li[0] >= 0 && li[0] < NB_LOADOUTS) { Loadout& L = LOADOUTS[li[0]]; L.acc.optique = std::clamp(li[1], 0, NB_OPTIQUE - 1); L.acc.canon = std::clamp(li[2], 0, NB_CANON - 1); L.acc.poignee = std::clamp(li[3], 0, NB_POIGNEE - 1); L.acc.chargeur = std::clamp(li[4], 0, NB_CHARGEUR - 1); L.acc.laser = li[5] != 0; L.capacite = std::clamp(li[6], 0, CAP_NB - 1); L.tactique = std::clamp(li[7], -1, 1); L.titan = std::max(0, li[8]); }
        } else if (sscanf(l, "accplus %d %d %d %d %d %d %d %d", &li[0], &li[1], &li[2], &li[3], &li[4], &li[5], &li[6], &li[7]) == 8) {
            if (li[0] >= 0 && li[0] < NB_LOADOUTS) { Loadout& L = LOADOUTS[li[0]]; L.acc.crosse = std::clamp(li[1], 0, NB_CROSSE - 1); L.acc.munitions = std::clamp(li[2], 0, NB_MUNITIONS - 1); L.pist.optique = std::clamp(li[3], 0, 2); L.pist.canon = std::clamp(li[4], 0, 3); L.pist.chargeur = std::clamp(li[5], 0, 2); L.pist.laser = li[6] != 0; L.pist.munitions = std::clamp(li[7], 0, NB_MUNITIONS - 1); }
        } else if (sscanf(l, "classe_perso %d %d %d %39s", &li[0], &li[1], &li[2], nm) == 4) {
            if (li[0] >= 0 && li[0] < NB_PERSO) { ClassePerso& P = CLASSES_PERSO[li[0]]; P.nom = nm; for (char& ch : P.nom) if (ch == '_') ch = ' '; P.primaire = std::clamp(li[1], 0, 3); P.profil = std::clamp(li[2], 0, 2); }
        } else if (sscanf(l, "titan_classe %39s %d %d %d %d", nm, &li[0], &li[1], &li[2], &li[3]) == 5) {
            if (!titan_lu) { TITAN_CLASSES.clear(); titan_lu = true; }
            if ((int)TITAN_CLASSES.size() < MAX_TITAN_CLASSES) { TitanClasse c; c.nom = nm; for (char& ch : c.nom) if (ch == '_') ch = ' '; c.chassis = std::clamp(li[0], 0, NB_CHASSIS - 1); c.arme = std::clamp(li[1], 0, NB_ARMES_TITAN - 1); c.module = std::clamp(li[2], 0, NB_MODULES - 1); c.teinte = ((li[3] % 360) + 360) % 360; TITAN_CLASSES.push_back(c); }
        } else T::lire_ligne(l);
    }
    fclose(f);
}
bool ui_menus() {   // retourne true si une page de menu est affichée (pas de monde 3D)
    perso_sync();
    if (page == PG_JEU) return false;
    if (page == PG_ACCUEIL) page_accueil(); else if (page == PG_MODE) page_mode(); else if (page == PG_PERSO) page_perso(); else if (page == PG_TITAN) page_titan(); else page_classe();
    return true;
}
void ui_options() { if (options_ouvert) { if (touches_ouvert) page_touches(); else options_menu(); } }
void ui_auto(const std::string& m, bool n, int cl) { sel_mode = m; sel_nuit = n; lancer(cl < 0 ? nullptr : &CLASSES[cl]); }


// ---- sonde radar : contours des ennemis à travers les murs (dessiné dans la scène 3D)
void radar_dessiner(Player* p) {
    if (!p->vivant || p->elimine || p->mode != 0 || p->capacite != CAP_RADAR || p->cap_t <= 0) return;
    rlDisableDepthTest();
    auto boite = [&](Cible* c, Color col) { DrawCubeWires({c->pos.x, c->pos.y + c->h * .5f, c->pos.z}, c->r * 2, c->h, c->r * 2, col); };
    for (auto o : G::pilotes) if (o != p && o->vivant && !o->elimine && dist(o->pos, p->pos) < 170) boite(o, G::allies(p, o) ? SKYBLUE : RED);
    int n = 0; for (auto z : G::zombies) { if (n >= 80) break; if (z->vivant && dist(z->pos, p->pos) < 120) { boite(z, z->geant ? ORANGE : LIME); n++; } }
    for (auto t : G::titans) if (t->vivant && t->state == 1 && t != p->titan) boite(t, G::allies(p, t) ? SKYBLUE : RED);
    rlEnableDepthTest();
}