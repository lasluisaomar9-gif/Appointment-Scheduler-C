#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "seguridad.h"
#include "pacientes.h"
#include "medicos.h"
#include "citas.h"
#include "reportes.h"

/* MANTENIMIENTO: Interfaz exclusiva para el rol de Paciente */
void menuPaciente(char *idPaciente) {
	int opc;
	do {
		system("cls");
		printf("\n=== MODULO PACIENTE ===\n");
		printf("Usuario: %s\n", idPaciente);
		printf("---------------------------\n");
		printf("1. Agendar cita\n2. Mis citas\n3. Cancelar cita\n4. Mis diagnosticos\n0. Salir\n");
		printf("Seleccione: ");
		scanf("%d", &opc);
		while (getchar() != '\n');
		
		switch (opc) {
		case 1: agendarCitaPaciente(idPaciente); break;
		case 2: listarCitasPorPaciente(idPaciente); break;
		case 3: cancelarCita(idPaciente); break;
		case 4: verDiagnosticosPaciente(idPaciente); break;
		}
	} while (opc != 0);
}

/* MANTENIMIENTO: Interfaz exclusiva para Médicos */
void menuMedico(char *idMed) {
	int opc;
	do {
		system("cls");
		printf("\n=== MODULO MEDICO ===\n");
		printf("Doctor: %s\n", idMed);
		printf("---------------------------\n");
		printf("1. Agenda\n2. Atender cita\n3. Agendar a paciente\n4. Cancelar cita\n0. Salir\n");
		printf("Seleccione: ");
		scanf("%d", &opc);
		while (getchar() != '\n');
		
		switch (opc) {
		case 1: listarCitasPorMedico(idMed); break;
		case 2: atenderCita(idMed); break;
		case 3: agendarCitaAsistente(idMed); break;
		case 4: cancelarCita(idMed); break;
		}
	} while (opc != 0);
}

/* MANTENIMIENTO: Gestión dual para Administradores y Secretarios */
void menuAdministracion(char *rol, char *idActivo) {
	int opc;
	int esAsistente = (strcmp(rol, "SECRETARIO") == 0);
	do {
		system("cls");
		printf("\n=== %s ===\n", esAsistente ? "GESTION ASISTENTE" : "GESTION ADMINISTRATIVA");
		printf("Usuario: %s\n", idActivo);
		printf("1. Agendar cita\n2. Listado general\n3. Cancelar cita\n4. Registrar paciente\n5. Listar pacientes\n");
		printf("6. Registrar medico\n7. Listar medicos\n8. Eliminar medico\n9. %s\n", esAsistente ? "Reportes" : "Eliminar paciente");
		
		if (!esAsistente) {
			printf("10. Registrar asistente\n11. Listar asistentes\n12. Eliminar asistente\n13. Reiniciar sistema\n14. Reportes\n");
		}
		
		printf("0. Salir\nSeleccione: ");
		scanf("%d", &opc);
		while (getchar() != '\n');
		
		if (esAsistente && (opc >= 10 && opc <= 13)) {
			printf("Acceso restringido.\n"); 
			system("pause"); 
			continue;
		}
		
		switch (opc) {
		case 1: agendarCitaAsistente(idActivo); break;
		case 2: listarCitasGeneral(); break;
		case 3: cancelarCita(idActivo); break;
		case 4: registrarPaciente(); break;
		case 5: listarPacientes(); break;
		case 6: registrarMedico(); break;
		case 7: listarMedicos(); break;
		case 8: eliminarMedicoPorNombre(); break;
		case 9: if (esAsistente) menuReportes(); else eliminarPacientePorCedula(); break;
		case 10: registrarAsistente(idActivo); break;
		case 11: listarAsistentes(); break;
		case 12: eliminarAsistente(idActivo); break;
		case 13: inicializarSistema(1); registrarLog(idActivo, "REINICIO TOTAL DE DATOS"); break;
		case 14: menuReportes(); break;
		}
	} while (opc != 0);
}

/* PUNTO DE ENTRADA */
int main() {
	char id[50], rol[20];
	inicializarSistema(0);
	
	while (1) {
		system("cls");
		printf("\n=== SISTEMA CLINICA UMEPN ===\n");
		printf("Usuario: ");
		if (scanf("%s", id) != 1 || strcmp(id, "0") == 0) break;
		
		if (usuarioExiste(id, rol)) {
			if (strlen(id) == 6 && esClaveTemporal(id)) {
				crearClavePrimerIngreso(id);
			} else {
				// MANTENIMIENTO: Control de 3 intentos de inicio de sesion
				int loginExitoso = 0;
				for (int i = 1; i <= 3; i++) {
					if (intentarLoginConID(id, rol, i)) {
						loginExitoso = 1;
						break;
					}
				}
				
				if (loginExitoso) {
					rol[strcspn(rol, "\r\n")] = 0;
					if (strcmp(rol, "ADMIN") == 0 || strcmp(rol, "SECRETARIO") == 0) 
						menuAdministracion(rol, id);
					else if (strcmp(rol, "MEDICO") == 0) 
						menuMedico(id);
					else 
						menuPaciente(id);
				}
			}
		} else if (strlen(id) == 10) {
			registrarPacienteDesdeLogin(id);
		} else {
			printf("ID no registrado o invalido.\n");
			system("pause");
		}
	}
	return 0;
}
