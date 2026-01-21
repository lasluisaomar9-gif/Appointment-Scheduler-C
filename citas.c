#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "citas.h"
#include "medicos.h"
#include "pacientes.h"
#include "reportes.h"
#include "seguridad.h"

#define ARCHIVO_CITAS        "Data/citas.txt"
#define ARCHIVO_MEDICOS      "Data/medicos.txt"
#define ARCHIVO_DIAGNOSTICOS "Data/diagnosticos.txt"

/* MANTENIMIENTO: Funciones auxiliares para limpieza de buffers y conversion de tiempo */
void limpiarSaltoLinea(char *cadena) { cadena[strcspn(cadena, "\r\n")] = 0; }
void limpiarEntrada() { int c; while ((c = getchar()) != '\n' && c != EOF); }

int tiempoAMinutos(char *horaStr) {
	int h, m;
	if (sscanf(horaStr, "%d:%d", &h, &m) == 2) return (h * 60) + m;
	return -1;
}

/* MANTENIMIENTO: Validacion de fecha real comparando con el tiempo del sistema (time.h) */
int esFechaFutura(char *f) {
	int d, m, a;
	if (sscanf(f, "%2d/%2d/%2d", &d, &m, &a) != 3) return 0;
	if (a < 100) a += 2000; 
	
	time_t t = time(NULL);
	struct tm *tm = localtime(&t);
	int hoyD = tm->tm_mday, hoyM = tm->tm_mon + 1, hoyA = tm->tm_year + 1900;
	
	if (a > hoyA) return 1;
	if (a < hoyA) return 0;
	if (m > hoyM) return 1;
	if (m < hoyM) return 0;
	return (d >= hoyD);
}

