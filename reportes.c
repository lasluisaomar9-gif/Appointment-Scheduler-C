#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "reportes.h"
#include "citas.h"
#include "medicos.h"
#include "pacientes.h"

#define ARCHIVO_CITAS "Data/citas.txt"
#define ARCHIVO_MEDICOS "Data/medicos.txt"

/* MANTENIMIENTO: Traduce un código de médico (ID) a su nombre real consultando el archivo maestro */
void obtenerNombreMedico(char *codigo, char *nombreDestino) {
	FILE *f = fopen(ARCHIVO_MEDICOS, "r");
	if (!f) { strcpy(nombreDestino, "No registrado"); return; }
	
	char c[10], n[50], e[50], h[50];
	int encontrado = 0;
	while (fscanf(f, "%9[^|]|%49[^|]|%49[^|]|%49[^\n]\n", c, n, e, h) == 4) {
		if (strcmp(c, codigo) == 0) {
			strcpy(nombreDestino, n);
			encontrado = 1;
			break;
		}
	}
	fclose(f);
	if (!encontrado) strcpy(nombreDestino, "Desconocido");
}

/* MANTENIMIENTO: Lista especialidades únicas recorriendo la nómina de médicos */
void mostrarEspecialidadesDisponibles() {
	FILE *f = fopen(ARCHIVO_MEDICOS, "r");
	if (!f) return;
	
	char lista[100][50];
	int n = 0;
	char c[10], nMed[50], esp[50], hor[50];
	
	printf("\nEspecialidades medicas disponibles actualmente:\n");
	while (fscanf(f, "%9[^|]|%49[^|]|%49[^|]|%49[^\n]\n", c, nMed, esp, hor) == 4) {
		int repetida = 0;
		for(int i = 0; i < n; i++) {
			if(stricmp(lista[i], esp) == 0) { repetida = 1; break; }
		}
		if(!repetida) {
			strcpy(lista[n], esp);
			printf(" - %s\n", lista[n]);
			n++;
		}
	}
	fclose(f);
}

void menuReportes() {
	int opc;
	do {
		system("cls");
		printf("\n=== PANEL DE CONTROL DE REPORTES ===\n");
		printf("1. Listado de citas por medico\n");
		printf("2. Pacientes recurrentes\n");
		printf("3. Ranking de demanda medica\n");
		printf("0. Volver al menu principal\n");
		printf("Seleccione una opcion: ");
		scanf("%d", &opc);
		while (getchar() != '\n');
		
		switch (opc) {
		case 1: reporteCitasPorMedico(); break;
		case 2: reportePacientesFrecuentes(); break;
		case 3: reporteMedicosMasDemanda(); break;
		}
	} while (opc != 0);
}

void reporteCitasPorMedico() {
	char nombreBusq[50], codigoMed[10];
	system("cls");
	printf("=== CITAS ASIGNADAS POR MEDICO ===\n");
	printf("Ingrese el nombre del especialista: ");
	fgets(nombreBusq, sizeof(nombreBusq), stdin);
	nombreBusq[strcspn(nombreBusq, "\n")] = 0;
	
	if (!buscarMedicoPorNombre(nombreBusq, codigoMed)) {
		printf("\nNo se encontro registro para el medico indicado.\n");
		system("pause");
		return;
	}
	
	FILE *f = fopen(ARCHIVO_CITAS, "r");
	if (!f) { printf("No existen registros de citas en el sistema.\n"); system("pause"); return; }
	
	Cita c;
	int encontradas = 0;
	printf("\nHistorial para: %s\n", nombreBusq);
	printf("-----------------------------------------------------------------\n");
	printf("%-12s | %-8s | %-15s | %s\n", "FECHA", "HORA", "CEDULA PAC.", "ESTADO");
	printf("-----------------------------------------------------------------\n");
	
	while (fscanf(f, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", 
				  &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, 
				  c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		if (strcmp(c.codigoMedico, codigoMed) == 0) {
			char estStr[15];
			if(c.estado == 0) strcpy(estStr, "Cancelada");
			else if(c.estado == 1) strcpy(estStr, "Activa");
			else strcpy(estStr, "Atendida");
			
			printf("%-12s | %-8s | %-15s | %s\n", c.fecha, c.hora, c.cedulaPaciente, estStr);
			encontradas++;
		}
	}
	fclose(f);
	printf("-----------------------------------------------------------------\n");
	printf("Total de registros encontrados: %d\n", encontradas);
	system("pause");
}

/* MANTENIMIENTO: Identifica pacientes que tienen 2 o más registros en el historial */
void reportePacientesFrecuentes() {
	system("cls");
	printf("=== PACIENTES CON ALTA FRECUENCIA ===\n\n");
	typedef struct { char cedula[15]; int cuenta; } Conteo;
	Conteo lista[500];
	int nPacientes = 0;
	FILE *f = fopen(ARCHIVO_CITAS, "r");
	if (!f) return;
	Cita c;
	
	while (fscanf(f, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", 
				  &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, 
				  c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		int index = -1;
		for(int i=0; i<nPacientes; i++) {
			if(strcmp(lista[i].cedula, c.cedulaPaciente) == 0) { index = i; break; }
		}
		if(index != -1) lista[index].cuenta++;
		else {
			strcpy(lista[nPacientes].cedula, c.cedulaPaciente);
			lista[nPacientes].cuenta = 1;
			nPacientes++;
		}
	}
	fclose(f);
	
	printf("%-20s | %s\n", "CEDULA PACIENTE", "TOTAL DE CITAS");
	printf("------------------------------------------\n");
	for(int i=0; i<nPacientes; i++) {
		if(lista[i].cuenta > 1) printf("%-20s | %d visitas\n", lista[i].cedula, lista[i].cuenta);
	}
	system("pause");
}

/* MANTENIMIENTO: Genera un ranking descendente basado en la cantidad de citas no canceladas */
void reporteMedicosMasDemanda() {
	system("cls");
	printf("=== RANKING DE DEMANDA POR ESPECIALISTA ===\n\n");
	typedef struct { char codigo[10]; int cuenta; } ConteoM;
	ConteoM ranking[100];
	int nMedicos = 0;
	FILE *f = fopen(ARCHIVO_CITAS, "r");
	if (!f) return;
	Cita c;
	
	while (fscanf(f, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", 
				  &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, 
				  c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		if(c.estado == 0) continue; // No contar citas canceladas
		int index = -1;
		for(int i=0; i<nMedicos; i++) {
			if(strcmp(ranking[i].codigo, c.codigoMedico) == 0) { index = i; break; }
		}
		if(index != -1) ranking[index].cuenta++;
		else {
			strcpy(ranking[nMedicos].codigo, c.codigoMedico);
			ranking[nMedicos].cuenta = 1;
			nMedicos++;
		}
	}
	fclose(f);
	
	// Ordenamiento por burbuja para el ranking
	for(int i=0; i<nMedicos-1; i++) {
		for(int j=0; j<nMedicos-i-1; j++) {
			if(ranking[j].cuenta < ranking[j+1].cuenta) {
				ConteoM temp = ranking[j];
				ranking[j] = ranking[j+1];
				ranking[j+1] = temp;
			}
		}
	}
	
	printf("%-4s | %-25s | %s\n", "POS", "NOMBRE DEL MEDICO", "CITAS");
	printf("------------------------------------------------------------\n");
	for(int i=0; i<nMedicos; i++) {
		char nombreMed[50];
		obtenerNombreMedico(ranking[i].codigo, nombreMed);
		printf("%02d   | %-25.25s | %d registros\n", i+1, nombreMed, ranking[i].cuenta);
	}
	system("pause");
}
