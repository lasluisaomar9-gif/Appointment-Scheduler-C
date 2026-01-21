#ifndef CITAS_H
#define CITAS_H

/* ESTRUCTURA DE CITA */
typedef struct {
	int id;                 /* ID único de 6 dígitos */
	char fecha[15];         /* Formato DD/MM/AA */
	char hora[10];          /* Formato HH:MM */
	int duracionMinutos;    /* 30, 45 o 60 min */
	char codigoMedico[10];
	char cedulaPaciente[15];
	char motivo[100];
	int estado;             /* 0: Cancelada, 1: Activa, 2: Atendida */
} Cita;

/* FUNCIONES DE GESTIÓN */
void agendarCitaPaciente(char *cedulaPaciente);
void agendarCitaAsistente();
void listarCitasGeneral();
void listarCitasPorPaciente(char *cedula);
void listarCitasPorMedico(char *codigoMed);
void atenderCita(char *codigoMed);
void verDiagnosticosPaciente(char *cedula);
void cancelarCita();

#endif





