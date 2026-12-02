# Explicación Técnica del Código (`Proyecto.c`)

Documentación interna de la arquitectura, directivas **OpenMP** y complejidad computacional de `Proyecto.c`.

---

## Flujo de ejecución

```text
Imagen de entrada (argv[1])
   │
   ▼
stbi_load() ──► ¿canales >= 3? ── Sí ──► Conversión a grises (0.30R + 0.59G + 0.11B)
                     │                                 │
                    No (1 canal)                       ▼
                     └───────────────────────► Buffer de luminancia (N píxeles)
                                                       │
                          ┌────────────────────────────┴────────────────────────────┐
                          ▼                                                         ▼
                  secuencial(img)                                             paralelo(img)
               (1 hilo · referencia)                                     (OpenMP · P hilos)
                          │                                                         │
                          ▼                                                         ▼
           *_secuencial_.jpg + *_histo.csv                          *_paralelo_.jpg + *_histo.csv
                          └────────────────────────────┬────────────────────────────┘
                                                       ▼
                                    Speedup, Eficiencia y Overhead (omp_get_wtime)
```

---

## Funciones principales

| Función | Descripción |
| :--- | :--- |
| `main` | Valida argumentos, carga la imagen con `stbi_load`, convierte RGB/RGBA a 1 canal en memoria, ejecuta ambos métodos e imprime tiempos y métricas. |
| `extraerNombreBase` | Obtiene el nombre del archivo sin prefijos de ruta (`samples/Imagen4.jpg` → `Imagen4.jpg`) para generar los archivos de salida en el directorio actual. |
| `secuencial` | Calcula histograma ($L = 256$), CDF, $\text{cdf}_{\min}$, tabla `eqCdf`, remapeo de píxeles e histograma ecualizado en un solo hilo. |
| `paralelo` | Replica el mismo pipeline dentro de un único bloque paralelo de OpenMP para minimizar el costo de creación de hilos. |
| `guardarImagen` | Escribe el CSV (`Indice,Histograma,CDF,EqCDF,EqHistograma`) y guarda la imagen resultante en JPG con `stbi_write_jpg`. |

---

## Directivas OpenMP utilizadas

1. **`#pragma omp parallel num_threads(numProcs)`:** Crea el conjunto de hilos una sola vez para todas las fases del algoritmo.
2. **`#pragma omp for reduction(+:histograma[:L])`:** Cada hilo acumula frecuencias sobre una copia privada de 256 enteros y OpenMP suma los resultados al final, evitando condiciones de carrera sin usar `atomic`.
3. **`#pragma omp single`:** Ejecuta el cálculo secuencial del CDF (`cdf[i] = histograma[i] + cdf[i - 1]`), cuya dependencia entre iteraciones y tamaño reducido ($L = 256$) hacen innecesaria su paralelización.
4. **`#pragma omp for reduction(min:cdf_min)`:** Determina el valor mínimo global distinto de cero del CDF.
5. **`#pragma omp for private(division)`:** Aísla la variable temporal `division` por hilo al calcular la tabla de transformación.
6. **Barreras implícitas:** Cada directiva `omp for` y `omp single` incluye una barrera implícita al finalizar, garantizando la consistencia entre etapas sin barreras redundantes.

---

## Complejidad y métricas

Con $N = \text{ancho} \times \text{alto}$ píxeles, $L = 256$ niveles y $P$ hilos:

* **Tiempo secuencial:** $\mathcal{O}(N + L)$
* **Tiempo paralelo:** $\mathcal{O}(N / P + L)$
* **Espacio:** $\mathcal{O}(N + P \cdot L)$
* **Métricas:**
  * $\text{Speedup} = T_{\text{sec}} / T_{\text{par}}$
  * $\text{Eficiencia} = \text{Speedup} / P$
  * $\text{Overhead} = T_{\text{par}} - (T_{\text{sec}} / P)$

---

[← Volver al README principal](../README.md)
