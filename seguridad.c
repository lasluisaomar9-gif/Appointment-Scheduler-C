#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <conio.h>
#include <time.h>
#include "seguridad.h"

#define RUTA_USUARIOS "Data/usuarios.txt"
#define RUTA_LOGS     "Data/log.txt"
#define RUTA_TEMP     "Data/temp.txt"

/* MANTENIMIENTO: Registro de Auditoría para integridad de datos */
void registrarLog(const char *usuario, const char *accion) {
	time_t t = time(NULL);
	struct tm *tm = localtime(&t);
	FILE *f = fopen(RUTA_LOGS, "a");
	if (f) {
		fprintf(f, "[%02d/%02d/%d %02d:%02d:%02d] Usuario: %s | Accion: %s\n",
				tm->tm_mday, tm->tm_mon + 1, tm->tm_year + 1900,
				tm->tm_hour, tm->tm_min, tm->tm_sec, usuario, accion);
		fclose(f);
	}
}

/* MANTENIMIENTO: Validación de nombres (solo letras y espacios) */
int esNombreValido(char *str) {
	if (strlen(str) == 0) return 0;
	for (int i = 0; str[i]; i++) {
		if (!isalpha(str[i]) && !isspace(str[i])) return 0;
	}
	return 1;
}

/* MANTENIMIENTO: Captura de contraseña con asteriscos */
void leerClaveOculta(char *clave) {
	int i = 0;
	char ch;
	while ((ch = getch()) != 13) { 
		if (ch == 8 && i > 0) { 
			i--;
			printf("\b \b");
		} else if (ch != 8 && i < 49) {
			clave[i++] = ch;
			printf("*");
		}
	}
	clave[i] = '\0';
	printf("\n");
}

/* MANTENIMIENTO: Inicialización de archivos base */
void inicializarSistema(int reset) {
	if (reset) {
		remove(RUTA_USUARIOS);
		remove("Data/pacientes.txt");
		remove("Data/medicos.txt");
		remove("Data/citas.txt");
		remove("Data/diagnosticos.txt");
		printf("SISTEMA RESETEADO: Todos los datos han sido borrados.\n");
		system("pause");
	}
	FILE *f = fopen(RUTA_USUARIOS, "r");
	if (f) { fclose(f); return; }
	
	f = fopen(RUTA_USUARIOS, "w");
	if (!f) return;
	fprintf(f, "0000000000|admin123|ADMIN\n");
	fclose(f);
}

int usuarioExiste(const char *id, char *rolOut) {
	FILE *f = fopen(RUTA_USUARIOS, "r");
	char u[50], c[50], r[20];
	if (!f) return 0;
	while (fscanf(f, "%[^|]|%[^|]|%[^\n]\n", u, c, r) == 3) {
		if (strcmp(u, id) == 0) {
			if (rolOut) {
				r[strcspn(r, "\r\n")] = 0;
				strcpy(rolOut, r);
			}
			fclose(f);
			return 1;
		}
	}
	fclose(f);
	return 0;
}

int esClaveTemporal(const char *id) {
	FILE *f = fopen(RUTA_USUARIOS, "r");
	char u[50], c[50], r[20];
	if (!f) return 0;
	while (fscanf(f, "%[^|]|%[^|]|%[^\n]\n", u, c, r) == 3) {
		if (strcmp(u, id) == 0) {
			fclose(f);
			return (strcmp(c, "123456") == 0);
		}
	}
	fclose(f);
	return 0;
}

/* MANTENIMIENTO: Valida credenciales con límite de intentos y registro de logs */
int intentarLoginConID(char *id, char *rol, int intento) {
	char cIn[50], u[50], c[50], r[20], logMsg[100];
	printf("Contrasena: ", intento);
	leerClaveOculta(cIn);
	
	FILE *f = fopen(RUTA_USUARIOS, "r");
	if (!f) return 0;
	while (fscanf(f, "%[^|]|%[^|]|%[^\n]\n", u, c, r) == 3) {
		if (strcmp(u, id) == 0 && strcmp(c, cIn) == 0) {
			r[strcspn(r, "\r\n")] = 0;
			strcpy(rol, r);
			fclose(f);
			registrarLog(id, "Inicio de sesion exitoso");
			return 1;
		}
	}
	fclose(f);
	
	printf("Credenciales incorrectas. ");
	if (intento < 3) {
		printf("Le quedan %d intentos.\n", 3 - intento);
	} else {
		printf("\nAcceso denegado: Demasiados intentos fallidos.\n");
		sprintf(logMsg, "ALERTA: 3 intentos fallidos de login");
		registrarLog(id, logMsg);
	}
	system("pause");
	return 0;
}

int registrarUsuarioPaciente(const char *cedula) {
	char clave[50], conf[50];
	system("cls");
	printf("=== CREAR CUENTA DE PACIENTE ===\n");
	printf("Cedula: %s\n", cedula);
	do {
		printf("Ingrese contrasena: "); leerClaveOculta(clave);
		printf("Confirme contrasena: "); leerClaveOculta(conf);
		if (strlen(clave) < 6) printf("Minimo 6 caracteres.\n");
		if (strcmp(clave, conf) != 0) printf("Las contrasenas no coinciden.\n");
	} while (strcmp(clave, conf) != 0 || strlen(clave) < 6);
	
	FILE *f = fopen(RUTA_USUARIOS, "a");
	if (!f) return 0;
	fprintf(f, "%s|%s|PACIENTE\n", cedula, clave);
	fclose(f);
	registrarLog(cedula, "Paciente auto-registrado en el sistema");
	return 1;
}

