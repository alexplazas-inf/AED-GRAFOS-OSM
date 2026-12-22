# Rutas en coche por Murcia (AEDI - Tema 4)

Pedro Miguel Fuentes Martínez y Alejandro Plazas Rodríguez.
Algoritmos y Estructuras de Datos I, Universidad de Murcia (curso 2026/27).

Trabajo sobre grafos dirigidos usando la red de calles de Murcia (distritos Centro, Norte y Sur) sacada de OpenStreetMap. El grafo que carga el programa en C++ tiene 2.544 cruces y 5.246 arcos dirigidos.

El código está en C++17 y resuelve los tres problemas del trabajo:

- P1 (ruta más rápida): Dijkstra minimizando el tiempo en segundos.
- P2 (ruta más corta): Dijkstra minimizando la distancia en metros.
- P3 (alcanzabilidad): BFS y componentes fuertemente conexas con Kosaraju.

También comparamos Dijkstra lineal O(n^2), Dijkstra con montículo y A* (con pesos w = 1, 1.5 y 2), además de un análisis de tiempo de acceso desde cada cruce hasta la estación del Carmen.

## Qué hay en cada carpeta

- `data/`: `centro-norte-sur.graph` (el formato que lee el programa en C++), su versión `.graphml` y `metadatos.json` con los datos de la descarga.
- `scripts/`: `descargar_mapas.py` para volver a bajar la zona con `osmnx` si hiciera falta.
- `docs/`: `mapa-final-centro-norte-sur.png`.
- `src/`: código en C++ (`grafo.hpp`, `algoritmos.hpp`, `main.cpp`), script de gráficas (`analizar.py`), los ficheros de salida (`resultados.csv`, `componentes.txt`, `accesibilidad.csv`) y la carpeta `graficas/` con los PNG y mapas HTML.
- `requirements.txt`: dependencias de Python.

## Requisitos

- Compilador de C++17 (`g++`, por ejemplo MinGW-w64 o MSYS2 en Windows).
- Python 3 (en Windows lo lanzamos con `py`) con `pandas` y `matplotlib`, más `folium` si se quieren generar los mapas HTML interactivos. `osmnx` solo hace falta si se vuelve a ejecutar `scripts/descargar_mapas.py`.

Si quieres montar un entorno virtual desde la raíz del proyecto:

```powershell
py -m venv .venv
.venv\Scripts\Activate.ps1
py -m pip install -r requirements.txt
# Rutas en coche por Murcia (AED I - Tema 4)

Pedro Miguel Fuentes Martínez y Alejandro Plazas Rodríguez.
Algoritmos y Estructuras de Datos I, Universidad de Murcia (curso 2026/27).

Trabajo sobre grafos dirigidos usando la red de calles de Murcia (distritos Centro, Norte y Sur) sacada de OpenStreetMap. El fichero `data/centro-norte-sur.graph` tiene 2.544 cruces y 5.257 arcos dirigidos; al cargarlo en C++ se descartan 11 bucles (arcos que empiezan y terminan en el mismo cruce), quedando 5.246 arcos.

El código está en C++17 y resuelve los problemas planteados en la práctica:

- P1 (ruta más rápida): Dijkstra minimizando el tiempo en segundos.
- P2 (ruta más corta): Dijkstra minimizando la distancia en metros.
- P3 (alcanzabilidad): BFS y componentes fuertemente conexas con Kosaraju.
- Accesibilidad: Dijkstra sobre el grafo traspuesto para obtener el tiempo desde cada cruce hasta la estación del Carmen.

También comparamos Dijkstra lineal O(n^2), Dijkstra con montículo y A* (con pesos w = 1, 1.5 y 2).

## Qué hay en cada carpeta

- `data/`: `centro-norte-sur.graph` (el formato que lee el programa en C++), su versión `.graphml` y `metadatos.json` con la fecha de descarga y versión de `osmnx` (2.2.0).
- `scripts/`: `descargar_mapas.py` para volver a bajar la zona con `osmnx` si hiciera falta.
- `docs/`: `mapa-final-centro-norte-sur.png`.
- `src/`: código en C++ (`grafo.hpp`, `algoritmos.hpp`, `main.cpp`), script de análisis (`analizar.py`), los ficheros de salida (`resultados.csv`, `componentes.txt`, `accesibilidad.csv`) y `graficas/` con los cinco PNG (150 ppp) y los dos mapas HTML interactivos.
- `requirements.txt`: dependencias de Python.

## Requisitos

- Compilador de C++17 (`g++`, por ejemplo MinGW-w64 o MSYS2 en Windows).
- Python 3 (en Windows lo lanzamos con `py`) con `pandas` y `matplotlib`, más `folium` para los mapas HTML interactivos. `osmnx` solo hace falta si se vuelve a ejecutar `scripts/descargar_mapas.py`.

Si quieres montar un entorno virtual desde la raíz del proyecto:

```powershell
py -m venv .venv
.venv\Scripts\Activate.ps1
py -m pip install -r requirements.txt
```

## Compilar y ejecutar

Todos estos comandos se lanzan desde `src/`.

Compilar con `-O2` para que los tiempos sean representativos:

```powershell
g++ -O2 -std=c++17 main.cpp -o grafos.exe
```

En Windows PowerShell conviene redirigir con `cmd /c` porque el `>` de PowerShell guarda en UTF-16 y `pandas` falla al leer los CSV. Si las tildes de las calles salen mal en consola al usar `ruta`, ejecuta antes `chcp 65001`.

```powershell
# Ejemplo de ruta (P1 y P2): estación de San Andrés -> estación del Carmen
.\grafos.exe ruta ..\data\centro-norte-sur.graph 37.9877 -1.1380 37.9742 -1.1306

