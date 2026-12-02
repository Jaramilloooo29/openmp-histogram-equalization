# Ecualización de Histogramas en C con OpenMP

Implementación y análisis comparativo de rendimiento de la **ecualización de histogramas de imágenes** en lenguaje **C**, contrastando un enfoque **secuencial** frente a una versión **paralelizada con OpenMP** sobre imágenes en escala de grises y RGB.

> **UNAM · Facultad de Ingeniería** — Estructura de Datos y Algoritmos II · Diciembre 2023  
> *Profesor: Jesús Cruz Navarro*

---

## Comparativa visual (Antes vs. Después)

| Prueba | Imagen original | Imagen ecualizada (OpenMP) |
| :--- | :---: | :---: |
| **Bosque en niebla**<br>`5723 × 3815` (1 canal) | ![Original escala de grises](media/gray-original.jpg) | ![Ecualizada escala de grises](media/gray-ecualizada.jpg) |
| **Escena urbana nocturna**<br>`3072 × 4608` (3 canales → grises) | ![Original urbana](media/urbana-original.jpg) | ![Ecualizada urbana](media/urbana-ecualizada.jpg) |

---

## Resultados de rendimiento (20 hilos)

Las pruebas se ejecutaron comparando la implementación secuencial contra el bloque paralelo en un procesador con 20 hilos lógicos:

| Imagen | Resolución | Píxeles | Secuencial | Paralelo (OpenMP) | Speedup | Eficiencia | Overhead |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| `imaGray_3.jpg` | `5723 × 3815` | 21,833,245 | `0.0670 s` | `0.0070 s` | **9.57×** | `47.86%` | `0.00365 s` |
| `Imagen4.jpg` | `3072 × 4608` | 14,155,776 | `0.0310 s` | `0.0020 s` | **15.50×** | `77.50%` | `0.00045 s` |

> En imágenes de alta resolución el paralelismo con OpenMP reduce drásticamente el tiempo de cómputo; en imágenes pequeñas el costo de creación y sincronización de hilos puede superar al enfoque secuencial.

---

## Cómo funciona el algoritmo

1. **Carga y conversión a escala de grises:** Lee imágenes JPG/PNG mediante `stb_image.h`. Si la entrada tiene 3 canales (RGB), calcula la luminancia por píxel con $Y = 0.30R + 0.59G + 0.11B$.
2. **Histograma y CDF:** Cuenta frecuencias en $L = 256$ niveles y calcula la función de distribución acumulada (CDF) y su mínimo no nulo ($\text{cdf}_{\min}$).
3. **Transformación de ecualización:** Mapea cada nivel de intensidad mediante:
   $$\text{eqCDF}[i] = \text{round}\left(\frac{\text{CDF}[i] - \text{cdf}_{\min}}{N - \text{cdf}_{\min}} \cdot (L - 2) + 1\right)$$
4. **Paralelización con OpenMP:**
   * `#pragma omp parallel num_threads(numProcs)` sobre un único bloque paralelo.
   * `#pragma omp for reduction(+:histograma[:L])` para evitar condiciones de carrera al acumular frecuencias.
   * `#pragma omp single` y `#pragma omp barrier` para el cálculo secuencial del CDF y sincronización entre etapas.
   * `#pragma omp for reduction(min:cdf_min)` y `#pragma omp for private(division)` para el mínimo global y la tabla de mapeo.
5. **Exportación:** Genera las imágenes ecualizadas (`*_secuencial_.jpg`, `*_paralelo_.jpg`) y los histogramas/CDF en CSV (`*_histo.csv`) para verificación exacta entre ambos métodos.

---

## Compilación y ejecución

### Requisitos
* Compilador **GCC** (Linux, macOS o MinGW/MSYS2 en Windows) con soporte **OpenMP**.

### Con Makefile
```bash
make
./bin/eq_hist samples/imaGray_3.jpg
```

### Compilación manual
```bash
gcc -O2 -fopenmp -Iinclude src/Proyecto.c -o bin/eq_hist -lm
./bin/eq_hist samples/imaGray_3.jpg
```

---

## Estructura del repositorio

```text
openmp-histogram-equalization/
├── Makefile                               # Automatización de compilación y limpieza
├── src/Proyecto.c                         # Código fuente (secuencial + OpenMP)
├── include/stb-master/                    # Cabeceras stb_image.h y stb_image_write.h
├── samples/                               # Imágenes de prueba originales
├── media/                                 # Capturas antes/después del README
└── docs/reporte-ecualizacion-openmp.pdf   # Reporte técnico completo
```

---

## Documentación

El análisis detallado de implementación, gráficas de histogramas y conclusiones está disponible en [`docs/reporte-ecualizacion-openmp.pdf`](docs/reporte-ecualizacion-openmp.pdf).

---

## Autor

* **Alejandro Rodríguez Jaramillo** — Facultad de Ingeniería, UNAM
