#ifndef SEGURIDAD_H
#define SEGURIDAD_H

/* AUDITORÍA */
void registrarLog(const char *usuario, const char *accion);

/* CONTROL DE SISTEMA */
void inicializarSistema(int reset); 

/* AUTENTICACIÓN Y ROLES */
int usuarioExiste(const char *id, char *rolOut);
int esClaveTemporal(const char *id);
int intentarLoginConID(char *id, char *rol, int intento); // Parámetro de intento añadido
void leerClaveOculta(char *clave);

/* GESTIÓN DE CUENTAS */
int registrarUsuarioPaciente(const char *cedula);
void crearClavePrimerIngreso(const char *id);
void registrarAsistente(const char *adminID); 
void listarAsistentes(); 
void eliminarAsistente(const char *adminID); 

#endif
