#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "pacientes.h"
#include "seguridad.h"

#define ARCHIVO_PACIENTES "Data/pacientes.txt"
#define ARCHIVO_USUARIOS   "Data/usuarios.txt"

/* MANTENIMIENTO: Limpia el flujo de entrada para evitar errores en capturas de texto */
void limpiarBuffer() {
	int c;
	while ((c = getchar()) != '\n' && c != EOF);
}

/* MANTENIMIENTO: Algoritmo de validación de cédula ecuatoriana (Módulo 10) */
int validarCedula(char *cedula) {
	int i, suma = 0;
	if (strlen(cedula) != 10) return 0;
	for (i = 0; i < 10; i++) if (!isdigit(cedula[i])) return 0;
	
	for (i = 0; i < 9; i++) {
		int digito = cedula[i] - '0';
		if (i % 2 == 0) { 
			digito *= 2; 
			if (digito > 9) digito -= 9; 
		}
		suma += digito;
	}
	int verificador = (10 - (suma % 10)) % 10;
	return verificador == (cedula[9] - '0');
}

/* MANTENIMIENTO: Verifica que el nombre no contenga caracteres especiales o números */
int validarNombre(char *nombre) {
	if (strlen(nombre) == 0) return 0;
	for (int i = 0; nombre[i]; i++) {
		if (!isalpha(nombre[i]) && nombre[i] != ' ') return 0;
	}
	return 1;
}

/* MANTENIMIENTO: Verifica formato básico de correo (existencia de @ y punto) */
int validarCorreo(char *correo) {
	char *arroba = strchr(correo, '@');
	char *punto = strrchr(correo, '.');
	return (arroba && punto && arroba < punto);
}

/* MANTENIMIENTO: Búsqueda secuencial en archivo de texto plano */
int cedulaExiste(char cedula[]) {
	FILE *archivo = fopen(ARCHIVO_PACIENTES, "r");
	Paciente p;
	if (!archivo) return 0;
	
	while (fscanf(archivo, "%49[^|]|%14[^|]|%d|%19[^|]|%49[^\n]\n", 
				  p.nombre, p.cedula, &p.edad, p.telefono, p.correo) == 5) {
		if (strcmp(p.cedula, cedula) == 0) { 
			fclose(archivo); 
			return 1; 
		}
	}
	fclose(archivo);
	return 0;
}

void registrarPacienteDesdeLogin(char *cedulaYaIngresada) {
	Paciente p;
	FILE *archivo;
	strcpy(p.cedula, cedulaYaIngresada);
	
	if (!validarCedula(p.cedula)) {
		printf("Error: La cedula ingresada es incorrecta.\n");
		system("pause");
		return;
	}
	
	if (cedulaExiste(p.cedula)) {
		printf("El paciente ya esta registrado.\n");
		system("pause");
		return;
	}
	
	if (!registrarUsuarioPaciente(p.cedula)) return;
	
	limpiarBuffer();
	
	do {
		printf("Nombre Completo: ");
		fgets(p.nombre, sizeof(p.nombre), stdin);
		p.nombre[strcspn(p.nombre, "\n")] = 0;
	} while (!validarNombre(p.nombre) && printf("Nombre invalido, use solo letras.\n"));
	
	do {
		printf("Edad: ");
		if (scanf("%d", &p.edad) != 1) {
			printf("Error: Ingrese un numero valido.\n");
			limpiarBuffer();
			p.edad = -1;
		}
	} while ((p.edad < 0 || p.edad > 150) && printf("Edad fuera de rango permitido.\n"));
	
	limpiarBuffer();
	
	printf("Telefono: ");
	fgets(p.telefono, sizeof(p.telefono), stdin);
	p.telefono[strcspn(p.telefono, "\n")] = 0;
	
	do {
		printf("Correo electronico: ");
		fgets(p.correo, sizeof(p.correo), stdin);
		p.correo[strcspn(p.correo, "\n")] = 0;
	} while (!validarCorreo(p.correo) && printf("Formato de correo incorrecto.\n"));
	
	archivo = fopen(ARCHIVO_PACIENTES, "a");
	if (archivo) {
		fprintf(archivo, "%s|%s|%d|%s|%s\n", p.nombre, p.cedula, p.edad, p.telefono, p.correo);
		fclose(archivo);
		printf("\nRegistro completado exitosamente.\n");
	}
	system("pause");
}

