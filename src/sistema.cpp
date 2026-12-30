// Trato con el sistema: bateria, hora, brillo, volumen, apagado y lanzamiento de juegos.
// Se usan los mismos mecanismos que ya trae goodluckOS (appctl, doas, amixer, sysfs).
#include "base.h"
#include <cstdio>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <fstream>

namespace sis {

std::string raiz(const std::string& ruta) {
    static const char* r = SDL_getenv("INTERFAZ_RAIZ");
    return r && *r ? std::string(r) + ruta : ruta;
}

static bool leerEntero(const std::string& ruta, int* v) {
    std::ifstream in(ruta);
    return (bool)(in >> *v);
}

int bateria(bool* cargando) {
    if (cargando) *cargando = false;
    std::string base = raiz("/sys/class/power_supply");
    DIR* d = opendir(base.c_str());
    if (!d) return -1;
    int nivel = -1;
    while (dirent* e = readdir(d)) {
        if (e->d_name[0] == '.') continue;
        std::string dir = base + "/" + e->d_name;
        std::ifstream tipo(dir + "/type");
        std::string t;
        if (!(tipo >> t) || t != "Battery") continue;
        int cap;
        if (!leerEntero(dir + "/capacity", &cap)) continue;
        nivel = std::clamp(cap, 0, 100);
        std::ifstream est(dir + "/status");
        std::string s;
        if (cargando && (est >> s)) *cargando = s == "Charging" || s == "Full";
        break;
    }
    closedir(d);
    return nivel;
}

std::string hora() {
    time_t t = time(nullptr);
    struct tm tmv;
    localtime_r(&t, &tmv);
    if (tmv.tm_year + 1900 < 2024) return "";      // reloj sin poner en hora: mejor no mostrarlo
    char b[8];
    snprintf(b, sizeof b, "%02d:%02d", tmv.tm_hour, tmv.tm_min);
    return b;
}

static std::string dirBrillo() {
    if (const char* e = SDL_getenv("INTERFAZ_BRILLO")) return e;
    std::string base = "/sys/class/backlight";
    std::string hallado;
    if (DIR* d = opendir(base.c_str())) {
        while (dirent* e = readdir(d))
            if (e->d_name[0] != '.') { hallado = base + "/" + e->d_name; break; }
        closedir(d);
    }
    return hallado;
}

bool brillo(int* valor, int* max) {
    std::string d = dirBrillo();
    if (d.empty()) return false;
    return leerEntero(d + "/brightness", valor) && leerEntero(d + "/max_brightness", max) && *max > 0;
}

void ponerBrillo(int valor) {
    std::string d = dirBrillo();
    if (d.empty()) return;
    std::ofstream out(d + "/brightness");
    out << valor << "\n";
}

// Igual que volstep.sh, la orden de las teclas de volumen: control "Headphone" de la tarjeta 0.
int volumen() {
    vigia::Paso paso("leer el volumen (amixer)");
    FILE* p = popen("amixer -c 0 sget Headphone 2>/dev/null", "r");
    if (!p) return -1;
    char linea[256];
    int v = -1;
    while (fgets(linea, sizeof linea, p)) {
        const char* c = strchr(linea, '[');
        int n;
        if (v < 0 && c && sscanf(c, "[%d%%]", &n) == 1) v = std::clamp(n, 0, 100);
    }
    pclose(p);
    return v;
}

void ponerVolumen(int v) {
    vigia::Paso paso("cambiar el volumen (amixer)");
    char orden[128];
    v = std::clamp(v, 0, 100);
    if (v == 0) snprintf(orden, sizeof orden, "amixer -q -c 0 sset Headphone 0%% mute >/dev/null 2>&1");
    else snprintf(orden, sizeof orden, "amixer -q -c 0 sset Headphone %d%% unmute >/dev/null 2>&1", v);
    if (system(orden) != 0) SDL_Log("interfaz: amixer no pudo cambiar el volumen");
}

bool comoApp() { return SDL_getenv("INTERFAZ_APP") != nullptr; }

static std::string comillas(const std::string& s) {
    std::string out = "'";
    for (char c : s) { if (c == '\'') out += "'\\''"; else out += c; }
    return out + "'";
}

// Pide a appd que abra el juego, exactamente como Puppy. appd mata a continuacion al lanzador
// para dejarle toda la memoria al juego, y lo vuelve a arrancar cuando el juego termina.
bool lanzar(const Entrada& e) {
    const char* lanzador = SDL_getenv("INTERFAZ_LANZADOR");
    std::string orden = std::string(lanzador ? lanzador : "doas appctl launch-application") + " " + comillas(cat::ordenDe(e));
    if (e.terminal) orden += " 1";
    return system(orden.c_str()) == 0;
}

void apagar() {
    const char* o = SDL_getenv("INTERFAZ_APAGAR");
    if (system(o ? o : "doas /sbin/poweroff") != 0) SDL_Log("interfaz: no se pudo apagar");
}

void reiniciar() {
    const char* o = SDL_getenv("INTERFAZ_REINICIAR");
    if (system(o ? o : "doas /sbin/reboot") != 0) SDL_Log("interfaz: no se pudo reiniciar");
}

}  // namespace sis
