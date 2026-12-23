/*  Arquitectura de Computadores - Ingenierï¿½a Informï¿½tica (Facultad de Informï¿½tica - EHU)
    Laboratorio de OpenMP - PROYECTO

    fun_s.c        VERSIï¿½N PARALELA
    Rutinas utilizadas en el programa grupopal.c
*****************************************************************************************/

#include <stdlib.h>
#include <math.h>
#include <float.h>      // DBL_MAX
#include <string.h>
#include <omp.h>
#include <time.h>

#include "def_gp.h"   // definiciones de constantes y estructuras de datos

// Definiciones de tiempo

/* 1 - Funciï¿½n para calcular la distancia entre dos palabras
       (distancia del coseno)

       Entrada:  dos palabras de la variable DIMENSIONES (por referencia)
       Salida:   distancia (double)
******************************************************************************************/
double dist_pal(float *pal1, float *pal2){
    // POR HACER
    // Calcular la distancia entre dos elementos (distancia de correlaciï¿½n)
    double pearson_cor, varxy, varxx, varyy;
    double sum_pal1 = 0, sum_pal2 = 0;
    for (int i=0;i<50;i++){
        sum_pal1 += pal1[i];
        sum_pal2 += pal2[i];
    }
    float med_pal1 = sum_pal1/50;
    float med_pal2 = sum_pal2/50;

    varxy = 0; varxx = 0; varyy = 0;
    for (int i = 0; i<50;i++) {
        varxy+=(pal1[i]-med_pal1)*(pal2[i]-med_pal2);
        varxx+=pow((pal1[i]-med_pal1),2);
        varyy+=pow(pal2[i]-med_pal2,2);
    }

    pearson_cor = varxy/(sqrt(varxx)*sqrt(varyy));
    pearson_cor = (pearson_cor+1.0)/2.0;
    double dis = 1.0-pearson_cor;
    if (varxx == 0 || varyy == 0) return 1.0;
    return dis;
}


/* 2 - Funciï¿½n para calcular el grupo mï¿½s cercano (centroide mï¿½s cercano)

       Entrada:  num_pal  nï¿½mero de palabras, int
                 pal     matriz de tamaï¿½o EMAX x DIMENSIONES
                 cent     matriz de tamaï¿½o num_clusters x DIMENSIONES
       Salida:   grupo   vector de tamaï¿½o EMAX, con el grupo correspondiente a cada palabra
******************************************************************************************/
void grupo_cercano (int num_pal, float pal[][DIMENSIONES], float cent[][DIMENSIONES], int *grupo){

    int i,j;
	double d,dmin;
 	#pragma omp parallel for private(j,d,dmin) schedule(runtime)
	for (i=0;i<num_pal;i++){
		dmin=DBL_MAX;
		grupo[i]=0;
		for (j=0;j<num_clusters;j++){
			d=dist_pal(pal[i],cent[j]);
			if (d<dmin){
			dmin=d;
			grupo[i]=j;

			}
		}
	}
}



 // POR HACER
    // grupo: centroide más cercano a cada elemento; ese elemento es su «grupo»



/* 3 - Validación de la clasificación: compacidad de los grupos y de los centroides
       Se calcula el índice CVI

       Entrada:  pal     palabras del archivo (matriz de tamaï¿½o EMAX x DIMENSIONES)
                 grupos   lista de miembros de los grupos (vector de structs de tamaï¿½o num_clusters: palabras y cantidad)
                 cent     centroides de los grupos (num_clusters x DIMENSIONES)
       Salida:   ï¿½ndice CVI
                 compacidad    compacidad de los grupos
******************************************************************************************/
double validacion (float pal[][DIMENSIONES], struct cluster *grupos, float cent[][DIMENSIONES], float *compacidad){
  // POR HACER
  // Calcular la compacidad de los grupos: la distancia m�xima entre sus miembros
  // Calcular la dispersi�n de los grupos: para todos los elementos de cada grupo, calcular la distancia m�nima a los centroides de los dem�s grupos y, despu�s, el m�nimo de esas distancias.
  // Calcular el �ndice CVI
	int i, j, m, n;
	double d, disp_min = DBL_MAX, suma_comp = 0.0;

#pragma omp parallel for schedule(runtime) private(j,m,n,d) reduction(min:disp_min) reduction(+:suma_comp)
	for (i = 0; i < num_clusters; i++) {
		//Inicializa>r distancia maxima
		double cmax = 0.0;
		int nm = grupos[i].num;

		for(m = 0; m < nm; m++) {
			int a = grupos[i].elem[m];

			for (n = m +1; n<nm ; n++) {
				//Calcula la distancia en maxima de cada grupo 
				d = dist_pal(pal[a], pal[grupos[i].elem[n]]);
				if ( d > cmax) cmax = d;
				//Si la distancia del grupo es mayor a la maxima pone la actual como maxima
			}

			for (j = 0; j < num_clusters; j++) {
				//Calcula la dispersion minima de cada grupo
				if (j == i) continue;
				d = dist_pal(pal[a], cent[j]);
				if (d < disp_min) disp_min = d;
				//Si la dispersion del grupo es menor a la dispersion minima, pone la actual como minima
			}
		}

		compacidad[i] = (float)cmax;
		suma_comp += cmax;
	}
  	return (suma_comp / num_clusters) / disp_min ;
}