void registrarPaciente() {
	char ced[15];
	system("cls");
	printf("=== REGISTRO DE PACIENTE ===\n");
	printf("Ingrese el numero de cedula: ");
	scanf("%s", ced);
	registrarPacienteDesdeLogin(ced);
}

void listarPacientes() {
	FILE *archivo = fopen(ARCHIVO_PACIENTES, "r");
	Paciente p;
	system("cls");
	printf("=== LISTADO DE PACIENTES REGISTRADOS ===\n");
	printf("%-20s | %-12s | %-4s | %-12s | %-20s\n", "NOMBRE", "CEDULA", "EDAD", "TEL", "CORREO");
	printf("--------------------------------------------------------------------------------\n");
	
	if (!archivo) { 
		printf("No se encontraron registros activos.\n"); 
		system("pause"); 
		return; 
	}
	
	while (fscanf(archivo, "%49[^|]|%14[^|]|%d|%19[^|]|%49[^\n]\n", 
				  p.nombre, p.cedula, &p.edad, p.telefono, p.correo) == 5) {
		printf("%-20.20s | %-12s | %-4d | %-12s | %-20.20s\n", 
			   p.nombre, p.cedula, p.edad, p.telefono, p.correo);
	}
	fclose(archivo);
	printf("\n");
	system("pause");
}

/* MANTENIMIENTO: Eliminacion en cascada. Borra el perfil y la cuenta de acceso. */
void eliminarPacientePorCedula() {
	char cedula[15];
	Paciente p;
	int encontrado = 0;
	system("cls");
	printf("=== ELIMINACION DE PACIENTE ===\n");
	printf("Ingrese la cedula del paciente a remover: ");
	scanf("%s", cedula);
	
	// 1. ELIMINAR DEL ARCHIVO DE PERFILES (pacientes.txt)
	FILE *fPac = fopen(ARCHIVO_PACIENTES, "r");
	FILE *tPac = fopen("Data/temp_p.txt", "w");
	
	if (!fPac || !tPac) return;
	
	while (fscanf(fPac, "%49[^|]|%14[^|]|%d|%19[^|]|%49[^\n]\n", 
				  p.nombre, p.cedula, &p.edad, p.telefono, p.correo) == 5) {
		if (strcmp(p.cedula, cedula) != 0) {
			fprintf(tPac, "%s|%s|%d|%s|%s\n", p.nombre, p.cedula, p.edad, p.telefono, p.correo);
		} else {
			encontrado = 1;
		}
	}
	fclose(fPac); fclose(tPac);
	remove(ARCHIVO_PACIENTES); rename("Data/temp_p.txt", ARCHIVO_PACIENTES);
	
	// 2. ELIMINAR DEL ARCHIVO DE ACCESOS (usuarios.txt) SI FUE ENCONTRADO
	if (encontrado) {
		FILE *fUser = fopen(ARCHIVO_USUARIOS, "r");
		FILE *tUser = fopen("Data/temp_u.txt", "w");
		char u[50], c[50], r[20];
		
		if (fUser && tUser) {
			while (fscanf(fUser, "%[^|]|%[^|]|%[^\n]\n", u, c, r) == 3) {
				// Solo guardamos los que NO coinciden con la cédula del paciente eliminado
				if (strcmp(u, cedula) != 0) {
					fprintf(tUser, "%s|%s|%s\n", u, c, r);
				}
			}
			fclose(fUser); fclose(tUser);
			remove(ARCHIVO_USUARIOS); rename("Data/temp_u.txt", ARCHIVO_USUARIOS);
			
			registrarLog("ADMIN", "Eliminacion exitosa de paciente y credenciales");
			printf("El registro y la cuenta de acceso han sido removidos.\n");
		}
	} else {
		printf("Error: No se encontro un paciente con la cedula: %s\n", cedula);
	}
	system("pause");
}
