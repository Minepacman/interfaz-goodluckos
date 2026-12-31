// Dibujo: figuras con bordes suaves, iconos generados, texto y caratulas.
// Todo lo que se ve esta dibujado aqui por codigo; no hay imagenes de terceros.
#include "base.h"
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <mutex>
#include <sys/mman.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <unordered_map>

namespace graf {

SDL_Renderer* R = nullptr;
Uint32 ahora = 0;
int llamadas = 0;
static Uint32 cuadro = 1;

static void tinte(SDL_Texture* t, Color c) {
    SDL_SetTextureColorMod(t, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(t, c.a);
}

// Textura blanca cuya forma va en el canal alfa.
static SDL_Texture* texAlfa(int w, int h, const std::vector<float>& alfa) {
    std::vector<Uint8> px((size_t)w * h * 4);
    for (int i = 0; i < w * h; ++i) {
        px[i * 4] = px[i * 4 + 1] = px[i * 4 + 2] = 255;
        px[i * 4 + 3] = (Uint8)(255 * std::clamp(alfa[i], 0.f, 1.f) + .5f);
    }
    SDL_Texture* t = SDL_CreateTexture(R, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
    if (!t) return nullptr;
    SDL_UpdateTexture(t, nullptr, px.data(), w * 4);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
    return t;
}

// ------------------------------------------------------ figuras basicas ---
void rect(float x, float y, float w, float h, Color c) {
    if (!c.a || w <= 0 || h <= 0) return;
    SDL_SetRenderDrawColor(R, c.r, c.g, c.b, c.a);
    SDL_FRect f{x, y, w, h};
    ++llamadas; SDL_RenderFillRectF(R, &f);
}

void degradado4(float x, float y, float w, float h, Color ai, Color ad, Color bi, Color bd) {
    auto v = [](float px, float py, Color c) {
        SDL_Vertex s; s.position = {px, py}; s.color = {c.r, c.g, c.b, c.a}; s.tex_coord = {0, 0}; return s;
    };
    SDL_Vertex vs[4] = { v(x, y, ai), v(x + w, y, ad), v(x, y + h, bi), v(x + w, y + h, bd) };
    static const int idx[6] = {0, 1, 2, 2, 1, 3};
    ++llamadas; SDL_RenderGeometry(R, nullptr, vs, 4, idx, 6);
}

void degradadoV(float x, float y, float w, float h, Color arriba, Color abajo) {
    degradado4(x, y, w, h, arriba, arriba, abajo, abajo);
}

// Distancia con signo a una caja de esquinas redondeadas centrada en el origen.
float sdCaja(float px, float py, float hx, float hy, float r) {
    float qx = std::fabs(px) - hx + r, qy = std::fabs(py) - hy + r;
    return std::min(std::max(qx, qy), 0.f) + std::hypot(std::max(qx, 0.f), std::max(qy, 0.f)) - r;
}

// Cajas redondeadas en nueve trozos: las esquinas se generan una vez por radio y se estiran los lados.
struct Nueve { SDL_Texture* t = nullptr; int c = 0, pad = 0; };
static std::unordered_map<Uint32, Nueve> nueves;

static Nueve& nueve(int tipo, int r, int p) {
    Uint32 clave = (Uint32)tipo << 24 | (Uint32)r << 8 | (Uint32)p;
    auto it = nueves.find(clave);
    if (it != nueves.end()) return it->second;
    Nueve n;
    n.pad = tipo == 2 ? p + 1 : 1;
    n.c = r + n.pad;
    int lado = 2 * n.c + 4;
    float mitad = lado / 2.f, h = mitad - n.pad;
    std::vector<float> a((size_t)lado * lado);
    for (int y = 0; y < lado / 2; ++y)            // es simetrica: basta con calcular un cuarto
        for (int x = 0; x < lado / 2; ++x) {
            float d = sdCaja(x + .5f - mitad, y + .5f - mitad, h, h, (float)r);
            float v;
            if (tipo == 0) v = .5f - d;                                   // relleno
            else if (tipo == 1) v = .5f - (std::fabs(d + p / 2.f) - p / 2.f);  // borde interior
            else { v = std::clamp(1.f - std::fabs(d) / p, 0.f, 1.f); v *= v; } // resplandor
            for (int j : {y, lado - 1 - y}) for (int i : {x, lado - 1 - x}) a[(size_t)j * lado + i] = v;
        }
    n.t = texAlfa(lado, lado, a);
    return nueves[clave] = n;
}

static void dib9(const Nueve& n, float x, float y, float w, float h, Color col, bool centro) {
    if (!n.t || !col.a) return;
    tinte(n.t, col);
    float X = x - n.pad, Y = y - n.pad, W = w + 2 * n.pad, H = h + 2 * n.pad;
    float cw = std::min((float)n.c, W / 2), ch = std::min((float)n.c, H / 2);
    int sx[3] = {0, n.c + 1, n.c + 4}, sw[3] = {n.c, 2, n.c};
    float dx[3] = {X, X + cw, X + W - cw}, dw[3] = {cw, W - 2 * cw, cw};
    float dy[3] = {Y, Y + ch, Y + H - ch}, dh[3] = {ch, H - 2 * ch, ch};
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i) {
            if (dw[i] <= 0 || dh[j] <= 0 || (!centro && i == 1 && j == 1)) continue;
            SDL_Rect s{sx[i], sx[j], sw[i], sw[j]};
            SDL_FRect d{dx[i], dy[j], dw[i], dh[j]};
            ++llamadas; SDL_RenderCopyF(R, n.t, &s, &d);
        }
}

static int radio(float r, float w, float h) {
    return std::max(0, (int)std::lround(std::min(r, std::min(w, h) / 2)));
}

void rrect(float x, float y, float w, float h, float r, Color c) {
    if (w <= 0 || h <= 0) return;
    int ri = radio(r, w, h);
    if (ri == 0) { rect(x, y, w, h, c); return; }
    dib9(nueve(0, ri, 0), x, y, w, h, c, true);
}

void rborde(float x, float y, float w, float h, float r, int grosor, Color c) {
    if (w <= 0 || h <= 0) return;
    dib9(nueve(1, radio(r, w, h), grosor), x, y, w, h, c, false);
}

void halo(float x, float y, float w, float h, float r, int ext, Color c) {
    if (w <= 0 || h <= 0) return;
    dib9(nueve(2, radio(r, w, h), ext), x, y, w, h, c, false);
}

void circulo(float cx, float cy, float r, Color c) { rrect(cx - r, cy - r, 2 * r, 2 * r, r, c); }
void anillo(float cx, float cy, float r, int grosor, Color c) { rborde(cx - r, cy - r, 2 * r, 2 * r, r, grosor, c); }

// -------------------------------------------------------------- iconos ---
// Cada icono es una funcion de distancia en el cuadrado [-1,1] (y hacia abajo).
static float cir(float x, float y, float cx, float cy, float r) { return std::hypot(x - cx, y - cy) - r; }
static float caja(float x, float y, float cx, float cy, float hx, float hy, float r = 0) { return sdCaja(x - cx, y - cy, hx, hy, r); }
static float seg(float x, float y, float ax, float ay, float bx, float by, float r) {
    float pax = x - ax, pay = y - ay, bax = bx - ax, bay = by - ay;
    float h = std::clamp((pax * bax + pay * bay) / (bax * bax + bay * bay), 0.f, 1.f);
    return std::hypot(pax - bax * h, pay - bay * h) - r;
}
static float poli(float x, float y, const float* p, int n) {
    float d = (x - p[0]) * (x - p[0]) + (y - p[1]) * (y - p[1]);
    float s = 1;
    for (int i = 0, j = n - 1; i < n; j = i, ++i) {
        float ex = p[j * 2] - p[i * 2], ey = p[j * 2 + 1] - p[i * 2 + 1];
        float wx = x - p[i * 2], wy = y - p[i * 2 + 1];
        float t = std::clamp((wx * ex + wy * ey) / (ex * ex + ey * ey), 0.f, 1.f);
        float bx = wx - ex * t, by = wy - ey * t;
        d = std::min(d, bx * bx + by * by);
        bool c1 = y >= p[i * 2 + 1], c2 = y < p[j * 2 + 1], c3 = ex * wy > ey * wx;
        if ((c1 && c2 && c3) || (!c1 && !c2 && !c3)) s = -s;
    }
    return s * std::sqrt(d);
}
float sdSeg(float x, float y, float ax, float ay, float bx, float by, float r) { return seg(x, y, ax, ay, bx, by, r); }
float sdPoli(float x, float y, const float* p, int n) { return poli(x, y, p, n); }
static inline float uni(float a, float b) { return std::min(a, b); }
static inline float menos(float a, float b) { return std::max(a, -b); }

// Coseno y seno de k * 45 grados, para los dibujos con ocho puntas.
static const float kOcho[8][2] = {{1, 0}, {.70710678f, .70710678f}, {0, 1}, {-.70710678f, .70710678f}, {-1, 0}, {-.70710678f, -.70710678f}, {0, -1}, {.70710678f, -.70710678f}};

static float sdIcono(int id, float x, float y) {
    static constexpr float PI = 3.14159265f;
    switch (id) {
    case I_RELOJ:
        return uni(std::fabs(cir(x, y, 0, 0, .74f)) - .09f, uni(seg(x, y, 0, 0, 0, -.42f, .08f), seg(x, y, 0, 0, .3f, .17f, .08f)));
    case I_ESTRELLA: {
        static const struct Puntas { float p[20]; Puntas() {
            for (int k = 0; k < 10; ++k) {
                float an = -PI / 2 + k * PI / 5, r = k % 2 ? .37f : .84f;
                p[k * 2] = std::cos(an) * r; p[k * 2 + 1] = std::sin(an) * r + .04f;
            }
        } } e;
        return poli(x, y, e.p, 10) - .07f;
    }
    case I_MANDO: {
        float cuerpo = uni(caja(x, y, 0, -.08f, .92f, .4f, .38f), uni(cir(x, y, -.6f, .22f, .34f), cir(x, y, .6f, .22f, .34f)));
        float cruz = uni(caja(x, y, -.5f, -.08f, .2f, .065f, .02f), caja(x, y, -.5f, -.08f, .065f, .2f, .02f));
        float bot = uni(cir(x, y, .38f, .02f, .095f), cir(x, y, .62f, -.18f, .095f));
        return menos(cuerpo, uni(cruz, bot));
    }
    case I_PORTATIL: {
        float cruz = uni(caja(x, y, -.68f, 0, .15f, .05f), caja(x, y, -.68f, 0, .05f, .15f));
        float bot = uni(cir(x, y, .6f, .1f, .075f), cir(x, y, .78f, -.1f, .075f));
        return menos(caja(x, y, 0, 0, .95f, .56f, .2f), uni(caja(x, y, 0, 0, .4f, .34f, .05f), uni(cruz, bot)));
    }
    case I_CARTUCHO: {
        float cuerpo = uni(caja(x, y, 0, -.14f, .84f, .6f, .1f), caja(x, y, 0, .6f, .58f, .22f, .05f));
        float ran = uni(caja(x, y, -.24f, .66f, .055f, .1f, .02f), uni(caja(x, y, 0, .66f, .055f, .1f, .02f), caja(x, y, .24f, .66f, .055f, .1f, .02f)));
        return menos(cuerpo, uni(caja(x, y, 0, -.2f, .56f, .3f, .06f), ran));
    }
    case I_DISCO:
        return menos(cir(x, y, 0, 0, .86f), uni(cir(x, y, 0, 0, .17f), std::fabs(cir(x, y, 0, 0, .42f)) - .035f));
    case I_ARCADE:
        return uni(cir(x, y, 0, -.5f, .3f), uni(seg(x, y, 0, -.3f, 0, .4f, .085f), caja(x, y, 0, .62f, .72f, .2f, .14f)));
    case I_REJILLA: {
        float d = 9;
        for (int k = 0; k < 4; ++k) d = uni(d, caja(x, y, k % 2 ? .44f : -.44f, k / 2 ? .44f : -.44f, .32f, .32f, .1f));
        return d;
    }
    case I_ENGRANAJE: {
        float d = cir(x, y, 0, 0, .6f);
        for (int k = 0; k < 8; ++k) {
            float c = kOcho[k][0], s = kOcho[k][1];
            d = uni(d, caja(x * c + y * s, -x * s + y * c, 0, -.7f, .15f, .18f, .04f));
        }
        return menos(d, cir(x, y, 0, 0, .26f));
    }
    case I_ENCENDIDO: {
        float aro = menos(std::fabs(cir(x, y, 0, .06f, .64f)) - .095f, caja(x, y, 0, -.62f, .3f, .5f));
        return uni(aro, seg(x, y, 0, -.8f, 0, -.08f, .095f));
    }
    case I_REINICIAR: {
        float aro = menos(std::fabs(cir(x, y, 0, .05f, .6f)) - .09f, caja(x, y, .5f, -.45f, .5f, .5f));
        static const float p[6] = {-.02f, -.93f, -.02f, -.17f, .42f, -.55f};
        return uni(aro, poli(x, y, p, 3) - .02f);
    }
    case I_INTERFAZ: {
        float frente = caja(x, y, .18f, .2f, .6f, .45f, .1f);
        float atras = std::max(std::fabs(caja(x, y, -.18f, -.2f, .56f, .41f, .1f)) - .07f, -(frente - .1f));
        return uni(frente, atras);
    }
    case I_SOL: {
        float d = cir(x, y, 0, 0, .36f);
        for (int k = 0; k < 8; ++k) {
            float c = kOcho[k][0], s = kOcho[k][1];
            d = uni(d, seg(x * c + y * s, -x * s + y * c, 0, -.58f, 0, -.84f, .07f));
        }
        return d;
    }
    case I_ALTAVOZ: {
        static const float p[8] = {-.5f, -.24f, -.08f, -.62f, -.08f, .62f, -.5f, .24f};
        float cuerpo = uni(caja(x, y, -.62f, 0, .16f, .22f, .04f), poli(x, y, p, 4) - .03f);
        float ondas = uni(std::fabs(cir(x, y, -.1f, 0, .42f)) - .07f, std::fabs(cir(x, y, -.1f, 0, .78f)) - .07f);
        return uni(cuerpo, std::max(ondas, std::fabs(y) * .9f - (x - .02f)));
    }
    case I_INFO:
        return uni(std::fabs(cir(x, y, 0, 0, .76f)) - .09f, uni(cir(x, y, 0, -.36f, .11f), seg(x, y, 0, -.08f, 0, .4f, .1f)));
    case I_FLECHA_IZQ: return uni(seg(x, y, .25f, -.5f, -.25f, 0, .11f), seg(x, y, -.25f, 0, .25f, .5f, .11f));
    case I_FLECHA_DER: return uni(seg(x, y, -.25f, -.5f, .25f, 0, .11f), seg(x, y, .25f, 0, -.25f, .5f, .11f));
    case I_TERMINAL: {
        float pr = uni(seg(x, y, -.48f, -.2f, -.2f, .02f, .07f), seg(x, y, -.2f, .02f, -.48f, .24f, .07f));
        return uni(std::fabs(caja(x, y, 0, 0, .86f, .68f, .14f)) - .075f, uni(pr, seg(x, y, .02f, .26f, .42f, .26f, .07f)));
    }
    case I_MONITOR:
        return uni(std::fabs(caja(x, y, 0, -.16f, .84f, .56f, .1f)) - .08f, uni(seg(x, y, 0, .48f, 0, .7f, .09f), seg(x, y, -.38f, .78f, .38f, .78f, .09f)));
    case I_TODOS: {
        float d = 9;
        for (int k = 0; k < 9; ++k) d = uni(d, caja(x, y, (k % 3 - 1) * .58f, (k / 3 - 1) * .58f, .2f, .2f, .07f));
        return d;
    }
    case I_MARCA: return uni(seg(x, y, -.5f, .02f, -.15f, .38f, .11f), seg(x, y, -.15f, .38f, .55f, -.38f, .11f));
    case I_RAYO: {
        static const float p[12] = {.12f, -.9f, -.5f, .12f, -.06f, .12f, -.14f, .9f, .5f, -.14f, .06f, -.14f};
        return poli(x, y, p, 6);
    }
    case I_LUPA: return uni(std::fabs(cir(x, y, -.18f, -.18f, .5f)) - .1f, seg(x, y, .24f, .24f, .72f, .72f, .13f));
    case I_BORRAR: {
        static const float p[10] = {-.95f, 0, -.42f, -.58f, .9f, -.58f, .9f, .58f, -.42f, .58f};
        return menos(poli(x, y, p, 5) - .04f, uni(seg(x, y, .0f, -.24f, .48f, .24f, .08f), seg(x, y, .0f, .24f, .48f, -.24f, .08f)));
    }
    }
    return cir(x, y, 0, 0, .7f);
}

static std::unordered_map<Uint32, SDL_Texture*> iconos;

void icono(Icono id, float cx, float cy, float tam, Color c) {
    if (!c.a || tam < 2) return;
    int lado = std::clamp(((int)std::ceil(tam) + 7) / 8 * 8, 8, 72);   // pocos tamanos: se reduce o estira al dibujar
    Uint32 clave = (Uint32)id << 16 | (Uint32)lado;
    auto it = iconos.find(clave);
    if (it == iconos.end()) {
        std::vector<float> a((size_t)lado * lado);
        float esc = lado / 2.f;
        static const float off[4][2] = {{.25f, .25f}, {.75f, .25f}, {.25f, .75f}, {.75f, .75f}};
        for (int y = 0; y < lado; ++y)
            for (int x = 0; x < lado; ++x) {
                // Lejos del borde el pixel es todo dentro o todo fuera; solo en el borde se toman cuatro muestras.
                float v = 0, dc = sdIcono(id, (x + .5f) / esc - 1, (y + .5f) / esc - 1) * esc;
                if (std::fabs(dc) > 1.5f) { a[(size_t)y * lado + x] = dc < 0 ? 1.f : 0.f; continue; }
                for (auto& o : off) {
                    float d = sdIcono(id, (x + o[0]) / esc - 1, (y + o[1]) / esc - 1) * esc;
                    v += std::clamp(.5f - d, 0.f, 1.f);
                }
                a[(size_t)y * lado + x] = v / 4;
            }
        it = iconos.emplace(clave, texAlfa(lado, lado, a)).first;
    }
    if (!it->second) return;
    tinte(it->second, c);
    SDL_FRect d{cx - tam / 2, cy - tam / 2, tam, tam};
    ++llamadas; SDL_RenderCopyF(R, it->second, nullptr, &d);
}

// --------------------------------------------------------------- texto ---
// Las fuentes se leen de memoria (mmap): SDL_ttf va a buscar cada letra nueva al fichero mientras se dibuja.
struct Fuente { std::string ruta; const void* p = nullptr; size_t n = 0; };
static Fuente fuentePropia, fuenteRespaldo;

static bool mapear(Fuente& f, const std::string& ruta) {
    int fd = open(ruta.c_str(), O_RDONLY);
    if (fd < 0) return false;
    struct stat st;
    void* p = fstat(fd, &st) == 0 && st.st_size > 0 ? mmap(nullptr, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
    close(fd);
    if (p == MAP_FAILED) return false;
    TTF_Font* prueba = TTF_OpenFontRW(SDL_RWFromConstMem(p, (int)st.st_size), 1, 16);
    if (!prueba) { munmap(p, (size_t)st.st_size); return false; }
    TTF_CloseFont(prueba);
    f.ruta = ruta; f.p = p; f.n = (size_t)st.st_size;
    return true;
}
static std::unordered_map<int, TTF_Font*> fuentes;

static TTF_Font* abrirFuente(int px, bool negrita, bool respaldo) {
    int clave = px * 4 + (negrita ? 1 : 0) + (respaldo ? 2 : 0);
    auto it = fuentes.find(clave);
    if (it != fuentes.end()) return it->second;
    TTF_Font* f = nullptr;
    // La de respaldo es una fuente variable y su grosor de partida es el mas fino, que a este tamano casi
    // no se lee: se pide la variante Medium (5) o Bold (7), que van en los 16 bits altos del indice.
    bool variante = false;
    const Fuente& de = respaldo ? fuenteRespaldo : fuentePropia;
    auto abre = [&](long cual) { return TTF_OpenFontIndexRW(SDL_RWFromConstMem(de.p, (int)de.n), 1, px, cual); };
    if (respaldo && (f = abre((long)(negrita ? 7 : 5) << 16))) variante = true;
    if (!f) f = abre(0);
    if (f) {
        TTF_SetFontHinting(f, TTF_HINTING_LIGHT);
        if (negrita && !variante) TTF_SetFontStyle(f, TTF_STYLE_BOLD);
    }
    return fuentes[clave] = f;
}

static TTF_Font* fuente(int px, bool negrita) { return abrirFuente(px, negrita, false); }

// Fuente para un texto concreto: la principal, o la de respaldo (con japones, chino, etc.)
// si al texto le falta algun caracter en la principal.
static TTF_Font* fuentePara(const std::string& s, int px, bool negrita) {
    TTF_Font* f = fuente(px, negrita);
    if (!f || !fuenteRespaldo.p) return f;
    bool ascii = true;
    for (unsigned char c : s) if (c >= 0x80) { ascii = false; break; }
    if (ascii) return f;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
        Uint32 cp = n == 1 ? c : c & (0xFF >> (n + 1));
        for (int k = 1; k < n && i + k < s.size(); ++k) cp = cp << 6 | ((unsigned char)s[i + k] & 0x3F);
        i += n;
        if (cp >= 0x80 && !TTF_GlyphIsProvided32(f, cp)) {
            TTF_Font* r = abrirFuente(px, negrita, true);
            return r ? r : f;
        }
    }
    return f;
}

struct Texto { SDL_Texture* t = nullptr; int w = 0, h = 0; Uint32 uso = 0; };
static std::unordered_map<std::string, Texto> textos;
static std::unordered_map<std::string, std::string> recortes;

int anchoTexto(const std::string& s, int px, bool negrita) {
    TTF_Font* f = fuentePara(s, px, negrita);
    int w = 0, h = 0;
    if (f && !s.empty()) TTF_SizeUTF8(f, s.c_str(), &w, &h);
    return w;
}

int altoTexto(int px) {
    TTF_Font* f = fuente(px, false);
    return f ? TTF_FontHeight(f) : px;
}

// Corta en un limite de caracter UTF-8 y anade puntos suspensivos hasta caber en maxW.
static const std::string& recortar(const std::string& s, int px, int maxW, bool negrita) {
    if (anchoTexto(s, px, negrita) <= maxW) return s;
    std::string clave = std::to_string(px) + (negrita ? 'b' : 'n') + std::to_string(maxW) + '|' + s;
    auto it = recortes.find(clave);
    if (it != recortes.end()) return it->second;
    std::vector<size_t> cortes;
    for (size_t i = 0; i < s.size(); ++i)
        if (((unsigned char)s[i] & 0xC0) != 0x80) cortes.push_back(i);
    size_t lo = 0, hi = cortes.size();
    while (lo + 1 < hi) {
        size_t m = (lo + hi) / 2;
        std::string t = s.substr(0, cortes[m]);
        while (!t.empty() && t.back() == ' ') t.pop_back();
        if (anchoTexto(t + "\xE2\x80\xA6", px, negrita) <= maxW) lo = m; else hi = m;
    }
    std::string t = s.substr(0, cortes.empty() ? 0 : cortes[lo]);
    while (!t.empty() && t.back() == ' ') t.pop_back();
    if (SDL_getenv("INTERFAZ_MEDIR")) fprintf(stderr, "RECORTE %d %s\n", maxW, s.c_str());
    if (recortes.size() > 2000) recortes.clear();
    return recortes[clave] = t + "\xE2\x80\xA6";
}

int texto(const std::string& s0, float x, float y, int px, Color c, Alin a, int maxW, bool negrita) {
    if (s0.empty() || !c.a) return 0;
    const std::string& s = maxW > 0 ? recortar(s0, px, maxW, negrita) : s0;
    std::string clave = std::to_string(px) + (negrita ? 'b' : 'n') + '|' + s;
    auto it = textos.find(clave);
    if (it == textos.end()) {
        Texto t;
        TTF_Font* f = fuentePara(s, px, negrita);
        SDL_Surface* sup = f ? TTF_RenderUTF8_Blended(f, s.c_str(), SDL_Color{255, 255, 255, 255}) : nullptr;
        if (sup) {
            t.t = SDL_CreateTextureFromSurface(R, sup);
            t.w = sup->w; t.h = sup->h;
            SDL_FreeSurface(sup);
            if (t.t) { SDL_SetTextureBlendMode(t.t, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(t.t, SDL_ScaleModeLinear); }
        }
        it = textos.emplace(clave, t).first;
    }
    Texto& t = it->second;
    t.uso = cuadro;
    if (!t.t) return 0;
    float dx = a == CENTRO ? x - t.w / 2.f : a == DER ? x - t.w : x;
    tinte(t.t, c);
    // La letra de respaldo tiene otra altura de linea: se centra en el hueco de la principal.
    float dy = y + (altoTexto(px) - t.h) / 2.f;
    SDL_FRect d{std::round(dx), std::round(dy), (float)t.w, (float)t.h};
    ++llamadas; SDL_RenderCopyF(R, t.t, nullptr, &d);
    return t.w;
}

// Trozos en los que se puede cortar una linea. El chino y el japones no separan palabras con espacios:
// se puede cortar tras cada caracter, salvo antes de un cierre o de un kana pequeno y tras un parentesis.
struct Trozo { std::string s; bool espacio; };

static std::vector<Trozo> trocear(const std::string& s) {
    static const std::string kNoEmpieza = "、。，．・：；？！）」』】ーぁぃぅぇぉっゃゅょァィゥェォッャュョ…";
    std::vector<Trozo> r;
    bool espacio = false, pega = false, previoCjk = false;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        if (c == ' ') { espacio = true; pega = previoCjk = false; ++i; continue; }
        size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        std::string u = s.substr(i, n);
        i += n;
        bool cjk = n == 3 && ((c >= 0xE3 && c <= 0xE9) || c == 0xEF);
        bool junta = !r.empty() && !espacio && (pega || (cjk ? kNoEmpieza.find(u) != std::string::npos : !previoCjk));
        if (junta) r.back().s += u; else r.push_back({u, espacio});
        espacio = false;
        pega = u == "（" || u == "「";
        previoCjk = cjk;
    }
    return r;
}

std::vector<std::string> envolver(const std::string& s, int px, int maxW, int maxLineas, bool negrita) {
    std::vector<std::string> lineas;
    std::string linea;
    for (auto& t : trocear(s)) {
        std::string prueba = linea.empty() ? t.s : linea + (t.espacio ? " " : "") + t.s;
        if (linea.empty() || anchoTexto(prueba, px, negrita) <= maxW) { linea = prueba; continue; }
        if ((int)lineas.size() == maxLineas - 1) { linea = prueba; continue; }   // la ultima se recorta al dibujar
        lineas.push_back(linea);
        linea = t.s;
    }
    if (!linea.empty()) lineas.push_back(linea);
    return lineas;
}

// ----------------------------------------------------------- caratulas ---
constexpr int ARTE_W = 256, ARTE_H = 192;     // tamano maximo en memoria de cada caratula
constexpr int PROPIA_W = 458, PROPIA_H = 204;  // las de la carpeta arte/ ya vienen a su tamano
constexpr size_t ARTE_MAX = 72;               // caratulas en la GPU a la vez
constexpr size_t COLA_MAX = 28;

struct Ranura { Arte a; int estado = 0; Uint32 uso = 0; };   // 0 pendiente, 1 lista, 2 fallo
struct Hecho { std::string ruta; SDL_Surface* s; bool alfa; };

static std::unordered_map<std::string, Ranura> artes;
static std::mutex mx;
static std::condition_variable cv;
static std::vector<std::string> cola;         // la ultima pedida se atiende primero
static std::deque<Hecho> hechos;
static std::vector<std::thread> hilos;
static bool fin = false;
static int enCurso = 0;

// Rechaza sin decodificar los PNG enormes, que agotarian la memoria.
static bool tamanoRazonable(const std::string& ruta) {
    FILE* f = std::fopen(ruta.c_str(), "rb");
    if (!f) return false;
    unsigned char b[24];
    size_t n = std::fread(b, 1, sizeof b, f);
    std::fclose(f);
    if (n == sizeof b && !std::memcmp(b, "\x89PNG\r\n\x1a\n", 8)) {
        Uint32 w = (Uint32)b[16] << 24 | b[17] << 16 | b[18] << 8 | b[19];
        Uint32 h = (Uint32)b[20] << 24 | b[21] << 16 | b[22] << 8 | b[23];
        if (w == 0 || h == 0 || w > 4096 || h > 4096 || (Uint64)w * h > 6000000) return false;
    }
    return n > 0;
}

// Reduce promediando areas (mas limpio que el escalado bilineal al encoger mucho).
static SDL_Surface* decodificar(const std::string& ruta, bool* alfa) {
    if (ruta.compare(0, 8, "consola:") == 0) {       // no es un fichero: una ilustracion hecha por codigo
        int id = 0, lado = 64; unsigned c = 0;
        if (sscanf(ruta.c_str(), "consola:%d:%x:%d", &id, &c, &lado) != 3) return nullptr;
        *alfa = true;
        return consolaPintar(id, rgb(c), lado);
    }
    if (!tamanoRazonable(ruta)) return nullptr;
    SDL_Surface* leida = IMG_Load(ruta.c_str());
    if (!leida) return nullptr;
    SDL_Surface* s = SDL_ConvertSurfaceFormat(leida, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(leida);
    if (!s || s->w <= 0 || s->h <= 0) { if (s) SDL_FreeSurface(s); return nullptr; }

    bool propia = ruta.find("/interfaz/arte/") != std::string::npos;
    float f = std::max(s->w / (float)(propia ? PROPIA_W : ARTE_W), s->h / (float)(propia ? PROPIA_H : ARTE_H));
    SDL_Surface* out = s;
    if (f > 1.f) {
        int dw = std::max(1, (int)std::lround(s->w / f)), dh = std::max(1, (int)std::lround(s->h / f));
        out = SDL_CreateRGBSurfaceWithFormat(0, dw, dh, 32, SDL_PIXELFORMAT_RGBA32);
        if (!out) { SDL_FreeSurface(s); return nullptr; }
        for (int y = 0; y < dh; ++y) {
            int y0 = (int)((Sint64)y * s->h / dh), y1 = std::max(y0 + 1, (int)((Sint64)(y + 1) * s->h / dh));
            Uint8* d = (Uint8*)out->pixels + (size_t)y * out->pitch;
            for (int x = 0; x < dw; ++x) {
                int x0 = (int)((Sint64)x * s->w / dw), x1 = std::max(x0 + 1, (int)((Sint64)(x + 1) * s->w / dw));
                Uint32 r = 0, g = 0, b = 0, a = 0;
                for (int yy = y0; yy < y1; ++yy) {
                    const Uint8* p = (const Uint8*)s->pixels + (size_t)yy * s->pitch + (size_t)x0 * 4;
                    for (int xx = x0; xx < x1; ++xx, p += 4) { r += p[0] * p[3]; g += p[1] * p[3]; b += p[2] * p[3]; a += p[3]; }
                }
                Uint32 n = (Uint32)((x1 - x0) * (y1 - y0));
                if (a) { d[x * 4] = (Uint8)(r / a); d[x * 4 + 1] = (Uint8)(g / a); d[x * 4 + 2] = (Uint8)(b / a); }
                else d[x * 4] = d[x * 4 + 1] = d[x * 4 + 2] = 0;
                d[x * 4 + 3] = (Uint8)(a / n);
            }
        }
        SDL_FreeSurface(s);
    }
    size_t transp = 0;
    for (int y = 0; y < out->h; ++y) {
        const Uint8* p = (const Uint8*)out->pixels + (size_t)y * out->pitch;
        for (int x = 0; x < out->w; ++x) if (p[x * 4 + 3] < 200) ++transp;
    }
    *alfa = transp * 50 > (size_t)out->w * out->h;
    return out;
}

static void trabajar() {
    for (;;) {
        std::string ruta;
        {
            std::unique_lock<std::mutex> l(mx);
            cv.wait(l, [] { return fin || !cola.empty(); });
            if (fin) return;
            ruta = cola.back();
            cola.pop_back();
            ++enCurso;
        }
        bool alfa = false;
        SDL_Surface* s = decodificar(ruta, &alfa);
        std::lock_guard<std::mutex> l(mx);
        hechos.push_back({ruta, s, alfa});
        --enCurso;
    }
}

const Arte* arte(const std::string& ruta) {
    if (ruta.empty()) return nullptr;
    auto it = artes.find(ruta);
    if (it != artes.end()) {
        it->second.uso = cuadro;
        return it->second.estado == 1 ? &it->second.a : nullptr;
    }
    Ranura r;
    r.uso = cuadro;
    artes.emplace(ruta, r);
    std::string descartada;
    {
        std::lock_guard<std::mutex> l(mx);
        cola.push_back(ruta);
        if (cola.size() > COLA_MAX) { descartada = cola.front(); cola.erase(cola.begin()); }
    }
    if (!descartada.empty()) artes.erase(descartada);   // se volvera a pedir si hace falta
    cv.notify_one();
    return nullptr;
}

bool arteFallo(const std::string& ruta) {
    if (ruta.empty()) return true;
    auto it = artes.find(ruta);
    return it != artes.end() && it->second.estado == 2;
}

int artePendiente() {
    std::lock_guard<std::mutex> l(mx);
    return (int)cola.size() + enCurso + (int)hechos.size();
}

bool bombearArte() {
    bool novedad = false;
    for (int k = 0; k < 2; ++k) {             // como mucho dos subidas por cuadro
        Hecho h;
        {
            std::lock_guard<std::mutex> l(mx);
            if (hechos.empty()) break;
            h = hechos.front();
            hechos.pop_front();
        }
        novedad = true;
        auto it = artes.find(h.ruta);
        if (it == artes.end()) { if (h.s) SDL_FreeSurface(h.s); continue; }
        Ranura& r = it->second;
        r.estado = 2;
        if (h.s) {
            r.a.tex = SDL_CreateTextureFromSurface(R, h.s);
            if (r.a.tex) {
                SDL_SetTextureBlendMode(r.a.tex, SDL_BLENDMODE_BLEND);
                SDL_SetTextureScaleMode(r.a.tex, SDL_ScaleModeLinear);
                r.a.w = h.s->w; r.a.h = h.s->h; r.a.alfa = h.alfa; r.a.listo = ahora;
                r.estado = 1;
            }
            SDL_FreeSurface(h.s);
        }
    }
    if (novedad) {
        size_t listas = 0;
        for (auto& p : artes) if (p.second.estado == 1) ++listas;
        while (listas > ARTE_MAX) {
            auto viejo = artes.end();
            for (auto it = artes.begin(); it != artes.end(); ++it)
                if (it->second.estado == 1 && it->second.uso + 1 < cuadro && (viejo == artes.end() || it->second.uso < viejo->second.uso)) viejo = it;
            if (viejo == artes.end()) break;
            SDL_DestroyTexture(viejo->second.a.tex);
            artes.erase(viejo);
            --listas;
        }
    }
    return novedad;
}

void dibArte(const Arte* a, float x, float y, float w, float h, bool cubrir, float alfa) {
    if (!a || !a->tex || alfa <= 0) return;
    SDL_Rect s{0, 0, a->w, a->h};
    SDL_FRect d{x, y, w, h};
    if (cubrir) {
        float e = std::max(w / a->w, h / a->h);
        s.w = std::clamp((int)std::lround(w / e), 1, a->w);
        s.h = std::clamp((int)std::lround(h / e), 1, a->h);
        s.x = (a->w - s.w) / 2; s.y = (a->h - s.h) / 2;
    } else {
        float e = std::min(w / a->w, h / a->h);
        d.w = a->w * e; d.h = a->h * e;
        d.x = x + (w - d.w) / 2; d.y = y + (h - d.h) / 2;
    }
    SDL_SetTextureColorMod(a->tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(a->tex, (Uint8)std::lround(255 * std::min(alfa, 1.f)));
    ++llamadas; SDL_RenderCopyF(R, a->tex, &s, &d);
}

// Ilustracion de una consola. Hay cuatro tamanos de textura y se usa el que mejor encaja; mientras ese
// se pinta, vale otro que ya este listo, para que no parpadee al crecer o encoger.
void consola(int id, Color tinte, float x, float y, float w, float h, float alfa, bool* cargando) {
    if (id < 0 || alfa <= 0) return;
    static const int kLados[4] = {64, 96, 128, 256};
    float cw = std::min(w, h * 4 / 3.f), ch = cw * .75f;
    int quiere = cw <= 66 ? 0 : cw <= 98 ? 1 : cw <= 132 ? 2 : 3;
    unsigned color = id == CON_OTRA ? (unsigned)tinte.r << 16 | (unsigned)tinte.g << 8 | tinte.b : 0;
    auto ruta = [&](int k) { char b[48]; snprintf(b, sizeof b, "consola:%d:%06X:%d", id, color, kLados[k]); return std::string(b); };
    const Arte* ar = arte(ruta(quiere));
    float fund = 1;
    if (ar) fund = std::min(1.f, (ahora - ar->listo) / 120.f);
    else {
        if (cargando) *cargando = true;
        for (int k = 3; k >= 0 && !ar; --k) {
            auto it = artes.find(ruta(k));
            if (it != artes.end() && it->second.estado == 1) { ar = &it->second.a; it->second.uso = cuadro; }
        }
        if (!ar) return;
    }
    if (fund < 1 && cargando) *cargando = true;
    SDL_FRect d{x + (w - cw) / 2, y + (h - ch) / 2, cw, ch};
    SDL_SetTextureColorMod(ar->tex, 255, 255, 255);
    SDL_SetTextureAlphaMod(ar->tex, (Uint8)std::lround(255 * std::min(alfa, 1.f) * fund));
    ++llamadas; SDL_RenderCopyF(R, ar->tex, nullptr, &d);
}

// ---------------------------------------------------------------- vida ---
bool iniciar(SDL_Renderer* r) {
    R = r;
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    if (TTF_Init() != 0) return false;
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    std::vector<std::string> candidatas;
    if (const char* e = SDL_getenv("INTERFAZ_FUENTE")) candidatas.push_back(e);
    for (const char* f : {"Inter_24pt-Medium.ttf", "NotoSans.ttf", "work-sans.ttf"})
        candidatas.push_back(sis::raiz(std::string("/usr/share/fonts/") + f));
    for (auto& c : candidatas) if (mapear(fuentePropia, c)) break;
    if (!fuentePropia.p) { SDL_Log("interfaz: no hay ninguna fuente en /usr/share/fonts"); return false; }
    for (const char* f : {"NotoSansSC.ttf", "NotoSans.ttf"}) {
        std::string c = sis::raiz(std::string("/usr/share/fonts/") + f);
        if (c != fuentePropia.ruta && mapear(fuenteRespaldo, c)) break;
    }
    madvise(const_cast<void*>(fuentePropia.p), fuentePropia.n, MADV_WILLNEED);
    // La de chino y japones pesa 17 MB: solo se adelanta su lectura si el menu esta en uno de esos idiomas.
    if (fuenteRespaldo.p && (estado::aj.idioma == 3 || estado::aj.idioma == 4)) madvise(const_cast<void*>(fuenteRespaldo.p), fuenteRespaldo.n, MADV_WILLNEED);
    for (int i = 0; i < 2; ++i) hilos.emplace_back(trabajar);
    return true;
}

void cerrar() {
    { std::lock_guard<std::mutex> l(mx); fin = true; }
    cv.notify_all();
    for (auto& h : hilos) h.join();
    hilos.clear();
    for (auto& h : hechos) if (h.s) SDL_FreeSurface(h.s);
    for (auto& p : artes) if (p.second.a.tex) SDL_DestroyTexture(p.second.a.tex);
    for (auto& p : textos) if (p.second.t) SDL_DestroyTexture(p.second.t);
    for (auto& p : iconos) if (p.second) SDL_DestroyTexture(p.second);
    for (auto& p : nueves) if (p.second.t) SDL_DestroyTexture(p.second.t);
    for (auto& p : fuentes) if (p.second) TTF_CloseFont(p.second);
    artes.clear(); textos.clear(); iconos.clear(); nueves.clear(); fuentes.clear(); hechos.clear();
    IMG_Quit();
    TTF_Quit();
}

void finCuadro() {
    ++cuadro;
    if (textos.size() > 500) {                 // fuera los textos que llevan tiempo sin verse
        for (auto it = textos.begin(); it != textos.end();) {
            if (it->second.uso + 90 < cuadro) { if (it->second.t) SDL_DestroyTexture(it->second.t); it = textos.erase(it); }
            else ++it;
        }
    }
}

}  // namespace graf
