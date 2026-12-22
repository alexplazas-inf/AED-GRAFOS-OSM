// Algoritmos de grafos del tema 4 sobre la red viaria.
//   Problema 1: ruta mas rápida -> dijkstra
//   Problema 2: ruta mas corta -> dijkstra
//   Problema 3: alcanzabilidad -> BFS/DFS

#pragma once //para que un archivo .hpp no se copie dos veces dentro del mismo programa

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <stack>
#include <utility>
#include <vector>

#include "grafo.hpp"

using namespace std;

enum class Peso { Tiempo, Distancia };

inline double peso(const Arco& a, Peso p) {
    if (p == Peso::Tiempo) {
        return a.tiempo;
    } else {
        return a.distancia;
    }
}

constexpr double INF = numeric_limits<double>::infinity();

struct Resultado {
    double coste = INF;            // segundos o metros según Peso (INF si no hay camino)
    vector<int> camino;            // índices de cruces de origen a destino (vacío si no hay)
    long nodos_explorados = 0;     // nº de nodos sacados/fijados
};

// Reconstruye el camino desde destino hasta origen usando anterior[] y lo da la vuelta
inline vector<int> reconstruir(const vector<int>& anterior, int origen, int destino) {
    vector<int> camino;
    int n = static_cast<int>(anterior.size());
    if (origen < 0 || origen >= n || destino < 0 || destino >= n) {
        return camino;
    }
    if (origen != destino && anterior[destino] == -1) {
        return camino;
    }

    int actual = destino;
    while (actual != -1) {
        camino.push_back(actual);
        if (actual == origen) break;
        actual = anterior[actual];
    }
    if (camino.empty() || camino.back() != origen) {
        return vector<int>();
    }
    reverse(camino.begin(), camino.end());
    return camino;
}

// 1)
inline Resultado dijkstra_lineal(const Grafo& g, int origen, int destino, Peso p) {
    Resultado r;
    int n = g.num_nodos();
    if (origen < 0 || origen >= n || destino < 0 || destino >= n) {
        return r;
    }

    vector<double> dist(n, INF);
    vector<int> anterior(n, -1);
    vector<bool> visitado(n, false);
    dist[origen] = 0.0;

    for (int i = 0; i < n; ++i) {
        int u = -1;
        double mejor = INF;
        for (int v = 0; v < n; ++v) {
            if (!visitado[v] && dist[v] < mejor) {
                mejor = dist[v];
                u = v;
            }
        }
        if (u == -1) break;

        visitado[u] = true;
        r.nodos_explorados++;
        if (u == destino) break;

        for (const Arco& a : g.adyacentes(u)) {
            double nueva_dist = dist[u] + peso(a, p);
            if (!visitado[a.destino] && nueva_dist < dist[a.destino]) {
                dist[a.destino] = nueva_dist;
                anterior[a.destino] = u;
            }
        }
    }

    if (dist[destino] < INF) {
        r.coste = dist[destino];
        r.camino = reconstruir(anterior, origen, destino);
    }
    return r;
}

// 2)
inline Resultado dijkstra_heap(const Grafo& g, int origen, int destino, Peso p) {
    Resultado r;
    int n = g.num_nodos();
    if (origen < 0 || origen >= n || destino < 0 || destino >= n) {
        return r;
    }

    using Par = pair<double, int>;  // (distancia, nodo)
    priority_queue<Par, vector<Par>, greater<Par>> pq;

    vector<double> dist(n, INF);
    vector<int> anterior(n, -1);

    dist[origen] = 0.0;
    pq.push(Par(0.0, origen));

    while (!pq.empty()) {
        double d = pq.top().first;
        int u = pq.top().second;
        pq.pop();

        // Ignorar entradas antiguas que ya fueron mejoradas
        if (d > dist[u]) continue;

        r.nodos_explorados++;
        if (u == destino) break;

        for (const Arco& a : g.adyacentes(u)) {
            double nueva_dist = d + peso(a, p);
            if (nueva_dist < dist[a.destino]) {
                dist[a.destino] = nueva_dist;
                anterior[a.destino] = u;
                pq.push(Par(nueva_dist, a.destino));
            }
        }
    }

    if (dist[destino] < INF) {
        r.coste = dist[destino];
        r.camino = reconstruir(anterior, origen, destino);
    }
    return r;
}

// Versión de A* que recibe vmax ya calculada (para no recalcularla en cada par del experimento)
inline Resultado astar_con_vmax(const Grafo& g, int origen, int destino, Peso p,
                                double w, double vmax) {
    Resultado r;
    int n = g.num_nodos();
    if (origen < 0 || origen >= n || destino < 0 || destino >= n) {
        return r;
    }
    if (vmax <= 0.0) vmax = 1.0;

    using Par = pair<double, int>;  // (g + w*h, nodo)
    priority_queue<Par, vector<Par>, greater<Par>> pq;

    vector<double> g_coste(n, INF);
    vector<int> anterior(n, -1);
    vector<bool> fijado(n, false);

    const Nodo& nd_dest = g.nodo(destino);
    double d0 = haversine(g.nodo(origen).lat, g.nodo(origen).lon, nd_dest.lat, nd_dest.lon);
    double h0 = 0.0;
    if (p == Peso::Distancia) {
        h0 = d0;
    } else {
        h0 = d0 / vmax;
    }

    g_coste[origen] = 0.0;
    pq.push(Par(w * h0, origen));

    while (!pq.empty()) {
        int u = pq.top().second;
        pq.pop();

        if (fijado[u]) continue;
        fijado[u] = true;

        r.nodos_explorados++;
        if (u == destino) break;

        for (const Arco& a : g.adyacentes(u)) {
            double ng = g_coste[u] + peso(a, p);
            if (!fijado[a.destino] && ng < g_coste[a.destino]) {
                g_coste[a.destino] = ng;
                anterior[a.destino] = u;
                const Nodo& nv = g.nodo(a.destino);
                double d_recta = haversine(nv.lat, nv.lon, nd_dest.lat, nd_dest.lon);
                double h = 0.0;
                if (p == Peso::Distancia) {
                    h = d_recta;
                } else {
                    h = d_recta / vmax;
                }
                pq.push(Par(ng + w * h, a.destino));
            }
        }
    }

    if (g_coste[destino] < INF) {
        r.coste = g_coste[destino];
        r.camino = reconstruir(anterior, origen, destino);
    }
    return r;
}

