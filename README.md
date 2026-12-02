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

| Imagen | Resolución | Píxeles | Secuencial | Paralelo (OpenMP) | Speedup | Eficiencia | Overhead |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| `imaGray_3.jpg` | `5723 × 3815` | 21,833,245 | `0.0670 s` | `0.0070 s` | **9.57×** | `47.86%` | `0.00365 s` |
| `Imagen4.jpg` | `3072 × 4608` | 14,155,776 | `0.0310 s` | `0.0020 s` | **15.50×** | `77.50%` | `0.00045 s` |

> En imágenes de alta resolución OpenMP reduce drásticamente el tiempo de cómputo; en imágenes pequeñas el costo de crear y sincronizar hilos puede superar al enfoque secuencial.

---

## Resumen del algoritmo

1. **Carga y conversión a grises:** Lee imágenes JPG/PNG con `stb_image.h`. Si la imagen tiene 3 o más canales, convierte a luminancia mediante $Y = 0.30R + 0.59G + 0.11B$.
2. **Histograma y CDF:** Calcula frecuencias en $L = 256$ niveles, la distribución acumulada (CDF) y su mínimo no nulo ($\text{cdf}_{\min}$).
3. **Transformación de ecualización:** Mapea cada nivel de intensidad mediante:

   $$\mathrm{eqCDF}[i] = \mathrm{round}\left(\frac{\mathrm{CDF}[i] - \mathrm{cdf}_{\min}}{N - \mathrm{cdf}_{\min}} \cdot (L - 2) + 1\right)$$

4. **Paralelización con OpenMP:** Un solo bloque `#pragma omp parallel` con `reduction(+:histograma[:L])`, `omp single` para el CDF y `reduction(min:cdf_min)`. Consulta la explicación detallada en [`src/README.md`](src/README.md).
5. **Salidas:** Genera las imágenes ecualizadas (`*_secuencial_.jpg`, `*_paralelo_.jpg`) y sus histogramas/CDF en CSV (`*_histo.csv`).

---

## Compilación y ejecución

### Requisitos
* Compilador **GCC** (Linux, macOS o MinGW/MSYS2 en Windows) con soporte **OpenMP**.

### Con Makefile
```bash
make
./bin/eq_hist samples/imaGray_3.jpg
./bin/eq_hist samples/Imagen4.jpg
```

### Compilación manual
```bash
gcc -O2 -Wall -fopenmp -Iinclude src/Proyecto.c -o bin/eq_hist -lm
./bin/eq_hist samples/imaGray_3.jpg
```

### Ejemplo de salida
```text
Info Imagen:
  > Archivo: imaGray_3.jpg
  > Ancho: 5723
  > Alto: 3815
  > Canales: 1
  > Tamano imagen: 21833245

Tiempos:
  > Tiempo secuencial: 0.067000150680542 s
  > Tiempo paralelo:   0.006999969482422 s

Metricas:
  > Procesadores: 20
  > El speedup es:   9.571491825613078
  > La eficiencia es: 0.478574591280654
```

---

## Estructura del repositorio

```text
openmp-histogram-equalization/
├── Makefile                               # Automatización de compilación y limpieza
├── src/
│   ├── Proyecto.c                         # Implementación secuencial y paralela (OpenMP)
│   └── README.md                          # Explicación técnica del código y directivas OpenMP
├── include/stb-master/                    # Cabeceras stb_image.h y stb_image_write.h
├── samples/                               # Imágenes originales de prueba
├── media/                                 # Comparativas antes/después optimizadas
└── docs/reporte-ecualizacion-openmp.pdf   # Reporte técnico completo
```

---

## Documentación

* **Explicación del código y OpenMP:** [`src/README.md`](src/README.md)
* **Reporte técnico completo:** [`docs/reporte-ecualizacion-openmp.pdf`](docs/reporte-ecualizacion-openmp.pdf)

---

## Autor

* **Alejandro Rodríguez Jaramillo** — Facultad de Ingeniería, UNAM
