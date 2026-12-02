//RODRÍGUEZ JARAMILLO ALEJANDRO GRUPO:1 EDA II SEMESTRE:2024-1 PROFESOR: JESUS CRUZ NAVARRO

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <omp.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb-master/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb-master/stb_image_write.h"

#define L 256 
int ancho, alto, canales, size, numProcs;
double t_secuencial, t_paralelo, t_cargaImagen, t_generaImagen, t_csv;
const char *nombre;

void secuencial(unsigned char *imagen);
void paralelo(unsigned char *imagen);
void guardarImagen(int *histograma, int *cdf, int *eqCdf, int *eqHistograma, unsigned char *imagen, const char *metodo);

int main(int argc, char *argv[]){

    double t_ini = omp_get_wtime();
    unsigned char *imagen = stbi_load(argv[1], &ancho, &alto, &canales, 0);
    double t_fin = omp_get_wtime();
    t_cargaImagen=t_fin-t_ini;
    nombre=argv[1];

    if(imagen==NULL){
        printf("Error: No puede ser cargada la imagen.");
        return 1;

    }else if(canales==3){

        printf("\nInfo Imagen:");
        size = ancho * alto;
        printf("\n\t> Ancho: %d \n\t> Alto: %d \n\t> Canales: %d \n\t> Tamano imagen: %d", ancho, alto, canales, size);

        unsigned char *grises = malloc(size);

        for (size_t i = 0; i < size; i++) {
            unsigned char r = imagen[i * canales];
            unsigned char g = imagen[i * canales + 1];
            unsigned char b = imagen[i * canales + 2];
            grises[i] = (unsigned char)(0.3 * (float)r + 0.59 * (float)g + 0.11 * (float)b);
        }

        char str[L]="EscalaGrises_";
        strcat(str,nombre);

        stbi_write_jpg(str, ancho, alto, 1, grises, 100);
        stbi_image_free(grises);
    
        unsigned char *imagenGrises = stbi_load(str, &ancho, &alto, &canales, 1);
        secuencial(imagenGrises);
        paralelo(imagenGrises);

    }else{
        size = ancho *alto;
        printf("\nInfo Imagen:");
        printf("\n\t> Ancho: %d \n\t> Alto: %d \n\t> Canales: %d \n\t> Tamaño imagen: %d", ancho, alto, canales, size);

        secuencial(imagen);
        paralelo(imagen);
    }

    printf("\n\nTiempos:");
    printf("\n\t> Tiempo secuencial: %.15f",t_secuencial);

    printf("\n\t> Tiempo paralelo: %.15f",t_paralelo);

    printf("\n\t> Tiempo de carga de imagen: %.15f",t_cargaImagen);

    printf("\n\t> Tiempo de generacion de imagen: %.15f",t_generaImagen);

    printf("\n\t> Tiempo de generacion de csv: %.15f",t_csv);
    
     printf("\n\nMetricas:");
     numProcs=omp_get_num_procs();

    printf("\n\t> Procesadores: %d", numProcs);

    double speedup= t_secuencial/t_paralelo;
    printf("\n\t> El speedup es: %.15f", speedup);

    double eficiencia= speedup/numProcs;
    printf("\n\t> La eficiencia es: %.15f", eficiencia);

    double overhead = t_paralelo-(t_secuencial/numProcs);
    printf("\n\t> El tiempo de overhead es: %.15f", overhead);

    free(imagen);
    return 0;
}

void secuencial(unsigned char *imagen){

    double t_ini=omp_get_wtime();

    int histograma[L]; //Se crea el arreglo donde se guardará el histograma de la imagen original, se llena con ceros.
    for(size_t i=0; i<L; i++){
        histograma[i]=0;
    }

    for (size_t i=0; i<size; i++){
        histograma[imagen[i]]++;
    }

    int cdf[L];
    cdf[0] = histograma[0]; // El primer valor del cdf es el mismo que el primer valor del histograma

    for (size_t i = 1; i < L; i++) {
        cdf[i] = histograma[i] + cdf[i - 1];
    }

    int cdf_min=0;
    for (int i = 0; i < L; i++) {
        if (cdf[i] != 0) {
            cdf_min = cdf[i];
            break; // Romper el bucle al encontrar el primer valor distinto de cero
        }
    }

    for (int i = 0; i < L; i++) {
        if (cdf[i] != 0 && cdf[i] < cdf_min) {
            cdf_min = cdf[i];
        }
    }
    //printf("\nMinimo Secuencial: %d", cdf_min);

    int eqCdf[L];
    for (size_t i=0; i<L; i++){
        double division=(double)(cdf[i]-cdf_min)/(size-cdf_min);
        eqCdf[i]=(int)round((division*(L-2))+1);
    }

    unsigned char *eqImage = malloc(size * canales);

        for(size_t i=0; i<size; i++){
            eqImage[i]=eqCdf[imagen[i]];
        }

    int eqHistograma[L];
    for(size_t i=0; i<L; i++){
       eqHistograma[i]=0;
    }

    for (size_t i=0; i<size; i++){
        eqHistograma[eqImage[i]]++;
    }

    double t_fin=omp_get_wtime();  
    t_secuencial=t_fin-t_ini;

    guardarImagen(histograma,cdf,eqCdf,eqHistograma, eqImage,"secuencial");
}  