void crearClavePrimerIngreso(const char *id) {
	FILE *f = fopen(RUTA_USUARIOS, "r");
	FILE *tmp = fopen(RUTA_TEMP, "w");
	char u[50], c[50], r[20], clave[50], conf[50];
	int ok = 0;
	
	system("cls");
	printf("=== ACTIVACION DE CUENTA ===\n");
	printf("ID: %s\n", id);
	do {
		printf("Nueva contrasena: "); leerClaveOculta(clave);
		printf("Confirmar contrasena: "); leerClaveOculta(conf);
	} while (strcmp(clave, conf) != 0 || strlen(clave) < 6);
	
	while (fscanf(f, "%[^|]|%[^|]|%[^\n]\n", u, c, r) == 3) {
		if (strcmp(u, id) == 0) {
			fprintf(tmp, "%s|%s|%s\n", u, clave, r);
			ok = 1;
		} else fprintf(tmp, "%s|%s|%s\n", u, c, r);
	}
	fclose(f); fclose(tmp);
	remove(RUTA_USUARIOS); rename(RUTA_TEMP, RUTA_USUARIOS);
	if (ok) {
		registrarLog(id, "Cuenta activada (cambio de clave inicial)");
		printf("La cuenta ha sido activada con exito.\n");
	}
	system("pause");
}

void registrarAsistente(const char *adminID) {
	char nombreCompleto[100], id[15], logMsg[100];
	system("cls");
	printf("=== REGISTRO DE PERSONAL ASISTENTE ===\n");
	
	int ch;
	while ((ch = getchar()) != '\n' && ch != EOF);
	
	do {
		printf("Nombre y Apellido: ");
		fgets(nombreCompleto, sizeof(nombreCompleto), stdin);
		nombreCompleto[strcspn(nombreCompleto, "\n")] = 0;
	} while (!esNombreValido(nombreCompleto) && printf("Use solo letras.\n"));
	
	srand(time(NULL));
	int aleatorio = rand() % 9000 + 1000;
	char inicialN = toupper(nombreCompleto[0]);
	char inicialA = 'S'; 
	char *espacio = strchr(nombreCompleto, ' ');
	if (espacio && *(espacio + 1) != '\0') inicialA = toupper(*(espacio + 1));
	
	sprintf(id, "%c%04d%c", inicialN, aleatorio, inicialA);
	
	FILE *f = fopen(RUTA_USUARIOS, "a");
	if (f) {
		fprintf(f, "%s|123456|SECRETARIO\n", id);
		fclose(f);
		sprintf(logMsg, "Registró nuevo asistente ID: %s", id);
		registrarLog(adminID, logMsg);
		printf("\nUsuario generado: %s\nClave temporal: 123456\n", id);
	}
	system("pause");
}

void listarAsistentes() {
	FILE *f = fopen(RUTA_USUARIOS, "r");
	char u[50], c[50], r[20];
	system("cls");
	printf("=== LISTADO DE ASISTENTES ===\n");
	if (!f) return;
	int cont = 0;
	while (fscanf(f, "%[^|]|%[^|]|%[^\n]\n", u, c, r) == 3) {
		char rClean[20];
		strcpy(rClean, r);
		rClean[strcspn(rClean, "\r\n")] = 0;
		if (strcmp(rClean, "SECRETARIO") == 0) {
			printf("[%d] ID de acceso: %s\n", ++cont, u);
		}
	}
	fclose(f);
	if (cont == 0) printf("No hay asistentes registrados.\n");
	printf("\n");
	system("pause");
}

void eliminarAsistente(const char *adminID) {
	char idBusq[50], u[50], c[50], r[20], logMsg[100];
	int encontrado = 0;
	system("cls");
	printf("=== ELIMINAR ASISTENTE ===\n");
	printf("ID del asistente: "); scanf("%s", idBusq);
	
	FILE *f = fopen(RUTA_USUARIOS, "r");
	FILE *tmp = fopen("Data/temp_u.txt", "w");
	if (!f || !tmp) return;
	
	while (fscanf(f, "%[^|]|%[^|]|%[^\n]\n", u, c, r) == 3) {
		char rClean[20];
		strcpy(rClean, r);
		rClean[strcspn(rClean, "\r\n")] = 0;
		
		if (strcmp(u, idBusq) == 0 && strcmp(rClean, "SECRETARIO") == 0) encontrado = 1;
		else fprintf(tmp, "%s|%s|%s\n", u, c, r);
	}
	fclose(f); fclose(tmp);
	remove(RUTA_USUARIOS); rename("Data/temp_u.txt", RUTA_USUARIOS);
	
	if (encontrado) {
		sprintf(logMsg, "Eliminó asistente ID: %s", idBusq);
		registrarLog(adminID, logMsg);
		printf("Acceso eliminado exitosamente.\n");
	} else {
		printf("Error: El ID no corresponde a un asistente.\n");
	}
	system("pause");
}