/* 4 - Funciï¿½n para analizar las areas

       Entrada:  grupos   lista de miembros de los grupos (vector de structs de tamaï¿½o num_clusters: palabras y cantidad)
                 area     informaciï¿½n sobre las areas (EMAX x TEMAS)
       Salida:   dist_area anï¿½lisis de las areas: medianas mï¿½ximas y mï¿½nimas, y sus grupos -> array de struct analisis
******************************************************************************************/
void analizar_areas (struct cluster *grupos, float area[][TEMAS], struct analisis *dist_area){

    for (int tema=0;tema<TEMAS;tema++) // Recorrer todos los temas de area[EMAX][TEMAS].
    {
        struct analisis dist_area_aux;
        dist_area_aux.mmax = -FLT_MAX; // Valor float más grande/pequeño posible
        dist_area_aux.mmin = FLT_MAX;
        dist_area_aux.grupo_max = -1;
        dist_area_aux.grupo_min = -1;

        #pragma omp parallel
        {

            struct analisis dist_area_local;
            dist_area_local.mmax = -FLT_MAX;
            dist_area_local.mmin = FLT_MAX;
            dist_area_local.grupo_max = -1;
            dist_area_local.grupo_min = -1;

            #pragma omp for nowait schedule(runtime)
            for (int cluster=0;cluster<num_clusters;cluster++) // Recorrer los grupos[num_clusters], se comparan todos los grupos con el tema actual.
            {
                int n = grupos[cluster].num;
                if (n==0) continue;
                float *aux = malloc(n*sizeof(float)); // Creo un array aux con el mismo tamaño como número de palabra en el grupo correspondiente.
                                                      // Malloc porque sino hay desbordamiento de pila y peta, no rents.
                for (int pal=0;pal<grupos[cluster].num;pal++) // Recorrer las probabilidades de las palabras de cada grupo[cluster]->grupo[cluster].elem[pal]
                {
                    aux[pal] = area[grupos[cluster].elem[pal]][tema]; // Guardando la probabilidad de cada palabra cada grupo en un vector auxialiar.
                }

                //Ordenar el vector auxiliar para calcular la mediana.
                int ordenado = 0;
                while (ordenado == 0)
                {
                    ordenado = 1;
                    float valor_aux; // Variable auxiliar para hacer el intercambio
                    for (int actual=0;actual<grupos[cluster].num-1;actual++)
                    {
                        if (aux[actual]>aux[actual+1])
                        {
                            ordenado = 0;
                            valor_aux = aux[actual+1];
                            aux[actual+1] = aux[actual];
                            aux[actual] = valor_aux;
                        }
                    }

                }

                // Calcular la mediana y comparar con valores mínimos y máximos.
                float mediana_actual = aux[n/2];
                free(aux);
                if (mediana_actual < dist_area_local.mmin)
                {
                    dist_area_local.mmin = mediana_actual;
                    dist_area_local.grupo_min = cluster;
                }
                if (mediana_actual > dist_area_local.mmax)
                {
                    dist_area_local.mmax = mediana_actual;
                    dist_area_local.grupo_max = cluster;
                }
            }
            #pragma omp critical // Juntar los resultados parciales
            {
                if (dist_area_local.mmin<dist_area_aux.mmin)
                {
                    dist_area_aux.mmin = dist_area_local.mmin;
                    dist_area_aux.grupo_min = dist_area_local.grupo_min;
                }
                if (dist_area_local.mmax>dist_area_aux.mmax)
                {
                    dist_area_aux.mmax = dist_area_local.mmax;
                    dist_area_aux.grupo_max = dist_area_local.grupo_max;
                }
            }
        }
        // Guardar el analisis del tema actual en la posición correspondiente.
        dist_area[tema] = dist_area_aux;
    }

}



