#ifndef MEDICOS_H
#define MEDICOS_H

/* ESTRUCTURA DE DATOS */
typedef struct {
	char codigo[10];      /* Formato generado: I0000X */
	char nombre[50];
	char especialidad[50];
	char horario[50];     /* Formato: HH:MM-HH:MM */
} Medico;

/* FUNCIONES PÚBLICAS */
void registrarMedico();
void listarMedicos();
void eliminarMedicoPorNombre();

/* FUNCIONES DE BÚSQUEDA Y UTILIDAD */
int buscarMedicoPorNombre(char *nombreBusqueda, char *codigoDestino);
int codigoMedicoExiste(char *codigo);

#endif