void paralelo(unsigned char *imagen) {

    numProcs=omp_get_num_procs();
    int cdf_min=0, histograma[L];
    int eqHistograma[L];
    int cdf[L];
    int eqCdf[L];
    double division;
    unsigned char *eqImage = malloc(size * canales);

    double t_ini_paralelo=omp_get_wtime();
    #pragma omp parallel num_threads(numProcs)
    {
        #pragma omp for
        for(size_t i=0; i<L; i++){
            histograma[i]=0;
        }
        #pragma omp barrier

        #pragma omp for reduction(+:histograma[:L])
        for (size_t i=0; i<size; i++){
            histograma[imagen[i]]++;    
        }
        #pragma omp barrier

        #pragma omp single
        {
            cdf[0] = histograma[0]; // El primer valor del cdf es el mismo que el primer valor del histograma

            for (size_t i = 1; i < L; i++) {
                cdf[i] = histograma[i] + cdf[i - 1];
            }

            for (int i = 0; i < L; i++) {
                if (cdf[i] != 0) {
                    cdf_min = cdf[i];
                    break; // Romper el bucle al encontrar el primer valor distinto de cero
                }
            }
            //printf("\nMIN: %d",cdf_min);
        }

        #pragma omp barrier 
        #pragma omp for reduction(min:cdf_min)
        for (int i = 0; i < L; ++i) {
            if (cdf[i] != 0 && cdf[i] < cdf_min) {
                cdf_min = cdf[i];
            }
        }

        //printf("\nMINIMO PARALELO: %d",cdf_min);

        #pragma omp for private(division)
        for (size_t i=0; i<L; i++){
            division=(double)(cdf[i]-cdf_min)/(size-cdf_min);
            eqCdf[i]=(int)round((division*(L-2))+1);
        }
        #pragma omp barrier

        #pragma omp for 
        for(size_t i=0; i<size; i++){
            eqImage[i]=eqCdf[imagen[i]];
        }
        #pragma omp barrier

        #pragma omp for
        for(size_t i=0; i<L; i++){
            eqHistograma[i]=0;
        }
        #pragma omp barrier

        #pragma omp for reduction(+:eqHistograma[:L])
        for (size_t i=0; i<size; i++){
            eqHistograma[eqImage[i]]++;    
        }
    }

    double t_fin_paralelo=omp_get_wtime();
    t_paralelo= t_fin_paralelo-t_ini_paralelo;
    guardarImagen(histograma, cdf, eqCdf, eqHistograma, eqImage,"paralelo");
}


void guardarImagen(int *histograma, int *cdf, int *eqCdf, int *eqHistograma, unsigned char *imagen, const char *metodo){
    char nombreImagen[L];
    char nombreCSV[L];

    sprintf(nombreImagen, "%s_%s_.jpg", nombre, metodo);
    sprintf(nombreCSV, "%s_%s_histo.csv", nombre, metodo);

    double t_ini=omp_get_wtime();
    FILE *archivo = fopen(nombreCSV, "w");
    if (archivo == NULL) {
        printf("No se pudo abrir el archivo.");
    } else {
        fprintf(archivo, "Indice,Histograma,CDF,EqCDF,EqHistograma\n");
        for (int i = 0; i < L; i++) {
            fprintf(archivo, "%d,%d,%d,%d,%d\n", i, histograma[i], cdf[i], eqCdf[i], eqHistograma[i]);
            //fprintf(archivo, "%d,%d,%d\n", i, histograma[i], eqHistograma[i]);

        }
    }
    fclose(archivo);
    double t_fin=omp_get_wtime();
    t_csv= t_fin-t_ini;

    double t_ini_imagen = omp_get_wtime();
    stbi_write_jpg(nombreImagen, ancho, alto, 1, imagen, 100);
    stbi_image_free(imagen);
    double t_fin_imagen = omp_get_wtime();
    t_generaImagen=t_fin_imagen-t_ini_imagen;
}