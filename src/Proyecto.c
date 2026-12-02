// RODRÍGUEZ JARAMILLO ALEJANDRO | GRUPO: 1 | EDA II | SEMESTRE: 2024-1 | PROFESOR: JESÚS CRUZ NAVARRO

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <omp.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb-master/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb-master/stb_image_write.h"

#define L 256
#define MAX_PATH_LEN 512

int ancho, alto, canales, numProcs;
size_t size;
double t_secuencial, t_paralelo, t_cargaImagen, t_generaImagen, t_csv;
const char *nombre;

const char *extraerNombreBase(const char *ruta);
void secuencial(const unsigned char *imagen);
void paralelo(const unsigned char *imagen);
void guardarImagen(const int *histograma, const int *cdf, const int *eqCdf,
                   const int *eqHistograma, unsigned char *imagen, const char *metodo);

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <ruta_de_imagen>\n", argv[0]);
        return 1;
    }

    double t_ini = omp_get_wtime();
    unsigned char *imagen = stbi_load(argv[1], &ancho, &alto, &canales, 0);
    double t_fin = omp_get_wtime();
    t_cargaImagen = t_fin - t_ini;
    nombre = extraerNombreBase(argv[1]);

    if (imagen == NULL) {
        fprintf(stderr, "Error: No se pudo cargar la imagen '%s'.\n", argv[1]);
        return 1;
    }

    size = (size_t)ancho * (size_t)alto;
    printf("\nInfo Imagen:");
    printf("\n\t> Archivo: %s", nombre);
    printf("\n\t> Ancho: %d \n\t> Alto: %d \n\t> Canales: %d \n\t> Tamano imagen: %zu",
           ancho, alto, canales, size);

    if (canales >= 3) {
        unsigned char *grises = (unsigned char *)malloc(size);
        if (grises == NULL) {
            fprintf(stderr, "\nError: Memoria insuficiente para conversion a grises.\n");
            stbi_image_free(imagen);
            return 1;
        }

        for (size_t i = 0; i < size; i++) {
            unsigned char r = imagen[i * (size_t)canales];
            unsigned char g = imagen[i * (size_t)canales + 1];
            unsigned char b = imagen[i * (size_t)canales + 2];
            grises[i] = (unsigned char)(0.3f * (float)r + 0.59f * (float)g + 0.11f * (float)b);
        }

        char str[MAX_PATH_LEN];
        snprintf(str, sizeof(str), "EscalaGrises_%s", nombre);
        stbi_write_jpg(str, ancho, alto, 1, grises, 100);

        secuencial(grises);
        paralelo(grises);
        free(grises);
    } else {
        secuencial(imagen);
        paralelo(imagen);
    }

    printf("\n\nTiempos:");
    printf("\n\t> Tiempo secuencial: %.15f s", t_secuencial);
    printf("\n\t> Tiempo paralelo: %.15f s", t_paralelo);
    printf("\n\t> Tiempo de carga de imagen: %.15f s", t_cargaImagen);
    printf("\n\t> Tiempo de generacion de imagen: %.15f s", t_generaImagen);
    printf("\n\t> Tiempo de generacion de csv: %.15f s", t_csv);

    printf("\n\nMetricas:");
    numProcs = omp_get_num_procs();
    printf("\n\t> Procesadores: %d", numProcs);

    if (t_paralelo > 0.0) {
        double speedup = t_secuencial / t_paralelo;
        double eficiencia = speedup / (double)numProcs;
        double overhead = t_paralelo - (t_secuencial / (double)numProcs);

        printf("\n\t> El speedup es: %.15f", speedup);
        printf("\n\t> La eficiencia es: %.15f", eficiencia);
        printf("\n\t> El tiempo de overhead es: %.15f s\n", overhead);
    } else {
        printf("\n\t> Tiempo paralelo inferior a la resolucion del reloj.\n");
    }

    stbi_image_free(imagen);
    return 0;
}

const char *extraerNombreBase(const char *ruta) {
    const char *slash = strrchr(ruta, '/');
    const char *backslash = strrchr(ruta, '\\');
    const char *sep = slash > backslash ? slash : backslash;
    return sep ? sep + 1 : ruta;
}