// OTRAS FUNCIONES DEL PROGRAMA PRINCIPAL
// ======================================

/* 5 - Calcular los medoides
**************************************************************/

void guardar_ordenado(struct medoide *medoid, int n, double dist, int pos){
    int i, j;
    for(i=0; i<n; i++){
        if(dist < medoid[i].dist){
            for(j=n-2; j>=i; j--){
                medoid[j+1].dist = medoid[j].dist;
                medoid[j+1].pos = medoid[j].pos;
            }
            medoid[i].dist = dist;
            medoid[i].pos = pos;
            break;
        }
    }
}

void calcular_medoides(float pal[][DIMENSIONES], struct cluster *grupos, struct medoide **medoides){
    double  dist_min; // Variables compartidas, se protegen en la region single y la critical.
    int     pos_min;

    // Inicializar la estructura


    #pragma omp parallel // Todo dentro de una misma región paralela para no ir creando hilos muchas veces.
    {
        int i,j,k; // Variables privadas porque cada hilo declara las suyas.
        int tam_grupo, elem1, elem2;
        double dist;
        #pragma omp for private(j) collapse(2) schedule(runtime) // Inicialzar el vector, se paraleliza sin problema
        for(i=0; i<num_clusters; i++){
            for(j=0; j<MEDKNN; j++){
                medoides[i][j].dist = DBL_MAX;
                medoides[i][j].pos = -1;
            }
        }

        // Calcular los medoides y sus vecinos
        for(i=0; i<num_clusters; i++){
            // Calcular el medoide
            tam_grupo = grupos[i].num;
            #pragma omp single
            {
                dist_min = DBL_MAX;
                pos_min = -1;
            }

            #pragma omp for schedule(runtime)
            for(j=0; j<tam_grupo; j++){
                elem1 = grupos[i].elem[j];
                dist = 0.0;
                for(k=0; k<tam_grupo; k++){
                    elem2 = grupos[i].elem[k];
                    dist += dist_pal(pal[elem1], pal[elem2]);
                }
                #pragma omp critical
                if(dist < dist_min){
                    dist_min = dist;
                    pos_min = elem1;
                }
            }
            #pragma omp single
            if(pos_min!=-1){
                medoides[i][0].dist = 0.0;
                medoides[i][0].pos = pos_min;
            }

            // Buscar los vecinos del medoide
            #pragma omp for schedule(runtime)
            for(j=0; j<grupos[i].num; j++){
                elem2 = grupos[i].elem[j];
                if(elem2!=pos_min){
                    dist = dist_pal(pal[pos_min], pal[elem2]);
                    #pragma omp critical // Varios hilos guardan a la vez y se puede perder el valor guardado o duplicar.
                    guardar_ordenado(medoides[i]+1, MEDKNN-1, dist, elem2);
                }
            }
        }
    }





}


/* 6 - Valores iniciales de los centroides
**************************************************************/
void inicializar_centroides (float cent[][DIMENSIONES])
{
  int  i, j; // No compensa paralelizar, solo num_cluster veces, y rand() no daria los mimos resultados
  float rnd;
  srand (13);
  for (i=0; i<num_clusters; i++)
  for (j=0; j<DIMENSIONES/2; j++){
    rnd = ((rand() % 10000) / 10000.0)*8-4;
    cent[i][j] = rnd;
    cent[i][j+DIMENSIONES/2] = rnd;
  }
}



/* 7 - Calcular los nuevos centroides y decidir si se debe terminar o no
**************************************************************/