# Experimento comparativo (200 pares aleatorios, semilla 42)
cmd /c ".\grafos.exe experimento ..\data\centro-norte-sur.graph 200 42 > resultados.csv"

# Alcanzabilidad y componentes fuertemente conexas (P3)
cmd /c ".\grafos.exe componentes ..\data\centro-norte-sur.graph 37.9841 -1.1286 > componentes.txt"

# Accesibilidad hacia la estación del Carmen
cmd /c ".\grafos.exe accesibilidad ..\data\centro-norte-sur.graph 37.9746 -1.1299 > accesibilidad.csv"
```

Si un cruce no puede llegar a la estación del Carmen, `accesibilidad.csv` guarda `-1`. En Linux o macOS se compila igual pero se ejecuta con `./grafos`, rutas con `/` y redirección directa sin `cmd /c`.

Para comprobar los costes, ver las medias por pantalla y generar las imágenes (150 ppp) y los mapas HTML en `src/graficas/`:

```powershell
py analizar.py
```

## Datos y reproducibilidad

El grafo ya va incluido en `data/centro-norte-sur.graph`, así que no hace falta descargarlo de nuevo. Si se vuelve a ejecutar `python scripts/descargar_mapas.py`, el grafo puede variar porque OpenStreetMap se actualiza constantemente.

Con el mismo grafo y la semilla `42`, el experimento saca siempre los mismos 200 pares, costes, caminos y nodos explorados en cualquier ordenador; solo cambian los milisegundos según el equipo, el compilador y el sistema operativo. Dijkstra lineal se mide una vez por par; Dijkstra con montículo y las variantes de A* se miden haciendo 100 búsquedas seguidas y tomando la media. Los CSV, las gráficas de `src/graficas/` y las tablas de la memoria PDF corresponden todos a esta misma ejecución en Windows.

## Ejemplo de ruta (San Andrés -> Estación del Carmen)

Salida obtenida con `.\grafos.exe ruta ..\data\centro-norte-sur.graph 37.9877 -1.1380 37.9742 -1.1306` (del cruce 114, OSM `249769725`, al cruce 1662, OSM `1289160956`):

- Problema 1 (más rápida): 303.421 s (5.057 min), 2715.803 m (2.716 km), 52 cruces (23 calles) y mínimo de 31 tramos por BFS.
- Problema 2 (más corta): 304.138 s (5.069 min), 2710.140 m (2.710 km), 53 cruces (25 calles).
- Diferencia: ir por la más corta ahorra 5.663 m y añade 0.717 s (0.012 min).
- Peso-Tiempo: `dijkstra_lineal` (2205 nodos, 13.002 ms) y `dijkstra_heap` (2205 nodos, 0.400 ms) dan 303.421 s, igual que A* con w = 1.0 (1365 nodos, 1.299 ms), w = 1.5 (987 nodos, 1.000 ms) y w = 2.0 (706 nodos, 0.700 ms).
- Peso-Distancia: el óptimo de 2710.140 m lo sacan `dijkstra_lineal` (2000 nodos, 11.991 ms), `dijkstra_heap` (2000 nodos, 0.499 ms) y `astar w=1.0` (404 nodos, 0.502 ms); `astar w=1.5` explora 259 nodos (0.300 ms) con +5.663 m (2715.803 m) y `astar w=2.0` explora 163 nodos (0.100 ms) con +70.044 m (2780.184 m).

## Resumen de resultados obtenidos

Con los 200 pares no hubo ninguna diferencia de coste entre Dijkstra lineal, Dijkstra con montículo y A* con w = 1.0 (ni en tiempo ni en distancia). La velocidad máxima detectada en la red es 25.0008 m/s.

- Tiempo:
  - `dijkstra_lineal`: 1266.3 nodos de media, 7.667 ms.
  - `dijkstra_heap`: 1266.3 nodos, 0.1782 ms (43.0x más rápido que lineal).
  - `astar w=1.0`: 890.8 nodos (-29.7%), 0.8353 ms (9.2x), 0/200 subóptimos.
  - `astar w=1.5`: 689.6 nodos (-45.5%), 0.6563 ms (11.7x), error medio 0.03% (máx 2.64%), 2/200 subóptimos.
  - `astar w=2.0`: 496.0 nodos (-60.8%), 0.4815 ms (15.9x), error medio 0.08% (máx 5.95%), 7/200 subóptimos.
- Distancia:
  - `dijkstra_lineal`: 1240.1 nodos de media, 7.5465 ms.
  - `dijkstra_heap`: 1240.1 nodos, 0.162 ms (46.6x más rápido que lineal).
  - `astar w=1.0`: 346.5 nodos (-72.1%), 0.3461 ms (21.8x), 0/200 subóptimos.
  - `astar w=1.5`: 104.3 nodos (-91.6%), 0.1174 ms (64.3x), error medio 3.25% (máx 23.45%), 144/200 subóptimos.
  - `astar w=2.0`: 75.3 nodos (-93.9%), 0.0895 ms (84.3x), error medio 5.32% (máx 28.78%), 160/200 subóptimos.
- Componentes y alcanzabilidad (cruce 798, OSM `693460030`): 42 componentes fuertemente conexas (una principal de 2.501 cruces, dos de 2 y 39 de 1); desde ese cruce se alcanzan 2.525 de 2.544 y 2.517 pueden llegar a él.
- Accesibilidad a la estación del Carmen: llegan 2.517 de los 2.544 cruces (27 sin camino), mediana 5.0 min, media 4.76 min, percentil 95 de 7.97 min y máximo 9.63 min.

## Uso de IA

El detalle del uso de herramientas de IA, los prompts empleados y el reparto del trabajo están recogidos en los apartados 7 y 8 de la memoria PDF.