// 3) opcional
inline Resultado astar(const Grafo& g, int origen, int destino, Peso p, double w = 1.0) {
    double vmax = 1.0;
    if (p == Peso::Tiempo) {
        vmax = g.velocidad_maxima();
    }
    return astar_con_vmax(g, origen, destino, p, w, vmax);
}

// 4) opcional -> Dijkstra completo desde origen hasta todos los cruces
inline vector<double> dijkstra_todos(const Grafo& g, int origen, Peso p) {
    int n = g.num_nodos();
    vector<double> dist(n, INF);
    if (origen < 0 || origen >= n) {
        return dist;
    }

    using Par = pair<double, int>;
    priority_queue<Par, vector<Par>, greater<Par>> pq;

    dist[origen] = 0.0;
    pq.push(Par(0.0, origen));

    while (!pq.empty()) {
        double d = pq.top().first;
        int u = pq.top().second;
        pq.pop();

        if (d > dist[u]) continue;

        for (const Arco& a : g.adyacentes(u)) {
            double nueva_dist = d + peso(a, p);
            if (nueva_dist < dist[a.destino]) {
                dist[a.destino] = nueva_dist;
                pq.push(Par(nueva_dist, a.destino));
            }
        }
    }
    return dist;
}

// 5) opcional -> BFS: mínimo nº de arcos entre origen y destino
inline int bfs_saltos(const Grafo& g, int origen, int destino) {
    int n = g.num_nodos();
    if (origen < 0 || origen >= n || destino < 0 || destino >= n) return -1;
    if (origen == destino) return 0;

    vector<int> dist(n, -1);
    queue<int> cola;
    dist[origen] = 0;
    cola.push(origen);

    while (!cola.empty()) {
        int u = cola.front();
        cola.pop();
        for (const Arco& a : g.adyacentes(u)) {
            if (dist[a.destino] == -1) {
                dist[a.destino] = dist[u] + 1;
                if (a.destino == destino) {
                    return dist[a.destino];
                }
                cola.push(a.destino);
            }
        }
    }
    return -1;
}

// 6) Problema 3a
inline vector<bool> alcanzables(const Grafo& g, int origen) {
    int n = g.num_nodos();
    vector<bool> visto(n, false);
    if (origen < 0 || origen >= n) return visto;

    queue<int> cola;
    visto[origen] = true;
    cola.push(origen);

    while (!cola.empty()) {
        int u = cola.front();
        cola.pop();
        for (const Arco& a : g.adyacentes(u)) {
            if (!visto[a.destino]) {
                visto[a.destino] = true;
                cola.push(a.destino);
            }
        }
    }
    return visto;
}

// 7) Problema 3b
inline vector<int> componentes_fuertes(const Grafo& g) {
    int n = g.num_nodos();
    vector<int> comp(n, -1);
    vector<bool> visto(n, false);
    vector<int> orden;
    orden.reserve(n);

    // primera pasada -> DFS sobre g guardando el orden de finalizacion
    stack<pair<int, int>> pila;
    for (int inicio = 0; inicio < n; ++inicio) {
        if (visto[inicio]) continue;
        visto[inicio] = true;
        pila.push(make_pair(inicio, 0));

        while (!pila.empty()) {
            int u = pila.top().first;
            int& idx = pila.top().second;
            const vector<Arco>& ady = g.adyacentes(u);
            if (idx < static_cast<int>(ady.size())) {
                int v = ady[idx].destino;
                idx++;
                if (!visto[v]) {
                    visto[v] = true;
                    pila.push(make_pair(v, 0));
                }
            } else {
                orden.push_back(u);
                pila.pop();
            }
        }
    }

    // segunda pasada -> DFS sobre el grafo traspuesto en orden inverso
    Grafo gt = g.traspuesto();
    int num_comp = 0;
    stack<int> pila2;
    for (int i = n - 1; i >= 0; --i) {
        int inicio = orden[i];
        if (comp[inicio] != -1) continue;

        comp[inicio] = num_comp;
        pila2.push(inicio);
        while (!pila2.empty()) {
            int u = pila2.top();
            pila2.pop();
            for (const Arco& a : gt.adyacentes(u)) {
                if (comp[a.destino] == -1) {
                    comp[a.destino] = num_comp;
                    pila2.push(a.destino);
                }
            }
        }
        num_comp++;
    }

    return comp;
}
