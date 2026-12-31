// Estado que se conserva: ajustes, recientes y favoritos. Se guarda de forma atomica
// (fichero temporal + rename) para que un apagon no deje nada a medias.
#include "base.h"
#include <cerrno>
#include <ctime>
#include <fcntl.h>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

namespace estado {

Ajustes aj;
std::vector<std::string> recientes, favoritos;
std::atomic<bool> falloGuardar{false};
static std::string arranque;             // clave del juego que se abre al encender

// Se guardan mas de los que se ven, porque los juegos de consola van aparte (delante, en su consola) y no
// deben echar a los ports. El fichero es el de siempre, lo ultimo primero: la 1.6 lee sus 24 primeras lineas.
constexpr size_t MAX_RECIENTES = 96, VER_RECIENTES = 24, VER_EN_CONSOLA = 8, CONSOLA_CORTA = 12;

static std::string carpeta() {
    if (const char* e = SDL_getenv("INTERFAZ_DATOS")) return e;
    return sis::raiz("/home/player/.config/interfaz");
}
static std::string temporal(const char* nombre) {
    if (const char* e = SDL_getenv("INTERFAZ_TMP")) return std::string(e) + "/" + nombre;
    return std::string("/dev/shm/") + nombre;
}

static void crearCarpetas(const std::string& ruta) {
    for (size_t i = 1; i <= ruta.size(); ++i)
        if (i == ruta.size() || ruta[i] == '/') mkdir(ruta.substr(0, i).c_str(), 0755);
}

static bool escribir(const std::string& ruta, const std::string& datos) {
    std::string tmp = ruta + ".tmp";
    int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    size_t hecho = 0;
    bool ok = true;
    while (hecho < datos.size()) {
        ssize_t n = write(fd, datos.data() + hecho, datos.size() - hecho);
        if (n < 0) { if (errno == EINTR) continue; ok = false; break; }
        hecho += (size_t)n;
    }
    if (ok && fsync(fd) != 0) ok = false;
    if (close(fd) != 0) ok = false;
    if (ok && rename(tmp.c_str(), ruta.c_str()) != 0) ok = false;
    if (!ok) { unlink(tmp.c_str()); return false; }
    // En FAT el rename libera el fichero anterior: si el directorio no llega a la tarjeta antes de un
    // apagon, la entrada vieja se queda apuntando a espacio libre y el fichero se pierde.
    int dfd = open(ruta.substr(0, ruta.rfind('/')).c_str(), O_RDONLY | O_DIRECTORY);
    if (dfd >= 0) { fsync(dfd); close(dfd); }
    return ok;
}

// Un fsync en una SD lenta pasa de medio segundo: se escribe en segundo plano. Si un fichero cambia otra vez
// antes de llegarle el turno, solo se escribe la ultima version. Sin datos, el fichero se borra.
static std::mutex mxPend;
static std::map<std::string, std::string> pendientes;

static void guardar(const std::string& ruta, const std::string& datos) {
    std::lock_guard<std::mutex> l(mxPend);
    bool encargado = pendientes.count(ruta) > 0;
    pendientes[ruta] = datos;
    if (encargado) return;
    fondo::pedir(fondo::TARJETA, "guardar en la tarjeta", [ruta] {
        std::string datos;
        {
            std::lock_guard<std::mutex> l(mxPend);
            datos = std::move(pendientes[ruta]);
            pendientes.erase(ruta);
        }
        crearCarpetas(ruta.substr(0, ruta.rfind('/')));
        bool ok = datos.empty() ? unlink(ruta.c_str()) == 0 || errno == ENOENT : escribir(ruta, datos);
        if (!ok) falloGuardar = true;
    });
}

static std::vector<std::string> leerLineas(const std::string& ruta) {
    std::vector<std::string> out;
    std::ifstream in(ruta);
    std::string l;
    while (std::getline(in, l)) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (!l.empty()) out.push_back(l);
    }
    return out;
}

