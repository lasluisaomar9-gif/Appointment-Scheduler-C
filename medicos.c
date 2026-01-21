#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "medicos.h"

#define ARCHIVO_MEDICOS "Data/medicos.txt"
#define RUTA_USUARIOS   "Data/usuarios.txt"

/* MANTENIMIENTO: Verifica que la cadena no tenga números, útil para nombres y especialidades */
int esTextoValido(char *cadena) {
	if (strlen(cadena) == 0) return 0;
	for (int i = 0; cadena[i]; i++) {
		if (!isalpha(cadena[i]) && !isspace(cadena[i])) return 0;
	}
	return 1;
}

/* MANTENIMIENTO: Búsqueda flexible que ignora mayúsculas/minúsculas */
int buscarMedicoPorNombre(char *nombreBusqueda, char *codigoDestino) {
	FILE *f = fopen(ARCHIVO_MEDICOS, "r");
	if (!f) return 0;
	
	Medico m;
	int encontrado = 0;
	char busquedaUpper[50];
	
	strcpy(busquedaUpper, nombreBusqueda);
	for(int i = 0; busquedaUpper[i]; i++) busquedaUpper[i] = toupper(busquedaUpper[i]);
	
	while (fscanf(f, "%9[^|]|%49[^|]|%49[^|]|%49[^\n]\n", m.codigo, m.nombre, m.especialidad, m.horario) == 4) {
		char nombreArchivoUpper[50];
		strcpy(nombreArchivoUpper, m.nombre);
		for(int i = 0; nombreArchivoUpper[i]; i++) nombreArchivoUpper[i] = toupper(nombreArchivoUpper[i]);
		
		if (strstr(nombreArchivoUpper, busquedaUpper) != NULL) {
			strcpy(codigoDestino, m.codigo);
			encontrado = 1;
			break;
		}
	}
	fclose(f);
	return encontrado;
}

/* MANTENIMIENTO: Validador de unicidad para evitar duplicados de ID en el sistema */
int codigoMedicoExiste(char *codigo) {
	FILE *f = fopen(ARCHIVO_MEDICOS, "r");
	if (!f) return 0;
	Medico m;
	while (fscanf(f, "%9[^|]|%49[^|]|%49[^|]|%49[^\n]\n", m.codigo, m.nombre, m.especialidad, m.horario) == 4) {
		if (strcmp(m.codigo, codigo) == 0) {
			fclose(f);
			return 1;
		}
	}
	fclose(f);
	return 0;
}

/* MANTENIMIENTO: Genera ID automático basado en inicial y número aleatorio */
void generarCodigoUnico(char *nombre, char *codigoDestino) {
	srand(time(NULL));
	char inicial = toupper(nombre[0]);
	int aleatorio;
	do {
		aleatorio = rand() % 9000 + 1000;
		sprintf(codigoDestino, "%c%d%c", inicial, aleatorio, 'X');
	} while (codigoMedicoExiste(codigoDestino));
}

void registrarMedico() {
	Medico m;
	int hInicio, mInicio, hFin, mFin;
	
	system("cls");
	printf("=== REGISTRO DE NUEVO MEDICO ===\n");
	while(getchar() != '\n'); // Limpieza de buffer
	
	do {
		printf("Nombre Completo: ");
		fgets(m.nombre, sizeof(m.nombre), stdin);
		m.nombre[strcspn(m.nombre, "\n")] = 0;
	} while(!esTextoValido(m.nombre) && printf("Error: Use solo letras.\n"));
	
	generarCodigoUnico(m.nombre, m.codigo);
	
	do {
		printf("Especialidad medica: ");
		fgets(m.especialidad, sizeof(m.especialidad), stdin);
		m.especialidad[strcspn(m.especialidad, "\n")] = 0;
	} while(!esTextoValido(m.especialidad) && printf("Error: Especialidad invalida.\n"));
	
	printf("\nDefinicion de Jornada Laboral\n");
	printf("Hora de entrada (0-23): ");
	scanf("%d", &hInicio);
	printf("Minutos de entrada (0-59): ");
	scanf("%d", &mInicio);
	printf("Hora de salida (0-23): ");
	scanf("%d", &hFin);
	printf("Minutos de salida (0-59): ");
	scanf("%d", &mFin);
	
	sprintf(m.horario, "%02d:%02d-%02d:%02d", hInicio, mInicio, hFin, mFin);
	
	FILE *fMed = fopen(ARCHIVO_MEDICOS, "a");
	if (fMed) {
		fprintf(fMed, "%s|%s|%s|%s\n", m.codigo, m.nombre, m.especialidad, m.horario);
		fclose(fMed);
		
		/* MANTENIMIENTO: Se crea automáticamente el acceso al sistema con clave por defecto */
		FILE *fUser = fopen(RUTA_USUARIOS, "a");
		if(fUser) {
			fprintf(fUser, "%s|123456|MEDICO\n", m.codigo);
			fclose(fUser);
		}
		printf("\nRegistro exitoso. ID de acceso: %s\n", m.codigo);
	}
	system("pause");
}

void listarMedicos() {
	system("cls");
	FILE *f = fopen(ARCHIVO_MEDICOS, "r");
	Medico m;
	
	printf("=== NOMINA DE MEDICOS ===\n");
	printf("%-10s %-25s %-20s %-15s\n", "ID", "NOMBRE", "ESPECIALIDAD", "HORARIO");
	printf("--------------------------------------------------------------------------\n");
	
	if (!f) {
		printf("No se encontraron registros de medicos.\n");
	} else {
		while (fscanf(f, "%9[^|]|%49[^|]|%49[^|]|%49[^\n]\n", m.codigo, m.nombre, m.especialidad, m.horario) == 4) {
			printf("%-10s %-25s %-20s %-15s\n", m.codigo, m.nombre, m.especialidad, m.horario);
		}
		fclose(f);
	}
	printf("\n");
	system("pause");
}

void eliminarMedicoPorNombre() {
	char nombreBusqueda[50], codigoEncontrado[10];
	Medico m;
	int encontrado = 0;
	
	system("cls");
	printf("=== ELIMINAR MEDICO DEL SISTEMA ===\n");
	printf("Ingrese el nombre del medico: ");
	while(getchar() != '\n'); 
	fgets(nombreBusqueda, sizeof(nombreBusqueda), stdin);
	nombreBusqueda[strcspn(nombreBusqueda, "\n")] = 0;
	
	if (buscarMedicoPorNombre(nombreBusqueda, codigoEncontrado)) {
		FILE *fOrg = fopen(ARCHIVO_MEDICOS, "r");
		FILE *fTmp = fopen("Data/temp_medicos.txt", "w");
		
		while (fscanf(fOrg, "%9[^|]|%49[^|]|%49[^|]|%49[^\n]\n", m.codigo, m.nombre, m.especialidad, m.horario) == 4) {
			if (strcmp(m.codigo, codigoEncontrado) != 0) {
				fprintf(fTmp, "%s|%s|%s|%s\n", m.codigo, m.nombre, m.especialidad, m.horario);
			} else {
				encontrado = 1;
			}
		}
		fclose(fOrg);
		fclose(fTmp);
		remove(ARCHIVO_MEDICOS);
		rename("Data/temp_medicos.txt", ARCHIVO_MEDICOS);
		
		if(encontrado) printf("\nEl medico ha sido removido correctamente.\n");
	} else {
		printf("\nNo se encontro coincidencia para el nombre ingresado.\n");
	}
	system("pause");
}