/* MANTENIMIENTO: Verifica si un paciente ya tiene una cita activa con el mismo medico el mismo dia */
int tieneCitaDuplicada(char *cedula, char *codMed, char *fecha) {
	FILE *f = fopen(ARCHIVO_CITAS, "r");
	if (!f) return 0;
	Cita c;
	while (fscanf(f, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		if (strcmp(c.cedulaPaciente, cedula) == 0 && strcmp(c.codigoMedico, codMed) == 0 && strcmp(c.fecha, fecha) == 0 && c.estado == 1) {
			fclose(f); return 1;
		}
	}
	fclose(f); return 0;
}

/* MANTENIMIENTO: Valida que el medico trabaje en ese horario y que no se cruce con otra cita activa */
int medicoDisponibleEnHorario(char *codigoMed, char *fecha, char *horaCitaStr, int duracion) {
	FILE *fMed = fopen(ARCHIVO_MEDICOS, "r");
	if (!fMed) return 0;
	Medico m;
	char hEntradaStr[10], hSalidaStr[10];
	int jornadaOk = 0;
	int inicioCita = tiempoAMinutos(horaCitaStr);
	int finCita = inicioCita + duracion;
	
	while (fscanf(fMed, "%9[^|]|%49[^|]|%49[^|]|%49[^\n]\n", m.codigo, m.nombre, m.especialidad, m.horario) == 4) {
		if (strcmp(m.codigo, codigoMed) == 0) {
			sscanf(m.horario, "%[^-]-%s", hEntradaStr, hSalidaStr);
			int inicioLab = tiempoAMinutos(hEntradaStr);
			int finLab = tiempoAMinutos(hSalidaStr);
			if (inicioCita >= inicioLab && finCita <= finLab) jornadaOk = 1;
			break;
		}
	}
	fclose(fMed);
	if (!jornadaOk) return 0;
	
	FILE *fCitas = fopen(ARCHIVO_CITAS, "r");
	if (!fCitas) return 1;
	Cita c;
	while (fscanf(fCitas, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		if (strcmp(c.codigoMedico, codigoMed) == 0 && strcmp(c.fecha, fecha) == 0 && c.estado == 1) {
			int inicioEx = tiempoAMinutos(c.hora);
			int finEx = inicioEx + c.duracionMinutos;
			if (inicioCita < finEx && finCita > inicioEx) { fclose(fCitas); return 0; }
		}
	}
	fclose(fCitas);
	return 1;
}

/* MANTENIMIENTO: Modulo para agendar citas. Incluye selector de especialidad y balanceo entre medicos */
void agendarCitaPaciente(char *cedulaPaciente) {
	Cita c; char especElegida[50], logMsg[100];
	char especialidades[20][50];
	int nEspecialidades = 0;
	
	system("cls");
	printf("=== AGENDAR CITA ===\n");
	
	FILE *fMed = fopen(ARCHIVO_MEDICOS, "r");
	if (!fMed) { printf("Error: Archivo de medicos no encontrado.\n"); system("pause"); return; }
	
	char cod[10], nom[50], esp[50], hor[50];
	while (fscanf(fMed, "%9[^|]|%49[^|]|%49[^|]|%49[^\n]\n", cod, nom, esp, hor) == 4) {
		int existe = 0;
		for (int i = 0; i < nEspecialidades; i++) {
			if (stricmp(especialidades[i], esp) == 0) { existe = 1; break; }
		}
		if (!existe && nEspecialidades < 20) strcpy(especialidades[nEspecialidades++], esp);
	}
	fclose(fMed);
	
	if (nEspecialidades == 0) { printf("No hay especialidades registradas.\n"); system("pause"); return; }
	printf("Especialidades disponibles actualmente:\n");
	for (int i = 0; i < nEspecialidades; i++) printf(" - %d. %s\n", i + 1, especialidades[i]);
	
	int opc;
	printf("\nSeleccione la especialidad: "); scanf("%d", &opc);
	if (opc < 1 || opc > nEspecialidades) { printf("Opcion invalida.\n"); system("pause"); return; }
	strcpy(especElegida, especialidades[opc - 1]);
	
	printf("Fecha DD/MM/AA: "); scanf("%s", c.fecha);
	if (!esFechaFutura(c.fecha)) { printf("Error: Fecha invalida o pasada.\n"); system("pause"); return; }
	
	printf("Hora HH:MM: "); scanf("%s", c.hora);
	
	fMed = fopen(ARCHIVO_MEDICOS, "r");
	char medicosLibres[20][10];
	int nLibres = 0;
	
	while (fscanf(fMed, "%9[^|]|%49[^|]|%49[^|]|%49[^\n]\n", cod, nom, esp, hor) == 4) {
		if (stricmp(esp, especElegida) == 0 && medicoDisponibleEnHorario(cod, c.fecha, c.hora, 30)) {
			if (!tieneCitaDuplicada(cedulaPaciente, cod, c.fecha)) strcpy(medicosLibres[nLibres++], cod);
		}
	}
	fclose(fMed);
	
	if (nLibres > 0) {
		srand(time(NULL));
		strcpy(c.codigoMedico, medicosLibres[rand() % nLibres]);
		printf("Motivo: "); limpiarEntrada();
		fgets(c.motivo, sizeof(c.motivo), stdin); c.motivo[strcspn(c.motivo, "\n")] = 0;
		
		c.id = (rand() % 900000) + 100000;
		c.duracionMinutos = 30; c.estado = 1;
		strcpy(c.cedulaPaciente, cedulaPaciente);
		
		FILE *f = fopen(ARCHIVO_CITAS, "a");
		fprintf(f, "%d|%s|%s|%d|%s|%s|%s|%d\n", c.id, c.fecha, c.hora, c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, c.estado);
		fclose(f);
		sprintf(logMsg, "Paciente agendo cita ID: %d con medico %s", c.id, c.codigoMedico); registrarLog(cedulaPaciente, logMsg);
		printf("\nCita registrada exitosamente. ID: %d\n", c.id); 
	} else printf("\nSin disponibilidad para esa fecha/hora.\n");
	system("pause");
}

/* MANTENIMIENTO: Permite al personal administrativo agendar citas buscando medicos por nombre */
void agendarCitaAsistente(char *idAsistente) {
	Cita c; char nombreMed[50], logMsg[100];
	system("cls"); 
	printf("=== GESTION DE CITAS ===\n"); 
	printf("Cedula Paciente: "); scanf("%s", c.cedulaPaciente);
	if (!cedulaExiste(c.cedulaPaciente)) { printf("Paciente no registrado.\n"); system("pause"); return; }
	
	printf("Nombre del Medico: "); limpiarEntrada();
	fgets(nombreMed, sizeof(nombreMed), stdin); nombreMed[strcspn(nombreMed, "\n")] = 0;
	
	if (buscarMedicoPorNombre(nombreMed, c.codigoMedico)) {
		printf("Fecha DD/MM/AA: "); scanf("%s", c.fecha);
		if (!esFechaFutura(c.fecha)) { printf("Error: Fecha pasada.\n"); system("pause"); return; }
		if (tieneCitaDuplicada(c.cedulaPaciente, c.codigoMedico, c.fecha)) { printf("Error: Cita duplicada.\n"); system("pause"); return; }
		
		printf("Hora HH:MM: "); scanf("%s", c.hora);
		printf("Duracion (minutos): "); scanf("%d", &c.duracionMinutos);
		
		if (medicoDisponibleEnHorario(c.codigoMedico, c.fecha, c.hora, c.duracionMinutos)) {
			printf("Motivo: "); limpiarEntrada();
			fgets(c.motivo, sizeof(c.motivo), stdin); c.motivo[strcspn(c.motivo, "\n")] = 0;
			c.id = (rand() % 900000) + 100000; c.estado = 1;
			FILE *f = fopen(ARCHIVO_CITAS, "a");
			fprintf(f, "%d|%s|%s|%d|%s|%s|%s|%d\n", c.id, c.fecha, c.hora, c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, c.estado);
			fclose(f);
			sprintf(logMsg, "Cita ID: %d agendada por asistente", c.id); registrarLog(idAsistente, logMsg);
			printf("\nCita registrada con ID: %d\n", c.id); 
		} else printf("Error: Horario no disponible.\n");
	} else printf("Error: Medico no encontrado.\n");
	system("pause");
}

/* MANTENIMIENTO: Registra el diagnostico y marca la cita como ATENDIDA (Estado 2) */
void atenderCita(char *codigoMed) {
	int idBusq, enc = 0;
	Cita c; char diag[500], logMsg[100];
	system("cls"); 
	printf("=== ATENCION MEDICA ===\n"); 
	printf("ID de Cita: "); scanf("%d", &idBusq);
	
	FILE *f = fopen(ARCHIVO_CITAS, "r"), *tmp = fopen("Data/temp_citas.txt", "w"), *fD = fopen(ARCHIVO_DIAGNOSTICOS, "a");
	if (!f || !tmp || !fD) return;
	
	while (fscanf(f, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		if (c.id == idBusq && strcmp(c.codigoMedico, codigoMed) == 0 && c.estado == 1) {
			printf("Ingrese diagnostico: "); limpiarEntrada();
			fgets(diag, sizeof(diag), stdin); diag[strcspn(diag, "\n")] = 0;
			fprintf(fD, "%d|%s|%s|%s|%s\n", c.id, c.cedulaPaciente, c.codigoMedico, c.fecha, diag);
			c.estado = 2; enc = 1;
			sprintf(logMsg, "Atendio cita ID: %d", c.id); registrarLog(codigoMed, logMsg);
		}
		fprintf(tmp, "%d|%s|%s|%d|%s|%s|%s|%d\n", c.id, c.fecha, c.hora, c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, c.estado);
	}
	fclose(f); fclose(fD); fclose(tmp);
	remove(ARCHIVO_CITAS); rename("Data/temp_citas.txt", ARCHIVO_CITAS);
	if (enc) printf("Atencion registrada con exito.\n");
	else printf("Error: Cita no valida.\n");
	system("pause");
}

/* MANTENIMIENTO: Cambia el estado de una cita a CANCELADA (Estado 0) */
void cancelarCita(const char *idUsuario) {
	int idBusq, enc = 0; char logMsg[100];
	FILE *f = fopen(ARCHIVO_CITAS, "r"), *tmp = fopen("Data/temp_citas.txt", "w");
	Cita c;
	system("cls"); 
	printf("=== CANCELAR CITA ===\n"); 
	printf("ID de la cita: "); scanf("%d", &idBusq);
	if (!f || !tmp) return;
	while (fscanf(f, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		if (c.id == idBusq && c.estado == 1) { 
			c.estado = 0; enc = 1; 
			sprintf(logMsg, "Cancelo cita ID: %d", c.id); registrarLog(idUsuario, logMsg);
		}
		fprintf(tmp, "%d|%s|%s|%d|%s|%s|%s|%d\n", c.id, c.fecha, c.hora, c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, c.estado);
	}
	fclose(f); fclose(tmp);
	remove(ARCHIVO_CITAS); rename("Data/temp_citas.txt", ARCHIVO_CITAS);
	if (enc) printf("Cita cancelada con exito.\n");
	else printf("Error: No se pudo cancelar.\n");
	system("pause");
}

/* MANTENIMIENTO: Visualizacion tabular de todas las citas del sistema */
void listarCitasGeneral() {
	FILE *f = fopen(ARCHIVO_CITAS, "r");
	Cita c;
	system("cls");
	printf("=== LISTADO GENERAL DE CITAS ===\n"); 
	printf("%-8s | %-10s | %-6s | %-20s | %s\n", "ID", "FECHA", "HORA", "MEDICO", "ESTADO");
	printf("--------------------------------------------------------------------------\n");
	if (!f) { system("pause"); return; }
	while (fscanf(f, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		char nMed[50], est[15];
		obtenerNombreMedico(c.codigoMedico, nMed);
		if (c.estado == 0) strcpy(est, "CANCELADA");
		else if (c.estado == 1) strcpy(est, "ACTIVA");
		else strcpy(est, "ATENDIDA");
		printf("%-8d | %-10s | %-6s | %-20.20s | %s\n", c.id, c.fecha, c.hora, nMed, est);
	}
	fclose(f);
	system("pause");
}

/* MANTENIMIENTO: Lista citas asociadas exclusivamente a un paciente */
void listarCitasPorPaciente(char *cedula) {
	FILE *f = fopen(ARCHIVO_CITAS, "r");
	Cita c;
	system("cls");
	printf("=== MIS CITAS ===\n"); 
	if (!f) { system("pause"); return; }
	while (fscanf(f, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		if (strcmp(c.cedulaPaciente, cedula) == 0) {
			char nMed[50]; obtenerNombreMedico(c.codigoMedico, nMed);
			char est[15] = "ACTIVA";
			if(c.estado == 0) strcpy(est, "CANCELADA");
			if(c.estado == 2) strcpy(est, "ATENDIDA");
			printf("[%d] %s %s | Medico: %s | %s\n", c.id, c.fecha, c.hora, nMed, est);
		}
	}
	fclose(f);
	system("pause");
}

/* MANTENIMIENTO: Recupera diagnosticos desde el archivo externo por cedula del paciente */
void verDiagnosticosPaciente(char *cedula) {
	FILE *f = fopen(ARCHIVO_DIAGNOSTICOS, "r");
	int id; char ced[15], med[10], fecha[15], diag[500];
	system("cls");
	printf("=== MIS DIAGNOSTICOS ===\n"); 
	if (!f) { printf("Sin registros.\n"); system("pause"); return; }
	while (fscanf(f, "%d|%[^|]|%[^|]|%[^|]|%[^\n]\n", &id, ced, med, fecha, diag) == 5) {
		if (strcmp(ced, cedula) == 0) {
			char nMed[50]; obtenerNombreMedico(med, nMed);
			printf("\nFecha: %s | Medico: %s\nDiagnostico: %s\n---", fecha, nMed, diag);
		}
	}
	fclose(f); system("pause");
}

/* MANTENIMIENTO: Agenda de trabajo para el medico (solo muestra citas activas) */
void listarCitasPorMedico(char *codigoMed) {
	FILE *f = fopen(ARCHIVO_CITAS, "r");
	Cita c;
	system("cls");
	printf("=== AGENDA PENDIENTE ===\n"); 
	if (!f) { system("pause"); return; }
	while (fscanf(f, "%d|%[^|]|%[^|]|%d|%[^|]|%[^|]|%[^|]|%d\n", &c.id, c.fecha, c.hora, &c.duracionMinutos, c.codigoMedico, c.cedulaPaciente, c.motivo, &c.estado) == 8) {
		if (strcmp(c.codigoMedico, codigoMed) == 0 && c.estado == 1) {
			printf("ID: %d | Hora: %s | Paciente: %s\n", c.id, c.hora, c.cedulaPaciente);
		}
	}
	fclose(f);
	system("pause");
}
