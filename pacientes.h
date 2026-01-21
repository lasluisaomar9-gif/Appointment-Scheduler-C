#ifndef PACIENTES_H
#define PACIENTES_H

/* ESTRUCTURA PRINCIPAL */
typedef struct {
	char nombre[50];
	char cedula[15];
	int edad;
	char telefono[20];
	char correo[50];
} Paciente;

/* FUNCIONES DE VALIDACIÓN */
// Retornan 1 si es válido, 0 si no lo es
int validarCedula(char *cedula);
int validarNombre(char *nombre);
int validarCorreo(char *correo);

/* GESTIÓN DE PACIENTES */
int cedulaExiste(char cedula[]);
void registrarPaciente();
void listarPacientes();
void registrarPacienteDesdeLogin(char *cedulaYaIngresada);

/* MANTENIMIENTO: Eliminación en cascada (Perfil + Usuario) */
void eliminarPacientePorCedula();

#endif