void secuencial(const unsigned char *imagen) {
    double t_ini = omp_get_wtime();

    int histograma[L];
    for (int i = 0; i < L; i++) {
        histograma[i] = 0;
    }

    for (size_t i = 0; i < size; i++) {
        histograma[imagen[i]]++;
    }

    int cdf[L];
    cdf[0] = histograma[0];
    for (int i = 1; i < L; i++) {
        cdf[i] = histograma[i] + cdf[i - 1];
    }

    int cdf_min = 0;
    for (int i = 0; i < L; i++) {
        if (cdf[i] != 0) {
            cdf_min = cdf[i];
            break;
        }
    }

    for (int i = 0; i < L; i++) {
        if (cdf[i] != 0 && cdf[i] < cdf_min) {
            cdf_min = cdf[i];
        }
    }

    int eqCdf[L];
    double denom = (double)size - (double)cdf_min;
    for (int i = 0; i < L; i++) {
        if (cdf[i] == 0 || denom <= 0.0) {
            eqCdf[i] = 0;
        } else {
            double division = ((double)cdf[i] - (double)cdf_min) / denom;
            int val = (int)round((division * (L - 2)) + 1.0);
            if (val < 0) val = 0;
            if (val > 255) val = 255;
            eqCdf[i] = val;
        }
    }

    unsigned char *eqImage = (unsigned char *)malloc(size);
    if (eqImage == NULL) {
        fprintf(stderr, "\nError: Memoria insuficiente en secuencial().\n");
        return;
    }

    for (size_t i = 0; i < size; i++) {
        eqImage[i] = (unsigned char)eqCdf[imagen[i]];
    }

    int eqHistograma[L];
    for (int i = 0; i < L; i++) {
        eqHistograma[i] = 0;
    }

    for (size_t i = 0; i < size; i++) {
        eqHistograma[eqImage[i]]++;
    }

    double t_fin = omp_get_wtime();
    t_secuencial = t_fin - t_ini;

    guardarImagen(histograma, cdf, eqCdf, eqHistograma, eqImage, "secuencial");
}

void paralelo(const unsigned char *imagen) {
    numProcs = omp_get_num_procs();
    int cdf_min = 0;
    int histograma[L];
    int eqHistograma[L];
    int cdf[L];
    int eqCdf[L];
    double division;

    unsigned char *eqImage = (unsigned char *)malloc(size);
    if (eqImage == NULL) {
        fprintf(stderr, "\nError: Memoria insuficiente en paralelo().\n");
        return;
    }

    double t_ini_paralelo = omp_get_wtime();

    #pragma omp parallel num_threads(numProcs)
    {
        #pragma omp for
        for (int i = 0; i < L; i++) {
            histograma[i] = 0;
        }

        #pragma omp for reduction(+:histograma[:L])
        for (size_t i = 0; i < size; i++) {
            histograma[imagen[i]]++;
        }

        #pragma omp single
        {
            cdf[0] = histograma[0];
            for (int i = 1; i < L; i++) {
                cdf[i] = histograma[i] + cdf[i - 1];
            }

            for (int i = 0; i < L; i++) {
                if (cdf[i] != 0) {
                    cdf_min = cdf[i];
                    break;
                }
            }
        }

        #pragma omp for reduction(min:cdf_min)
        for (int i = 0; i < L; ++i) {
            if (cdf[i] != 0 && cdf[i] < cdf_min) {
                cdf_min = cdf[i];
            }
        }

        double denom = (double)size - (double)cdf_min;

        #pragma omp for private(division)
        for (int i = 0; i < L; i++) {
            if (cdf[i] == 0 || denom <= 0.0) {
                eqCdf[i] = 0;
            } else {
                division = ((double)cdf[i] - (double)cdf_min) / denom;
                int val = (int)round((division * (L - 2)) + 1.0);
                if (val < 0) val = 0;
                if (val > 255) val = 255;
                eqCdf[i] = val;
            }
        }

        #pragma omp for
        for (size_t i = 0; i < size; i++) {
            eqImage[i] = (unsigned char)eqCdf[imagen[i]];
        }

        #pragma omp for
        for (int i = 0; i < L; i++) {
            eqHistograma[i] = 0;
        }

        #pragma omp for reduction(+:eqHistograma[:L])
        for (size_t i = 0; i < size; i++) {
            eqHistograma[eqImage[i]]++;
        }
    }

    double t_fin_paralelo = omp_get_wtime();
    t_paralelo = t_fin_paralelo - t_ini_paralelo;

    guardarImagen(histograma, cdf, eqCdf, eqHistograma, eqImage, "paralelo");
}

void guardarImagen(const int *histograma, const int *cdf, const int *eqCdf,
                   const int *eqHistograma, unsigned char *imagen, const char *metodo) {
    char nombreImagen[MAX_PATH_LEN];
    char nombreCSV[MAX_PATH_LEN];

    snprintf(nombreImagen, sizeof(nombreImagen), "%s_%s_.jpg", nombre, metodo);
    snprintf(nombreCSV, sizeof(nombreCSV), "%s_%s_histo.csv", nombre, metodo);

    double t_ini = omp_get_wtime();
    FILE *archivo = fopen(nombreCSV, "w");
    if (archivo == NULL) {
        fprintf(stderr, "Error: No se pudo crear el archivo '%s'.\n", nombreCSV);
    } else {
        fprintf(archivo, "Indice,Histograma,CDF,EqCDF,EqHistograma\n");
        for (int i = 0; i < L; i++) {
            fprintf(archivo, "%d,%d,%d,%d,%d\n",
                    i, histograma[i], cdf[i], eqCdf[i], eqHistograma[i]);
        }
        fclose(archivo);
    }
    double t_fin = omp_get_wtime();
    t_csv = t_fin - t_ini;

    double t_ini_imagen = omp_get_wtime();
    stbi_write_jpg(nombreImagen, ancho, alto, 1, imagen, 100);
    free(imagen);
    double t_fin_imagen = omp_get_wtime();
    t_generaImagen = t_fin_imagen - t_ini_imagen;
}
