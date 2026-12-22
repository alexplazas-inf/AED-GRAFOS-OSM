// Grafo dirigido y ponderado de la red viaria (listas de adyacencia).
#pragma once

#include <cmath>
#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;

using IdOSM = long long;  // los ids de OpenStreetMap no caben en int

struct Nodo {
    IdOSM id;
    double lat;
    double lon;
};

struct Arco {
    int destino;          // indice 0..n-1, NO el id de OSM
    double tiempo;        // segundos
    double distancia;     // metros
    string calle;         // puede estar vacio
};

// Distancia en metros sobre la esfera terrestre.
inline double haversine(double lat1, double lon1, double lat2, double lon2) {
    constexpr double R = 6371000.0, PI = 3.14159265358979323846;
    const double a1 = lat1 * PI / 180, a2 = lat2 * PI / 180;
    const double da = (lat2 - lat1) * PI / 180, dl = (lon2 - lon1) * PI / 180;
    const double h = sin(da / 2) * sin(da / 2) +
                     cos(a1) * cos(a2) * sin(dl / 2) * sin(dl / 2);
    return 2 * R * asin(sqrt(h));
}

class Grafo {
public:
    explicit Grafo(const string& fichero) { cargar(fichero); }

    int num_nodos() const { return static_cast<int>(nodos_.size()); }
    int num_arcos() const { return num_arcos_; }
    const Nodo& nodo(int v) const { return nodos_[v]; }
    const vector<Arco>& adyacentes(int v) const { return ady_[v]; }

    // Cruce mas cercano a unas coordenadas (recorrido lineal)
    int mas_cercano(double lat, double lon) const {
        if (nodos_.empty()) {
            throw runtime_error("El grafo esta vacio");
        }
        int mejor = 0;
        double mejor_dist = haversine(lat, lon, nodos_[0].lat, nodos_[0].lon);
        int n = num_nodos();
        for (int i = 1; i < n; ++i) {
            double d = haversine(lat, lon, nodos_[i].lat, nodos_[i].lon);
            if (d < mejor_dist) {
                mejor_dist = d;
                mejor = i;
            }
        }
        return mejor;
    }

    // Grafo con los arcos invertidos (para Kosaraju y accesibilidad)
    Grafo traspuesto() const {
        Grafo t;
        t.nodos_ = nodos_;
        t.indice_ = indice_;
        t.ady_.resize(nodos_.size());
        int n = num_nodos();
        for (int u = 0; u < n; ++u) {
            for (const Arco& a : ady_[u]) {
                Arco inv;
                inv.destino = u;
                inv.tiempo = a.tiempo;
                inv.distancia = a.distancia;
                inv.calle = a.calle;
                t.ady_[a.destino].push_back(inv);
            }
        }
        t.num_arcos_ = num_arcos_;
        return t;
    }

    // Velocidad máxima de la red en m/s para la heurística de A*
    double velocidad_maxima() const {
        double vmax = 0.0;
        int n = num_nodos();
        for (int u = 0; u < n; ++u) {
            for (const Arco& a : ady_[u]) {
                if (a.tiempo > 0.0) {
                    double v = a.distancia / a.tiempo;
                    if (v > vmax) {
                        vmax = v;
                    }
                }
            }
        }
        if (vmax > 0.0) {
            return vmax;
        } else {
            return 1.0;
        }
    }

private:
    Grafo() = default;

    void cargar(const string& fichero) {
        ifstream in(fichero);
        if (!in) {
            throw runtime_error("No se puede abrir " + fichero);
        }

        int n = 0;
        if (!(in >> n) || n < 0) {
            throw runtime_error("Error leyendo el numero de nodos");
        }

        nodos_.clear();
        nodos_.reserve(n);
        ady_.assign(n, vector<Arco>());
        indice_.clear();

        for (int i = 0; i < n; ++i) {
            IdOSM id = 0;
            double lat = 0.0, lon = 0.0;
            if (!(in >> id >> lat >> lon)) {
                throw runtime_error("Error leyendo nodo " + to_string(i));
            }
            Nodo nd;
            nd.id = id;
            nd.lat = lat;
            nd.lon = lon;
            nodos_.push_back(nd);
            indice_[id] = i;
        }

        int m = 0;
        if (!(in >> m) || m < 0) {
            throw runtime_error("Error leyendo el numero de arcos");
        }

        num_arcos_ = 0;
        for (int i = 0; i < m; ++i) {
            IdOSM orig = 0, dest = 0;
            double tiempo = 0.0, distancia = 0.0;
            if (!(in >> orig >> dest >> tiempo >> distancia)) {
                throw runtime_error("Error leyendo arco " + to_string(i));
            }

            // El nombre de la calle va tras el tabulador y puede tener espacios
            string calle;
            getline(in, calle);
            if (!calle.empty() && calle.back() == '\r') {
                calle.pop_back();
            }
            size_t tab = calle.find('\t');
            if (tab != string::npos) {
                calle = calle.substr(tab + 1);
            } else {
                calle = "";
            }

            auto it_o = indice_.find(orig);
            auto it_d = indice_.find(dest);
            if (it_o == indice_.end() || it_d == indice_.end()) {
                continue;
            }

            int u = it_o->second;
            int v = it_d->second;
            // Descartamos bucles y pesos negativos; los arcos paralelos se mantienen
            if (u == v || tiempo < 0.0 || distancia < 0.0) {
                continue;
            }

            Arco a;
            a.destino = v;
            a.tiempo = tiempo;
            a.distancia = distancia;
            a.calle = calle;
            ady_[u].push_back(a);
            num_arcos_++;
        }
    }

    vector<Nodo> nodos_;
    vector<vector<Arco>> ady_;
    unordered_map<IdOSM, int> indice_;
    int num_arcos_ = 0;
};