void cargar() {
    std::string dir = carpeta();
    auto ajustes = leerLineas(dir + "/ajustes.ini");
    for (auto& l : ajustes) {
        size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        std::string k = l.substr(0, eq), v = l.substr(eq + 1);
        if (k == "interfaz" && (v == "puppy" || temaDe(v) >= 0)) aj.interfaz = v;
        else if (k == "sw_oscuro") aj.swOscuro = v == "1";
        else if (k == "ps_color") aj.psColor = std::clamp(atoi(v.c_str()), 0, PS_COLORES - 1);
        else if (k == "animado") aj.animado = v != "0";
        else if (k == "inicio") aj.inicioRecientes = v == "recientes";
        else if (k == "sonido") aj.sonido = std::clamp(atoi(v.c_str()), -1, 2);
        else if (k == "idioma") aj.idioma = idiomaDe(v);
        else if (k == "fps") aj.verFps = v == "1";
    }
    // Quien ya usaba el menu antes de que hubiera idiomas lo conserva en espanol; al estrenarlo, se pregunta.
    if (aj.idioma < 0 && !ajustes.empty()) aj.idioma = 0;
    recientes = leerLineas(dir + "/recientes.txt");
    favoritos = leerLineas(dir + "/favoritos.txt");
    if (recientes.size() > MAX_RECIENTES) recientes.resize(MAX_RECIENTES);
    // Arranque automatico: mismo fichero y formato que usa Puppy: "# categoria<TAB>nombre", igual que Entrada::clave().
    auto l = leerLineas(sis::raiz("/home/player/autolaunch"));
    arranque = !l.empty() && l[0].compare(0, 2, "# ") == 0 ? l[0].substr(2) : "";
}

void guardarAjustes() {
    std::ostringstream o;
    if (aj.idioma >= 0) o << "idioma=" << kIdiomas[aj.idioma].id << "\n";
    o << "interfaz=" << aj.interfaz << "\nsw_oscuro=" << (aj.swOscuro ? 1 : 0)
      << "\nps_color=" << aj.psColor << "\nanimado=" << (aj.animado ? 1 : 0)
      << "\ninicio=" << (aj.inicioRecientes ? "recientes" : "biblioteca")
      << "\nsonido=" << aj.sonido << "\nfps=" << (aj.verFps ? 1 : 0) << "\n";
    guardar(carpeta() + "/ajustes.ini", o.str());
}

// Solo se escribe la lista que cambio.
static void guardarLista(const char* nombre, const std::vector<std::string>& lista) {
    std::string t;
    for (auto& s : lista) t += s + "\n";
    guardar(carpeta() + "/" + nombre, t.empty() ? "\n" : t);
}

bool esFavorito(const std::string& clave) {
    return std::find(favoritos.begin(), favoritos.end(), clave) != favoritos.end();
}

void alternarFavorito(const std::string& clave) {
    auto it = std::find(favoritos.begin(), favoritos.end(), clave);
    if (it != favoritos.end()) favoritos.erase(it); else favoritos.push_back(clave);
    guardarLista("favoritos.txt", favoritos);
    aplicarListas();
}

void anotarReciente(const std::string& clave) {
    auto it = std::find(recientes.begin(), recientes.end(), clave);
    if (it != recientes.end()) recientes.erase(it);
    recientes.insert(recientes.begin(), clave);
    if (recientes.size() > MAX_RECIENTES) recientes.resize(MAX_RECIENTES);
    guardarLista("recientes.txt", recientes);
    aplicarListas();
}

// Los ultimos juegos abiertos de cada consola salen repetidos delante de su lista, que sigue entera y en
// orden detras. Se hace una vez por catalogo, para que la lista no se mueva con el cursor encima.
static void recientesDeConsola() {
    static unsigned para = 0;
    if (para == cat::gen) return;
    para = cat::gen;
    std::vector<int> rec;
    for (auto& k : recientes) {
        int i = cat::buscar(k);
        if (i >= 0 && cat::E[i].rom()) { rec.push_back(i); cat::E[i].reciente = true; }
    }
    if (rec.empty()) return;
    for (auto& c : cat::C) {
        if (c.consola < 0 || c.ents.size() <= CONSOLA_CORTA) continue;      // si cabe a la vista, basta la marca
        std::vector<int> suyos;
        for (int i : rec) if (suyos.size() < VER_EN_CONSOLA && std::find(c.ents.begin(), c.ents.end(), i) != c.ents.end()) suyos.push_back(i);
        c.recientes = (int)suyos.size();
        c.ents.insert(c.ents.begin(), suyos.begin(), suyos.end());
    }
}

