#!/bin/bash
# Linux / macOS :  ./build.sh   puis   ./build/falling_light

# Se placer dans le dossier du script et récupérer son chemin absolu
cd "$(dirname "$0")" || exit 1
PROJECT_DIR="$(pwd)"

# Compilation du projet
if cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j; then
    echo "OK -> ./build/falling_light"

    # Détection du dossier Bureau (gère ~/Bureau, ~/Desktop, etc.)
    DESKTOP_DIR=$(xdg-user-dir DESKTOP 2>/dev/null)
    if [ -z "$DESKTOP_DIR" ] || [ ! -d "$DESKTOP_DIR" ]; then
        if [ -d "$HOME/Bureau" ]; then
            DESKTOP_DIR="$HOME/Bureau"
        else
            DESKTOP_DIR="$HOME/Desktop"
        fi
    fi

    # Création du fichier .desktop sur le bureau
    SHORTCUT_PATH="$DESKTOP_DIR/falling_light.desktop"
    
    cat <<EOF > "$SHORTCUT_PATH"
[Desktop Entry]
Version=1.0
Type=Application
Name=Falling Light
Comment=Lancer Falling Light
Exec="$PROJECT_DIR/build/falling_light"
Path=$PROJECT_DIR/build
Icon=applications-games
Terminal=false
Categories=Game;
EOF

    # Rendre le raccourci exécutable (indispensable sous Ubuntu)
    chmod +x "$SHORTCUT_PATH"
    
    # Autoriser le lancement directement (évite l'icône barrée sur GNOME/Ubuntu)
    gio set "$SHORTCUT_PATH" metadata::trusted true 2>/dev/null || true

    echo "Raccourci créé sur le bureau : $SHORTCUT_PATH"
else
    echo "Erreur lors de la compilation."
    exit 1
fi