int calc_centroides (float pal[][DIMENSIONES], float cent[][DIMENSIONES], int *grupo, int num_pal)
{
    int     fin;
    float   nuevo_cent[num_clusters][DIMENSIONES];
    double  sumas[num_clusters][DIMENSIONES+1];

    fin = 1;     // 1: la simulaciï¿½n ha terminado; 0: hay que continuar


    #pragma omp parallel
    {
        int i,j; // Como se declaran dentro, no hace falta definirlas como privadas.
        double dis_cent;
        // Nuevos centroides: medias de las variables de cada dimensiï¿½n de los miembros
        // grupo: grupo al que pertenece cada palabra
        // sumas: suma de los valores de las variables de los miembros de cada grupo; el ï¿½ltimo elemento guarda la cantidad
        #pragma omp for collapse(2) schedule(runtime)
        for (i=0; i<num_clusters; i++)
            for (j=0; j<DIMENSIONES+1; j++)
                sumas[i][j] = 0.0;

        // Se procesan muchas palabras en paralelo, aunque la mayor parte del cï¿½lculo
        // se realiza en una variable de reducciï¿½n.
        #pragma omp for reduction(+:sumas[:num_clusters][:DIMENSIONES+1]) schedule(runtime)
        for (i=0; i<num_pal; i++){
            for (j=0; j<DIMENSIONES; j++)
                sumas[grupo[i]][j] += pal[i][j];  // sumar los valores de los miembros de cada grupo para cada variable

            sumas[grupo[i]][DIMENSIONES] ++;         // el ï¿½ltimo elemento (DIMENSIONES) guarda la cantidad
        }

        // Calcular los nuevos centroides de los grupos y decidir si se debe terminar (DELTA1)
        #pragma omp for reduction(&&:fin) schedule(runtime)// Aplicamos un reduction de AND con el fin, porque con que uno sea 0 hay que continuar. 1 && 1 && 1 && 0 -> 0 (hay que continuas)
        for (i=0; i<num_clusters; i++)
        {
            if (sumas[i][DIMENSIONES] > 0)        // el grupo no estï¿½ vacï¿½o
            {
                // ï¿½Coordenadasï¿½ de los nuevos centroides: medias de los miembros
                for (j=0; j<DIMENSIONES; j++)
                    nuevo_cent[i][j] = sumas[i][j] / sumas[i][DIMENSIONES];

                // Decidir si se debe terminar
                dis_cent = dist_pal (&nuevo_cent[i][0], &cent[i][0]);
                if (dis_cent > DELTA1)  fin = 0; // el centroide del grupo se ha movido mï¿½s que DELTA1; continuar la simulaciï¿½n

                // Copiar el nuevo centroide
                for (j=0; j<DIMENSIONES; j++)
                    cent[i][j] = nuevo_cent[i][j];
            }
        }
    }

    return (fin);
}


/* 8 - Guardar los cï¿½digos UNESCO y sus nï¿½meros de lï¿½nea para imprimirlos despuï¿½s
**************************************************************/
void inicializar_codigos_unesco(struct unesco cod_unesco[]){
  cod_unesco[0].linea = 8015;
  strcpy(cod_unesco[0].nombre, "logic");
  cod_unesco[1].linea = 6934;
  strcpy(cod_unesco[1].nombre, "mathematics");
  cod_unesco[2].linea = 14452;
  strcpy(cod_unesco[2].nombre, "astronomy");
  cod_unesco[3].linea = 5913;
  strcpy(cod_unesco[3].nombre, "physics");
  cod_unesco[4].linea = 6298;
  strcpy(cod_unesco[4].nombre, "chemistry");
  cod_unesco[5].linea = 210;
  strcpy(cod_unesco[5].nombre, "life");
  cod_unesco[6].linea = 1896;
  strcpy(cod_unesco[6].nombre, "earth");
  cod_unesco[7].linea = 2277;
  strcpy(cod_unesco[7].nombre, "agriculture");
  cod_unesco[8].linea = 743;
  strcpy(cod_unesco[8].nombre, "medical");
  cod_unesco[9].linea = 766;
  strcpy(cod_unesco[9].nombre, "technology");
  cod_unesco[10].linea = 14797;
  strcpy(cod_unesco[10].nombre, "anthropology");
  cod_unesco[11].linea = 6288;
  strcpy(cod_unesco[11].nombre, "demographics");
  cod_unesco[12].linea = 259;
  strcpy(cod_unesco[12].nombre, "economic");
  cod_unesco[13].linea = 4461;
  strcpy(cod_unesco[13].nombre, "geography");
  cod_unesco[14].linea = 312;
  strcpy(cod_unesco[14].nombre, "history");
  cod_unesco[15].linea = 3737;
  strcpy(cod_unesco[15].nombre, "judicial");
  cod_unesco[16].linea = 19675;
  strcpy(cod_unesco[16].nombre, "linguistics");
  cod_unesco[17].linea = 37538;
  strcpy(cod_unesco[17].nombre, "pedagogy");
  cod_unesco[18].linea = 215;
  strcpy(cod_unesco[18].nombre, "politic");
  cod_unesco[19].linea = 6991;
  strcpy(cod_unesco[19].nombre, "psychology");
  cod_unesco[20].linea = 731;
  strcpy(cod_unesco[20].nombre, "art");
  cod_unesco[21].linea = 12425;
  strcpy(cod_unesco[21].nombre, "sociology");
  cod_unesco[22].linea = 5424;
  strcpy(cod_unesco[22].nombre, "ethics");
  cod_unesco[23].linea = 4268;
  strcpy(cod_unesco[23].nombre, "philosophy");
}