void aplicarListas() {
    if (cat::C.size() < 2) return;
    recientesDeConsola();
    auto volcar = [](Categoria& c, const std::vector<std::string>& claves, bool ordenar) {
        c.ents.clear();
        for (auto& k : claves) {
            int i = cat::buscar(k);
            if (i < 0) continue;
            if (!ordenar && (cat::E[i].rom() || c.ents.size() >= VER_RECIENTES)) continue;   // recientes: sin juegos de consola
            c.ents.push_back(i);
        }
        if (ordenar)
            std::stable_sort(c.ents.begin(), c.ents.end(), [](int l, int r) {
                return SDL_strcasecmp(cat::E[l].visible.c_str(), cat::E[r].visible.c_str()) < 0;
            });
        c.sel = std::clamp(c.sel, 0, std::max(0, (int)c.ents.size() - 1));
    };
    volcar(cat::C[cat::RECIENTES], recientes, false);
    volcar(cat::C[cat::FAVORITOS], favoritos, true);
}

// Constancia en la tarjeta de lo que la interfaz encontro, para poder revisar despues por que faltaba
// algo. Solo se escribe cuando el resumen cambia respecto a la ultima linea, y se guardan 40 lineas.
static void anotarResumen(const std::string& motivo, const std::string& resumen, int ms) {
    std::string ruta = carpeta() + "/biblioteca.log";
    auto lineas = leerLineas(ruta);
    if (!lineas.empty()) {
        size_t p = lineas.back().find(" total=");
        if (p != std::string::npos && lineas.back().substr(p + 1) == resumen) return;
    }
    char fecha[32];
    time_t t = time(nullptr);
    struct tm tmv;
    localtime_r(&t, &tmv);
    strftime(fecha, sizeof fecha, "%Y-%m-%d %H:%M:%S", &tmv);
    lineas.push_back(std::string(fecha) + " v" INTERFAZ_VERSION " " + motivo + " " + std::to_string(ms) + "ms " + resumen);
    if (lineas.size() > 40) lineas.erase(lineas.begin(), lineas.end() - 40);
    std::string datos;
    for (auto& l : lineas) datos += l + "\n";
    crearCarpetas(carpeta());
    escribir(ruta, datos);      // si la tarjeta esta llena o protegida, simplemente no queda constancia
}

void anotarBiblioteca(const std::string& motivo) {
    std::string resumen = cat::resumen();
    int ms = cat::ultimaCargaMs;
    fondo::pedir(fondo::TARJETA, "anotar la biblioteca", [=] { anotarResumen(motivo, resumen, ms); });
}

// La posicion del cursor vive en memoria (tmpfs): sobrevive a abrir un juego, no a apagar.
// Tres lineas fijas, las de siempre, y despues "nombre=valor" para lo demas.
void guardarPosicion(const Posicion& p) {
    std::string t = p.cat + "\n" + (p.clave.empty() ? "-" : p.clave) + "\n" + (p.rejilla ? "1" : "0") + "\n";
    if (p.recientes) t += "recientes=1\n";
    if (!p.vieneDe.empty()) t += "viene=" + p.vieneDe + "\n";
    if (p.buscando) t += "busca=" + p.busca + "\nhallado=" + p.hallado + "\n";
    std::ofstream(temporal("interfaz_posicion")) << t;
}

bool leerPosicion(Posicion& p) {
    auto l = leerLineas(temporal("interfaz_posicion"));
    if (l.size() < 3) return false;
    p.cat = l[0]; p.clave = l[1]; p.rejilla = l[2] == "1";
    for (size_t i = 3; i < l.size(); ++i) {
        size_t eq = l[i].find('=');
        if (eq == std::string::npos) continue;
        std::string k = l[i].substr(0, eq), v = l[i].substr(eq + 1);
        if (k == "recientes") p.recientes = v == "1";
        else if (k == "viene") p.vieneDe = v;
        else if (k == "busca") { p.buscando = true; p.busca = v; }
        else if (k == "hallado") p.hallado = v;
    }
    return true;
}

const std::string& leerArranque() { return arranque; }

void ponerArranque(const Entrada* e) {
    arranque = e ? e->clave() : "";
    guardar(sis::raiz("/home/player/autolaunch"), e ? "# " + arranque + "\n" + cat::ordenDe(*e) + "\n" : "");
}

}  // namespace estado
